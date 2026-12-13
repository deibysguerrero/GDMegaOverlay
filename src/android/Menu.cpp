#include <Geode/Geode.hpp>
#include <imgui-cocos.hpp>

#include "Options.hpp"

using namespace geode::prelude;

namespace
{
	bool menuOpen = false;

	void load(char const* key, bool& value)
	{
		value = Mod::get()->getSavedValue<bool>(key, value);
	}

	void checkbox(char const* label, char const* key, bool& value)
	{
		if (ImGui::Checkbox(label, &value))
			Mod::get()->setSavedValue<bool>(key, value);
	}

	void drawOpenButton()
	{
		ImVec2 display = ImGui::GetIO().DisplaySize;
		ImGui::SetNextWindowPos({display.x * 0.02f, display.y * 0.5f}, ImGuiCond_FirstUseEver);

		ImGui::Begin("##open", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);
		if (ImGui::Button("GDMO"))
			menuOpen = true;
		ImGui::End();
	}

	void drawMenu()
	{
		ImVec2 display = ImGui::GetIO().DisplaySize;
		ImGui::SetNextWindowSize({display.x * 0.6f, display.y * 0.7f}, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowPos({display.x * 0.2f, display.y * 0.15f}, ImGuiCond_FirstUseEver);

		if (ImGui::Begin("GD Mega Overlay", &menuOpen, ImGuiWindowFlags_NoCollapse) && ImGui::BeginTabBar("##tabs"))
		{
			if (ImGui::BeginTabItem("Player"))
			{
				checkbox("NoClip", "noclip", opts::noclip);
				checkbox("No Death Effect", "no-death-effect", opts::noDeathEffect);
				checkbox("Solid Wave Trail", "solid-wave", opts::solidWaveTrail);
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Level"))
			{
				checkbox("Safe Mode", "safe-mode", opts::safeMode);
				checkbox("Auto Safe Mode", "auto-safe-mode", opts::autoSafeMode);
				checkbox("Copy Hack", "copy-hack", opts::copyHack);
				checkbox("No Mirror Portal", "no-mirror", opts::noMirror);
				checkbox("No Portal Lightning", "no-lightning", opts::noLightning);
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Global"))
			{
				checkbox("Speedhack", "speedhack", opts::speedhack);
				if (ImGui::SliderFloat("Speed", &opts::speed, 0.1f, 3.f, "%.2fx"))
					Mod::get()->setSavedValue<float>("speed", opts::speed);
				checkbox("Icon Bypass", "icon-bypass", opts::iconBypass);
				ImGui::EndTabItem();
			}

			ImGui::EndTabBar();
		}
		ImGui::End();
	}
}

$on_mod(Loaded)
{
	load("noclip", opts::noclip);
	load("no-death-effect", opts::noDeathEffect);
	load("solid-wave", opts::solidWaveTrail);
	load("safe-mode", opts::safeMode);
	load("auto-safe-mode", opts::autoSafeMode);
	load("copy-hack", opts::copyHack);
	load("no-mirror", opts::noMirror);
	load("no-lightning", opts::noLightning);
	load("speedhack", opts::speedhack);
	load("icon-bypass", opts::iconBypass);
	opts::speed = Mod::get()->getSavedValue<float>("speed", 1.f);

	ImGuiCocos::get().setup([] {
		// Escalar para pantallas táctiles
		float scale = CCDirector::get()->getOpenGLView()->getFrameSize().height / 480.f;
		ImGui::GetStyle().ScaleAllSizes(scale);
		ImGui::GetStyle().FontScaleMain = scale;
	}).draw([] {
		if (menuOpen)
			drawMenu();
		else
			drawOpenButton();
	});
}
