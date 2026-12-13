#pragma once
#include <Geode/Geode.hpp>

// Versión para Android: todo son hooks de Geode, sin direcciones de memoria.
namespace opts
{
	inline bool noclip = false;
	inline bool speedhack = false;
	inline float speed = 1.f;
	inline bool safeMode = false;
	inline bool autoSafeMode = true;
	inline bool noDeathEffect = false;
	inline bool solidWaveTrail = false;
	inline bool noLightning = false;
	inline bool noMirror = false;
	inline bool copyHack = false;
	inline bool iconBypass = false;
	inline bool hitboxes = false;
	inline bool hitboxesOnDeath = false;
	inline bool layoutMode = false;
	inline bool startposSwitcher = false;
	inline bool noShake = false;
	inline bool noZoom = false;
	inline bool textLength = false;
	inline bool charFilter = false;
	inline bool labelFps = false;
	inline bool labelPercent = false;
	inline bool labelAttempts = false;
	inline bool labelJumps = false;
	inline bool labelCps = false;
	inline bool labelCheat = false;
	inline bool hideButtonInLevel = true;

	// Se activa si se usó alguna trampa en el intento actual
	inline bool cheatedThisAttempt = false;

	inline bool macroRecording = false;
	inline bool macroPlaying = false;

	inline bool cheating()
	{
		return noclip || (speedhack && speed != 1.f) || noMirror || noZoom
			|| hitboxes || layoutMode || macroPlaying;
	}

	inline bool blockProgress()
	{
		if (cheating())
			cheatedThisAttempt = true;

		return safeMode || (autoSafeMode && cheatedThisAttempt);
	}
}
