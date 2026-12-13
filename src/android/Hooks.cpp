#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include "Options.hpp"
#include "Recorder.hpp"

using namespace geode::prelude;

class $modify(CCScheduler)
{
	void update(float dt)
	{
		// Al grabar, cada fotograma avanza un tiempo fijo
		if (recorder::isRecording())
		{
			CCScheduler::update(1.f / recorder::fps());
			recorder::captureFrame();
			return;
		}

		CCScheduler::update(opts::speedhack ? dt * opts::speed : dt);
	}
};

class $modify(PlayLayer)
{
	void destroyPlayer(PlayerObject* player, GameObject* object)
	{
		// El pincho anticheat debe seguir funcionando
		if (opts::noclip && object != m_anticheatSpike)
		{
			opts::cheatedThisAttempt = true;
			return;
		}

		PlayLayer::destroyPlayer(player, object);
	}

	void resetLevel()
	{
		PlayLayer::resetLevel();
		opts::cheatedThisAttempt = opts::cheating();
	}

	void levelComplete()
	{
		bool const testMode = m_isTestMode;

		if (opts::blockProgress())
			m_isTestMode = true;

		PlayLayer::levelComplete();
		m_isTestMode = testMode;
	}

	void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle)
	{
		if (!opts::blockProgress())
			PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
	}
};

class $modify(GJGameLevel)
{
	void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid)
	{
		if (!opts::blockProgress())
			GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
	}
};

class $modify(PlayerObject)
{
	void playDeathEffect()
	{
		if (!opts::noDeathEffect)
			PlayerObject::playDeathEffect();
	}
};

class $modify(HardStreak)
{
	void updateStroke(float dt)
	{
		if (opts::solidWaveTrail)
			m_isSolid = true;

		HardStreak::updateStroke(dt);
	}
};

class $modify(GJBaseGameLayer)
{
	void lightningFlash(CCPoint to, ccColor3B color)
	{
		if (!opts::noLightning)
			GJBaseGameLayer::lightningFlash(to, color);
	}

	void toggleFlipped(bool flip, bool noEffects)
	{
		if (!opts::noMirror)
			GJBaseGameLayer::toggleFlipped(flip, noEffects);
	}
};

class $modify(LevelInfoLayer)
{
	bool init(GJGameLevel* level, bool challenge)
	{
		if (opts::copyHack && level)
			level->m_password = 1;

		return LevelInfoLayer::init(level, challenge);
	}
};

class $modify(GameManager)
{
	bool isIconUnlocked(int id, IconType type)
	{
		return opts::iconBypass || GameManager::isIconUnlocked(id, type);
	}

	bool isColorUnlocked(int id, UnlockType type)
	{
		return opts::iconBypass || GameManager::isColorUnlocked(id, type);
	}
};
