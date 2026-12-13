#pragma once
#include <cstddef>

// Funciones con estado propio (Features.cpp), usadas desde el menú
namespace features
{
	// Abre el menú (definida en Menu.cpp)
	void requestMenu();

	int clicksPerSecond();

	int startPosCount();
	int startPosIndex();
	void switchStartPos(int direction);

	std::size_t macroSize();
	void toggleRecording();
	void togglePlayback();
	bool saveMacro();
	bool loadMacro();
}
