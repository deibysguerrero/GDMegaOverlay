#pragma once
#include <string>

// Grabador de video (sin audio) usando el mod FFmpeg API
namespace recorder
{
	bool isRecording();
	void start();
	void stop();

	int fps();
	// Se llama después de cada paso del juego mientras se graba
	void captureFrame();

	std::string const& status();
}
