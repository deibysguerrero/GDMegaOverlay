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

	// Se activa si se usó alguna trampa en el intento actual
	inline bool cheatedThisAttempt = false;

	inline bool cheating()
	{
		return noclip || (speedhack && speed != 1.f) || noMirror;
	}

	inline bool blockProgress()
	{
		if (cheating())
			cheatedThisAttempt = true;

		return safeMode || (autoSafeMode && cheatedThisAttempt);
	}
}
