#include <Geode/Geode.hpp>
#include <Geode/modify/CCTextInputNode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <chrono>
#include <deque>
#include <fstream>
#include <vector>

#include "Features.hpp"
#include "Options.hpp"

using namespace geode::prelude;

namespace
{
	struct Input
	{
		unsigned int frame;
		bool down;
		int button;
		bool player1;
	};

	std::vector<Input> macro;
	std::size_t playIndex = 0;
	bool injecting = false;

	std::vector<Ref<StartPosObject>> startPositions;
	int startPos = -1;

	std::deque<std::chrono::steady_clock::time_point> clicks;

	// Un archivo de macro por nivel
	std::filesystem::path macroPath()
	{
		auto play = PlayLayer::get();
		int id = play ? static_cast<int>(play->m_level->m_levelID.value()) : 0;
		return Mod::get()->getSaveDir() / fmt::format("macro-{}.txt", id);
	}

	void seekPlayback(unsigned int frame)
	{
		playIndex = 0;
		while (playIndex < macro.size() && macro[playIndex].frame < frame)
			playIndex++;
	}

	void openMenuButton(CCNode* parent)
	{
		auto sprite = CCSprite::create(utils::string::pathToString(Mod::get()->getResourcesDir() / "logo.png").c_str());
		if (!sprite)
			return;

		sprite->setScale(40.f / sprite->getContentSize().width);

		auto button = CCMenuItemExt::createSpriteExtra(sprite, [](auto) {
			features::requestMenu();
		});

		auto menu = CCMenu::create();
		menu->addChild(button);
		menu->setPosition({30.f, 30.f});
		parent->addChild(menu, 100);
	}
}

int features::clicksPerSecond()
{
	auto limit = std::chrono::steady_clock::now() - std::chrono::seconds(1);
	while (!clicks.empty() && clicks.front() < limit)
		clicks.pop_front();

	return static_cast<int>(clicks.size());
}

int features::startPosCount() { return static_cast<int>(startPositions.size()); }
int features::startPosIndex() { return startPos + 1; }

void features::switchStartPos(int direction)
{
	auto play = PlayLayer::get();
	if (!play || startPositions.empty())
		return;

	// -1 significa empezar desde el principio
	int count = static_cast<int>(startPositions.size());
	startPos += direction;
	if (startPos < -1)
		startPos = count - 1;
	if (startPos >= count)
		startPos = -1;

	play->m_isTestMode = startPos >= 0;
	play->m_startPosObject = startPos >= 0 ? startPositions[startPos].data() : nullptr;
	play->removeAllCheckpoints();
	play->resetLevel();
	play->startMusic();
}

std::size_t features::macroSize() { return macro.size(); }

void features::toggleRecording()
{
	opts::macroRecording = !opts::macroRecording;
	opts::macroPlaying = false;

	if (opts::macroRecording)
		macro.clear();
}

void features::togglePlayback()
{
	opts::macroPlaying = !opts::macroPlaying;
	opts::macroRecording = false;

	if (auto play = PlayLayer::get())
		seekPlayback(play->m_gameState.m_currentProgress);
}

bool features::saveMacro()
{
	std::ofstream file(macroPath());
	for (auto const& i : macro)
		file << i.frame << ' ' << i.down << ' ' << i.button << ' ' << i.player1 << '\n';

	return file.good();
}

bool features::loadMacro()
{
	std::ifstream file(macroPath());
	if (!file)
		return false;

	macro.clear();
	Input i;
	while (file >> i.frame >> i.down >> i.button >> i.player1)
		macro.push_back(i);

	playIndex = 0;
	return true;
}

class $modify(GJBaseGameLayer)
{
	void handleButton(bool down, int button, bool isPlayer1)
	{
		// Durante la reproducción se ignoran los toques del jugador
		if (opts::macroPlaying && !injecting && PlayLayer::get())
			return;

		if (down)
			clicks.push_back(std::chrono::steady_clock::now());

		if (opts::macroRecording && PlayLayer::get())
			macro.push_back({m_gameState.m_currentProgress, down, button, isPlayer1});

		GJBaseGameLayer::handleButton(down, button, isPlayer1);
	}

	void processCommands(float dt, bool isHalfTick, bool isLastTick)
	{
		if (opts::macroPlaying && PlayLayer::get())
		{
			while (playIndex < macro.size() && macro[playIndex].frame <= m_gameState.m_currentProgress)
			{
				auto const i = macro[playIndex++];
				injecting = true;
				this->handleButton(i.down, i.button, i.player1);
				injecting = false;
			}
		}

		GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
	}

	void shakeCamera(float duration, float strength, float interval)
	{
		if (!opts::noShake)
			GJBaseGameLayer::shakeCamera(duration, strength, interval);
	}

	void updateZoom(float zoom, float duration, int easing, float rate, int uniqueID, int controlID)
	{
		if (!opts::noZoom)
			GJBaseGameLayer::updateZoom(zoom, duration, easing, rate, uniqueID, controlID);
	}
};

class $modify(FeaturePlayLayer, PlayLayer)
{
	struct Fields
	{
		bool dead = false;
		bool drawing = false;
	};

	bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects)
	{
		startPositions.clear();
		startPos = -1;
		opts::macroRecording = false;
		opts::macroPlaying = false;

		return PlayLayer::init(level, useReplay, dontCreateObjects);
	}

	void addObject(GameObject* object)
	{
		// Layout Mode: ocultar decoración (se aplica al entrar al nivel)
		if (opts::layoutMode && object->m_objectType == GameObjectType::Decoration)
			object->m_isHide = true;

		if (opts::startposSwitcher && object->m_objectID == 31)
		{
			startPositions.push_back(static_cast<StartPosObject*>(object));
			std::sort(startPositions.begin(), startPositions.end(), [](auto const& a, auto const& b) {
				return a->getPositionX() < b->getPositionX();
			});
		}

		PlayLayer::addObject(object);
	}

	void destroyPlayer(PlayerObject* player, GameObject* object)
	{
		if (object != m_anticheatSpike && !opts::noclip)
			m_fields->dead = true;

		PlayLayer::destroyPlayer(player, object);
	}

	void resetLevel()
	{
		m_fields->dead = false;
		PlayLayer::resetLevel();

		unsigned int const frame = m_gameState.m_currentProgress;

		// En modo práctica se descarta lo grabado después del checkpoint
		if (opts::macroRecording)
		{
			while (!macro.empty() && macro.back().frame >= frame)
				macro.pop_back();
		}

		seekPlayback(frame);
	}

	void postUpdate(float dt)
	{
		PlayLayer::postUpdate(dt);

		bool const draw = opts::hitboxes || (opts::hitboxesOnDeath && m_fields->dead);

		if (draw && m_debugDrawNode)
		{
			m_isDebugDrawEnabled = true;
			this->updateDebugDraw();
			m_debugDrawNode->setVisible(true);
			m_fields->drawing = true;
		}
		else if (m_fields->drawing && m_debugDrawNode)
		{
			m_isDebugDrawEnabled = false;
			m_debugDrawNode->clear();
			m_debugDrawNode->setVisible(false);
			m_fields->drawing = false;
		}
	}
};

class $modify(CCTextInputNode)
{
	void updateLabel(gd::string text)
	{
		if (opts::textLength)
			m_maxLabelLength = 10000;

		if (opts::charFilter)
			m_allowedChars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%^&*()-=_+`~[]{}/?.>,<\\|;:'\" ";

		CCTextInputNode::updateLabel(text);
	}
};

class $modify(PauseLayer)
{
	void customSetup()
	{
		PauseLayer::customSetup();
		openMenuButton(this);
	}
};

class $modify(EditorPauseLayer)
{
	void customSetup()
	{
		EditorPauseLayer::customSetup();
		openMenuButton(this);
	}
};
