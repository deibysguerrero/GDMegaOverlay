#include "GUI.h"
#include <Geode/Geode.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "WindowAction.h"
#include "../Settings.hpp"

#include <fstream>
#include <sstream>

#include <imgui-cocos.hpp>
#include "ConstData.h"

#include "Common.h"
#include "Hacks/SafeMode.h"

#include "Blur.h"

using namespace geode::prelude;

class $modify(CCKeyboardDispatcher)
{
	bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool arr)
	{
		if (!arr)
		{
			int menuKey = Settings::get<int>("menu/togglekey", ImGuiKey_Tab);

			if (menuKey == VK_TAB)
				menuKey = ImGuiKey_Tab;

			if (down && (ConvertKeyEnum(key) == menuKey))
			{
				GUI::toggle();
				return true;
			}

			if (down)
			{
				for (GUI::Shortcut& s : GUI::shortcuts)
				{
					if (ConvertKeyEnum(key) == s.key)
					{
						GUI::currentShortcut = s.name;
						GUI::shortcutLoop = true;
						GUI::draw();
						GUI::shortcutLoop = false;

						Common::updateCheating();
						SafeMode::updateAuto();
					}
				}
			}

			if (!ImGuiCocos::get().isInitialized())
				return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, arr);

			if (const auto imKey = ConvertKeyEnum(key); imKey != ImGuiKey_None)
				ImGui::GetIO().AddKeyEvent(imKey, down);
		}

		return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, arr);
	}
};

class $modify(MenuLayer)
{
	bool init()
	{
		if (!GUI::hasLateInit)
		{
			GUI::lateInit();
			GUI::canToggle = true;
		}
		GUI::hasLateInit = true;

		return MenuLayer::init();
	}
};

ImVec2 GUI::getJsonPosition(const std::string& name)
{
	if (!windowPositions.contains(name))
	{
		windowPositions[name]["x"] = .0f;
		windowPositions[name]["y"] = .0f;
	}

	auto winSize = CCDirector::sharedDirector()->getOpenGLView()->getViewPortRect();

	if (windowPositions[name]["x"] > 1 || windowPositions[name]["y"] > 1)
		winSize.size = cocos2d::CCSize(1.f, 1.f);

	return {windowPositions[name]["x"].get<float>() * winSize.size.width, windowPositions[name]["y"].get<float>() * winSize.size.height};
}

void GUI::setJsonPosition(const std::string& name, ImVec2 pos)
{
	windowPositions[name]["x"] = pos.x;
	windowPositions[name]["y"] = pos.y;
}

ImVec2 GUI::getJsonSize(const std::string& name, ImVec2 defaultSize)
{
	if (!windowPositions.contains(name) || !windowPositions[name].contains("w"))
	{
		windowPositions[name]["w"] = defaultSize.x;
		windowPositions[name]["h"] = defaultSize.y;
	}

	auto winSize = CCDirector::sharedDirector()->getOpenGLView()->getViewPortRect();

	if (windowPositions[name]["w"] > 1 || windowPositions[name]["h"] > 1)
		winSize.size = cocos2d::CCSize(1.f, 1.f);

	return {windowPositions[name]["w"].get<float>() * winSize.size.width, windowPositions[name]["h"].get<float>() * winSize.size.height};
}

void GUI::setJsonSize(const std::string& name, ImVec2 size)
{
	windowPositions[name]["w"] = size.x;
	windowPositions[name]["h"] = size.y;
}

void GUI::init()
{
	hasLateInit = false;
	uiSizeFactor = CCDirector::sharedDirector()->getOpenGLView()->getFrameSize().width / 1920.0f;
	Blur::compiled = false;
	
	windowPositions = json::object();

	std::filesystem::path defaultStylePath = Mod::get()->getSaveDir() / "styles" / "default.style";
	std::filesystem::copy(Mod::get()->getResourcesDir() / "Style.style", defaultStylePath, std::filesystem::copy_options::overwrite_existing);

	std::filesystem::path defaultFontPath = Mod::get()->getSaveDir() / "fonts" / "Roboto-Regular.ttf";
	std::filesystem::copy(Mod::get()->getResourcesDir() / "Roboto-Regular.ttf", defaultFontPath, std::filesystem::copy_options::overwrite_existing);

	styleCombo = DirectoryCombo("Style", Mod::get()->getSaveDir() / "styles", "menu/style_path");
	fontCombo = DirectoryCombo("Font", Mod::get()->getSaveDir() / "fonts", "menu/font_path");

	std::string fontPath = Settings::get<std::string>("menu/font_path", geode::utils::string::pathToString(defaultFontPath));
	
	if(fontPath.empty() || !std::filesystem::exists(fontPath))
		fontPath = geode::utils::string::pathToString(defaultFontPath);

	std::string stylePath = Settings::get<std::string>("menu/style_path", geode::utils::string::pathToString(defaultStylePath));
	if(stylePath.empty() || !std::filesystem::exists(stylePath))
		stylePath = geode::utils::string::pathToString(defaultStylePath);
	
	GUI::loadStyle(stylePath);
	setFont(fontPath);

	shortcuts.clear();
	shadowTexture = cocos2d::CCTextureCache::get()->addImage(geode::utils::string::pathToString((Mod::get()->getResourcesDir() / "shadow.png")).c_str(), true);
	load();
}

void GUI::setLateInit(const std::function<void()>& func)
{
	lateInit = func;
}

void GUI::drawToggleButton()
{
	// Default on for Android (no physical "Tab" key to open the menu with),
	// default off on desktop where the hotkey already does the job and an
	// extra floating button would just be visual clutter.
#ifdef GEODE_IS_ANDROID
	constexpr bool defaultEnabled = true;
#else
	constexpr bool defaultEnabled = false;
#endif

	if (!Settings::get<bool>("menu/floating_button/enabled", defaultEnabled))
		return;

	// While the full menu is open, GUI::toggle() is already reachable from
	// inside it (and from the hotkey); don't also draw the floating button
	// on top of everything.
	if (isVisible)
		return;

	ImVec2 displaySize = ImGui::GetIO().DisplaySize;

	if (displaySize.x <= 0.f || displaySize.y <= 0.f)
		return;

	float buttonSize = 64.f * uiSizeFactor;
	float margin = 24.f * uiSizeFactor;

	ImGui::SetNextWindowPos(
		{displaySize.x - buttonSize - margin, displaySize.y - buttonSize - margin},
		ImGuiCond_Always);
	ImGui::SetNextWindowSize({buttonSize, buttonSize});
	ImGui::SetNextWindowBgAlpha(0.0f);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.f, 0.f});
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);

	ImGui::Begin(
		"##GDMOFloatingToggleWindow",
		nullptr,
		ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBackground);

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	ImVec2 windowPos = ImGui::GetWindowPos();
	ImVec2 center = {windowPos.x + buttonSize * 0.5f, windowPos.y + buttonSize * 0.5f};
	float radius = buttonSize * 0.5f;

	bool hovered = ImGui::IsMouseHoveringRect(windowPos, {windowPos.x + buttonSize, windowPos.y + buttonSize});

	drawList->AddCircleFilled(center, radius, hovered ? IM_COL32(60, 60, 70, 230) : IM_COL32(35, 35, 42, 190), 24);
	drawList->AddCircle(center, radius, IM_COL32(255, 255, 255, 120), 24, 2.f);

	// Simple hamburger-style glyph (three bars) instead of text, so it
	// doesn't depend on the loaded font containing any particular glyph.
	float barWidth = radius * 0.9f;
	float barHeight = std::max(2.f, radius * 0.1f);
	float barSpacing = radius * 0.45f;
	for (int i = -1; i <= 1; i++)
	{
		ImVec2 barMin = {center.x - barWidth * 0.5f, center.y + i * barSpacing - barHeight * 0.5f};
		ImVec2 barMax = {barMin.x + barWidth, barMin.y + barHeight};
		drawList->AddRectFilled(barMin, barMax, IM_COL32(255, 255, 255, 230), barHeight * 0.5f);
	}

	ImGui::InvisibleButton("##GDMOFloatingToggleBtn", {buttonSize, buttonSize});
	if (ImGui::IsItemClicked())
		GUI::toggle();

	ImGui::End();
	ImGui::PopStyleVar(2);
}

void GUI::draw()
{
	uiSizeFactor = CCDirector::sharedDirector()->getOpenGLView()->getFrameSize().width / 1920.0f;
	uiSizeFactor *= Settings::get<float>("menu/ui_scale", 1.f);

	drawToggleButton();

	if (!isVisible && !shortcutLoop)
		return;

	ImGui::GetStyle() = loadedStyle;

	ImGui::GetStyle().ScaleAllSizes(uiSizeFactor);

	// Atajos de teclado: ejecutar todos los widgets sin abrir ventana
	if (shortcutLoop)
	{
		for (Window& w : windows)
		{
			if (w.enabled)
				w.drawContent();
		}
		return;
	}

	drawTabbedMenu();
}

void GUI::drawTabbedMenu()
{
	ImVec2 display = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowSize({display.x * 0.6f, display.y * 0.7f}, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos({display.x * 0.2f, display.y * 0.15f}, ImGuiCond_FirstUseEver);

	bool blurEnabled = Settings::get<bool>("menu/blur/enabled", false);
	bool blurGD = Settings::get<bool>("menu/blur/gd", false);
	float opacity = Settings::get<float>("menu/window/opacity", 0.98f);
	float darkness = Settings::get<float>("menu/blur/darkness", 1.f);
	ImGui::SetNextWindowBgAlpha(blurEnabled ? (blurGD ? darkness - 0.1f : 1.f) : opacity);

	bool open = true;
	if (ImGui::Begin("GD Mega Overlay", &open, ImGuiWindowFlags_NoCollapse))
	{
		if (blurEnabled && !blurGD)
			Blur::blurWindowBackground();

		if (!windows.empty() && Settings::get<bool>("menu/box_shadow/enabled", true))
			windows.front().dropShadow(Settings::get<float>("menu/box_shadow/size", 24.f), 255);

		ImGui::SetWindowFontScale(Settings::get<float>("menu/ui_scale", 1.f));

		if (ImGui::BeginTabBar("##GDMOTabs", ImGuiTabBarFlags_FittingPolicyScroll))
		{
			for (Window& w : windows)
			{
				if (!w.enabled || !ImGui::BeginTabItem(w.name.c_str()))
					continue;

				ImGuiWindowFlags childFlags = w.name == "Style Editor" ? ImGuiWindowFlags_MenuBar : 0;
				if (ImGui::BeginChild("##content", {0.f, 0.f}, false, childFlags))
				{
					ImGui::SetWindowFontScale(Settings::get<float>("menu/ui_scale", 1.f));
					w.drawContent();
				}
				ImGui::EndChild();
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}
	}
	ImGui::End();

	// La X es la forma de cerrar el menú en pantallas táctiles
	if (!open)
		toggle();
}

void GUI::toggle()
{
	if (!canToggle)
		return;

	Common::updateCheating();
	SafeMode::updateAuto();
	Blur::compileBlurShader();

	toggled = !toggled;
	isVisible = toggled;
																											//isPaused
	cocos2d::CCEGLView::sharedOpenGLView()->showCursor(toggled || !PlayLayer::get() || (PlayLayer::get() && MBO(bool, PlayLayer::get(), 0x2F17)) || (PlayLayer::get() && PlayLayer::get()->getChildByID("EndLevelLayer")));

	if (!toggled)
		save();
}

void GUI::addWindow(Window window)
{
	if (windowPositions.contains(window.name))
	{
		window.position = getJsonPosition(window.name);
		window.size = getJsonSize(window.name, window.size);
	}

	int direction = std::rand() % 4 + 1;

	uint8_t animationType = (window.name.length() + direction) % 4;

	switch (animationType)
	{
	case 0:
		window.renderPosition = {1400, 1400};
		break;
	case 1:
		window.renderPosition = {1400, -1400};
		break;
	case 2:
		window.renderPosition = {-1400, 1400};
		break;
	case 3:
		window.renderPosition = {-1400, -1400};
		break;
	}

	windows.push_back(window);
	windowReferences[window.name] = &windows.back();
}

void GUI::save()
{
	for (Window& w : windows)
	{
		windowPositions[w.name]["x"] = (float)w.position.x / (float)ImGui::GetIO().DisplaySize.x;
		windowPositions[w.name]["y"] = (float)w.position.y / (float)ImGui::GetIO().DisplaySize.y;
		windowPositions[w.name]["w"] = (float)w.size.x / (float)ImGui::GetIO().DisplaySize.x;
		windowPositions[w.name]["h"] = (float)w.size.y / (float)ImGui::GetIO().DisplaySize.y;
	}

	std::ofstream f(Mod::get()->getSaveDir() / "windows.json");
	f << windowPositions.dump(4);
	f.close();

	f.open(Mod::get()->getSaveDir() / "shortcuts.json");
	json shortcutArray = json::array();

	for (Shortcut& s : shortcuts)
	{
		json shortcutObject = json::object();
		shortcutObject["name"] = s.name;
		shortcutObject["key"] = s.key;
		shortcutArray.push_back(shortcutObject);
	}

	f << shortcutArray.dump(4);
	f.close();

	Mod::get()->saveData();
}

void GUI::load()
{
	std::ifstream f(Mod::get()->getSaveDir() / "windows.json");

	if (!f)
	{
		f.close();

		f.open(Mod::get()->getResourcesDir() / "default_windows.json");
	}

	if (f)
	{
		std::stringstream buffer;
		buffer << f.rdbuf();
		try
		{
			windowPositions = json::parse(buffer.str());
		}
		catch(json::parse_error& ex)
		{
			log::error("{}", ex.what());
			windowPositions = json::object();
		}
		buffer.clear();
	}
	f.close();

	f.open(Mod::get()->getSaveDir() / "shortcuts.json");
	if (f)
	{
		std::stringstream buffer;
		buffer << f.rdbuf();
		json shortcutArray = json::object();
		try
		{
			shortcutArray = json::parse(buffer.str());
		}
		catch(json::parse_error& ex)
		{
			log::error("{}", ex.what());
			shortcutArray = json::object();
		}
		buffer.clear();

		for (json shortcutObject : shortcutArray)
		{
			Shortcut s(shortcutObject["key"], shortcutObject["name"]);
			GUI::shortcuts.push_back(s);
		}
	}
	f.close();
}

void GUI::resetDefault()
{
	std::ifstream f(Mod::get()->getResourcesDir() / "default_windows.json");

	if (f)
	{
		std::stringstream buffer;
		buffer << f.rdbuf();
		try
		{
			windowPositions = json::parse(buffer.str());
		}
		catch(json::parse_error& ex)
		{
			log::error("{}", ex.what());
			windowPositions = json::object();
		}
		buffer.clear();
	}
	f.close();

	for(Window& window : windows)
	{
		window.position = getJsonPosition(window.name);
		window.renderPosition = window.position;
		window.size = getJsonSize(window.name, window.size);
	}
}

void GUI::saveStyle(const std::filesystem::path& name)
{
	std::ofstream styleFile(name, std::ios::binary);
	if (styleFile)
	{
		styleFile.write((const char*)&loadedStyle, sizeof(ImGuiStyle));
		styleFile.write((const char*)&fontScale, sizeof(float));
	}
	styleFile.close();
}

void GUI::loadStyle(const std::filesystem::path& name)
{
	std::ifstream styleFile(name, std::ios::binary);
	if (styleFile)
	{
		styleFile.seekg(0, std::ios::end);
		int size = styleFile.tellg();
		styleFile.seekg(0, std::ios::beg);

		styleFile.read((char*)&loadedStyle, sizeof(ImGuiStyle));

		if(size > sizeof(ImGuiStyle))
			styleFile.read((char*)&fontScale, sizeof(float));
		else
			fontScale = 16.f;
	}
	
	styleFile.close();
}

void GUI::setFont(const std::filesystem::path& font)
{
	ImFont* fnt = ImGui::GetIO().Fonts->AddFontFromFileTTF(geode::utils::string::pathToString(font).c_str(), fontScale * uiSizeFactor);
	ImGui::GetIO().FontDefault = fnt;
	ImGuiCocos::get().reloadFontTexture();
}

void GUI::setStyle()
{
	float r = Settings::get<float>("menu/window/color/r", 1.f);
	float g = Settings::get<float>("menu/window/color/g", 0.f);
	float b = Settings::get<float>("menu/window/color/b", 0.f);

	if (Settings::get<bool>("menu/window/rainbow/enabled"))
	{
		ImGui::ColorConvertHSVtoRGB(
			ImGui::GetTime() * Settings::get<float>("menu/window/rainbow/speed", .4f),
			Settings::get<float>("menu/window/rainbow/brightness", .8f),
			Settings::get<float>("menu/window/rainbow/brightness"),
			r, g, b
		);

		GUI::loadedStyle.Colors[ImGuiCol_Border] = { r, g, b, 1 };
		GUI::loadedStyle.Colors[ImGuiCol_TitleBg] = { r, g, b, 1 };
		GUI::loadedStyle.Colors[ImGuiCol_TitleBgCollapsed] = { r, g, b, 1 };
		GUI::loadedStyle.Colors[ImGuiCol_TitleBgActive] = { r, g, b, 1 };

		GUI::loadedStyle.Colors[ImGuiCol_Tab] = { r * .85f, g * .85f, b * .85f, 1 };
		GUI::loadedStyle.Colors[ImGuiCol_TabActive] = { r * .85f, g * .85f, b * .85f, 1 };
		GUI::loadedStyle.Colors[ImGuiCol_TabHovered] = { r * .70f, g * .70f, b * .70f, 1 };
		GUI::loadedStyle.Colors[ImGuiCol_TabUnfocused] = { r * .60f, g * .60f, b * .60f, 1 };
		GUI::loadedStyle.Colors[ImGuiCol_TabUnfocusedActive] = { r * .60f, g * .60f, b * .60f, 1 };
	}
	else
	{
		GUI::loadedStyle.Colors[ImGuiCol_TitleBg] = { r, g, b, 1.f };
		GUI::loadedStyle.Colors[ImGuiCol_TitleBgActive] = { r, g, b, 1.f };
		GUI::loadedStyle.Colors[ImGuiCol_TitleBgCollapsed] = { r, g, b, 1.f };
	}
}

bool GUI::shouldRender()
{
	return isVisible && !shortcutLoop;
}
