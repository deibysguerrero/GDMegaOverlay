#include "AutoDeafen.h"
#include "../Settings.hpp"

#include "ConstData.h"

#include <Geode/modify/PlayLayer.hpp>
using namespace geode::prelude;

#ifdef GEODE_IS_WINDOWS
#include <WinUser.h>
#endif

void AutoDeafen::toggleDeafen()
{
#ifdef GEODE_IS_WINDOWS
	int muteKey = Settings::get<int>("level/auto_deafen/mute_key", 0);
	muteKey = ConvertImGuiKeyToEnum((ImGuiKey)muteKey);
	keybd_event(VK_MENU, 0x38, 0, 0);
	keybd_event(muteKey, 0, KEYEVENTF_EXTENDEDKEY | 0, 0);
	keybd_event(muteKey, 0, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
	keybd_event(VK_MENU, 0x38, KEYEVENTF_KEYUP, 0);
#else
	// TODO(android): keybd_event() is Win32-only global key injection used
	// to send ALT+<mute key> to Discord's desktop client. There is no
	// equivalent on Android (no global synthetic key injection without an
	// AccessibilityService, and the Discord mobile app doesn't use a
	// push-to-mute hotkey the same way). Auto Deafen is a no-op here until
	// an Android-specific mechanism is designed.
#endif
}

class $modify(PlayLayer)
{
	void postUpdate(float dt)
	{
		PlayLayer::postUpdate(dt);

		bool enabled = Settings::get<bool>("level/auto_deafen/enabled", false);

		if (!enabled)
			return;

		float deafenPercent = Settings::get<float>("level/auto_deafen/percent", 50.f);

		float percent = PlayLayer::getCurrentPercent();

		if (!this->m_player1->m_isDead && !this->m_player2->m_isDead && percent > deafenPercent && !AutoDeafen::deafened)
		{
			AutoDeafen::toggleDeafen();
			AutoDeafen::deafened = true;
		}
	}

	void destroyPlayer(PlayerObject* p0, GameObject* p1)
	{
		PlayLayer::destroyPlayer(p0, p1);

		if (p0 && p0->m_isDead && AutoDeafen::deafened)
		{
			AutoDeafen::toggleDeafen();
			AutoDeafen::deafened = false;
		}
	}

	void resetLevel()
	{
		PlayLayer::resetLevel();

		if (AutoDeafen::deafened)
		{
			AutoDeafen::toggleDeafen();
			AutoDeafen::deafened = false;
		}
	}

	void levelComplete()
	{
		PlayLayer::levelComplete();

		if (AutoDeafen::deafened)
		{
			AutoDeafen::toggleDeafen();
			AutoDeafen::deafened = false;
		}
	}

	void onQuit()
	{
		PlayLayer::onQuit();

		if (AutoDeafen::deafened)
		{
			AutoDeafen::toggleDeafen();
			AutoDeafen::deafened = false;
		}
	}
};
