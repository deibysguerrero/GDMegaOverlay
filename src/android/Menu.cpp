#include <Geode/Geode.hpp>
#include <imgui-cocos.hpp>

#include "Features.hpp"
#include "Options.hpp"
#include "Recorder.hpp"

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

	// El botón flotante se oculta mientras se juega o se edita (salvo en pausa)
	bool buttonHidden()
	{
		if (!opts::hideButtonInLevel)
			return false;

		if (auto play = PlayLayer::get())
			return !play->m_isPaused;

		if (auto editor = LevelEditorLayer::get())
		{
			auto scene = CCScene::get();
			return !editor->getChildByType<EditorPauseLayer>(0) && !(scene && scene->getChildByType<EditorPauseLayer>(0));
		}

		return false;
	}

	void drawOpenButton()
	{
		if (buttonHidden())
			return;

		ImVec2 display = ImGui::GetIO().DisplaySize;
		float size = display.y * 0.12f;
		ImGui::SetNextWindowPos({display.x * 0.02f, display.y * 0.5f}, ImGuiCond_FirstUseEver);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.f, 0.f});
		ImGui::Begin("##open", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground);

		ImVec2 pos = ImGui::GetCursorScreenPos();
		ImGui::InvisibleButton("##logo", {size, size});

		// Arrastrar mueve el botón, tocar abre el menú
		static bool dragged = false;
		if (ImGui::IsItemActivated())
			dragged = false;

		if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0, size * 0.15f))
		{
			dragged = true;
			ImVec2 window = ImGui::GetWindowPos();
			ImVec2 delta = ImGui::GetIO().MouseDelta;
			ImGui::SetWindowPos({window.x + delta.x, window.y + delta.y});
		}

		if (ImGui::IsItemDeactivated() && !dragged)
			menuOpen = true;

		auto path = utils::string::pathToString(Mod::get()->getResourcesDir() / "logo.png");
		if (auto texture = CCTextureCache::get()->addImage(path.c_str(), false))
		{
			ImGui::GetWindowDrawList()->AddImage(
				static_cast<ImTextureID>(texture->getName()), pos, {pos.x + size, pos.y + size});
		}

		ImGui::End();
		ImGui::PopStyleVar();
	}

	void drawLabels()
	{
		auto play = PlayLayer::get();
		std::string text;

		if (opts::labelFps)
			text += fmt::format("FPS: {:.0f}\n", ImGui::GetIO().Framerate);
		if (play && opts::labelPercent)
			text += fmt::format("{:.2f}%\n", play->getCurrentPercent());
		if (play && opts::labelAttempts)
			text += fmt::format("Intento {}\n", play->m_attempts);
		if (play && opts::labelJumps)
			text += fmt::format("Saltos: {}\n", play->m_jumps);
		if (play && opts::labelCps)
			text += fmt::format("CPS: {}\n", features::clicksPerSecond());

		ImVec2 display = ImGui::GetIO().DisplaySize;
		auto list = ImGui::GetForegroundDrawList();
		float size = display.y * 0.035f;

		if (!text.empty())
			list->AddText(ImGui::GetFont(), size, {size, size}, IM_COL32(255, 255, 255, 220), text.c_str());

		// Punto verde/rojo: si el intento sigue siendo legítimo
		if (play && opts::labelCheat)
		{
			bool cheated = opts::cheatedThisAttempt || opts::cheating();
			list->AddCircleFilled({display.x - size, size}, size * 0.4f,
				cheated ? IM_COL32(255, 60, 60, 255) : IM_COL32(60, 255, 60, 255));
		}
	}

	void drawMacroTab()
	{
		ImGui::Text("Acciones: %d", static_cast<int>(features::macroSize()));

		if (ImGui::Button(opts::macroRecording ? "Detener grabacion" : "Grabar"))
			features::toggleRecording();
		if (ImGui::Button(opts::macroPlaying ? "Detener reproduccion" : "Reproducir"))
			features::togglePlayback();

		static char const* status = "";
		if (ImGui::Button("Guardar"))
			status = features::saveMacro() ? "Guardado" : "Error al guardar";
		if (ImGui::Button("Cargar"))
			status = features::loadMacro() ? "Cargado" : "No hay macro de este nivel";

		ImGui::TextUnformatted(status);
		ImGui::TextWrapped("Empieza a grabar o reproducir y reinicia el nivel.");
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
				checkbox("Show Hitboxes", "hitboxes", opts::hitboxes);
				checkbox("Hitboxes On Death", "hitboxes-death", opts::hitboxesOnDeath);
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Level"))
			{
				checkbox("Safe Mode", "safe-mode", opts::safeMode);
				checkbox("Auto Safe Mode", "auto-safe-mode", opts::autoSafeMode);
				checkbox("Copy Hack", "copy-hack", opts::copyHack);
				checkbox("No Mirror Portal", "no-mirror", opts::noMirror);
				checkbox("No Portal Lightning", "no-lightning", opts::noLightning);
				checkbox("No Camera Shake", "no-shake", opts::noShake);
				checkbox("No Camera Zoom", "no-zoom", opts::noZoom);
				checkbox("Layout Mode", "layout", opts::layoutMode);
				checkbox("Startpos Switcher", "startpos", opts::startposSwitcher);

				if (opts::startposSwitcher && features::startPosCount() > 0)
				{
					if (ImGui::Button("<"))
						features::switchStartPos(-1);
					ImGui::SameLine();
					ImGui::Text("%d/%d", features::startPosIndex(), features::startPosCount());
					ImGui::SameLine();
					if (ImGui::Button(">"))
						features::switchStartPos(1);
				}
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Global"))
			{
				checkbox("Speedhack", "speedhack", opts::speedhack);
				if (ImGui::SliderFloat("Speed", &opts::speed, 0.1f, 3.f, "%.2fx"))
					Mod::get()->setSavedValue<float>("speed", opts::speed);
				checkbox("Icon Bypass", "icon-bypass", opts::iconBypass);
				checkbox("Text Length Bypass", "text-length", opts::textLength);
				checkbox("Character Filter Bypass", "char-filter", opts::charFilter);
				checkbox("Ocultar boton en nivel/editor", "hide-button", opts::hideButtonInLevel);
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Labels"))
			{
				checkbox("FPS", "label-fps", opts::labelFps);
				checkbox("Porcentaje", "label-percent", opts::labelPercent);
				checkbox("Intentos", "label-attempts", opts::labelAttempts);
				checkbox("Saltos", "label-jumps", opts::labelJumps);
				checkbox("CPS", "label-cps", opts::labelCps);
				checkbox("Indicador de trampas", "label-cheat", opts::labelCheat);
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Recorder"))
			{
				if (ImGui::Button(recorder::isRecording() ? "Detener" : "Grabar nivel"))
				{
					if (recorder::isRecording())
						recorder::stop();
					else
						recorder::start();
				}

				ImGui::TextWrapped("720p, 60 FPS, sin audio. Requiere el mod FFmpeg API.");
				ImGui::TextWrapped("%s", recorder::status().c_str());
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Macrobot"))
			{
				drawMacroTab();
				ImGui::EndTabItem();
			}

			ImGui::EndTabBar();
		}
		ImGui::End();
	}
}

void features::requestMenu()
{
	menuOpen = true;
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
	load("hitboxes", opts::hitboxes);
	load("hitboxes-death", opts::hitboxesOnDeath);
	load("layout", opts::layoutMode);
	load("startpos", opts::startposSwitcher);
	load("no-shake", opts::noShake);
	load("no-zoom", opts::noZoom);
	load("text-length", opts::textLength);
	load("char-filter", opts::charFilter);
	load("label-fps", opts::labelFps);
	load("label-percent", opts::labelPercent);
	load("label-attempts", opts::labelAttempts);
	load("label-jumps", opts::labelJumps);
	load("label-cps", opts::labelCps);
	load("label-cheat", opts::labelCheat);
	load("hide-button", opts::hideButtonInLevel);
	opts::speed = Mod::get()->getSavedValue<float>("speed", 1.f);

	ImGuiCocos::get().setup([] {
		// Escalar para pantallas táctiles
		float scale = CCDirector::get()->getOpenGLView()->getFrameSize().height / 480.f;
		ImGui::GetStyle().ScaleAllSizes(scale);
		ImGui::GetStyle().FontScaleMain = scale;
	}).draw([] {
		drawLabels();

		if (menuOpen)
			drawMenu();
		else
			drawOpenButton();
	});
}
