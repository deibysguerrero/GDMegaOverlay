#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <asp/fs/fs.hpp>

#include <algorithm>
#include <memory>
#include <span>
#include <vector>

#include "ffmpeg-api/events.hpp"
#include "Recorder.hpp"

using namespace geode::prelude;

namespace
{
	constexpr int FPS = 60;
	constexpr int HEIGHT = 720;

	std::unique_ptr<ffmpeg::events::Recorder> video;
	std::vector<uint8_t> pixels;
	std::string message;

	GLuint fbo = 0;
	GLuint texture = 0;
	int width = 0;

	void destroyBuffers()
	{
		if (texture)
			glDeleteTextures(1, &texture);
		if (fbo)
			glDeleteFramebuffers(1, &fbo);

		texture = 0;
		fbo = 0;
	}

	bool createBuffers()
	{
		GLint oldFBO = 0;
		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFBO);

		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

		glGenFramebuffers(1, &fbo);
		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

		bool const complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
		glBindFramebuffer(GL_FRAMEBUFFER, oldFBO);
		// Cocos guarda en caché la textura activa
		ccGLBindTexture2D(0);

		return complete;
	}

	// Prefiere el codificador por hardware de Android
	std::string pickCodec()
	{
		auto const codecs = ffmpeg::events::Recorder::getAvailableCodecs();

		for (auto const* wanted : {"h264_mediacodec", "libx264", "mpeg4"})
		{
			if (std::find(codecs.begin(), codecs.end(), wanted) != codecs.end())
				return wanted;
		}

		return codecs.empty() ? "" : codecs.front();
	}
}

bool recorder::isRecording() { return video != nullptr; }
int recorder::fps() { return FPS; }
std::string const& recorder::status() { return message; }

void recorder::start()
{
	auto play = PlayLayer::get();
	if (video || !play)
	{
		message = "Entra a un nivel para grabar";
		return;
	}

	if (!Loader::get()->getLoadedMod("eclipse.ffmpeg-api"))
	{
		message = "Instala y activa el mod FFmpeg API";
		return;
	}

	auto const codec = pickCodec();
	if (codec.empty())
	{
		message = "FFmpeg API no ofrece ningun codec";
		return;
	}

	auto const frame = CCDirector::get()->getOpenGLView()->getFrameSize();
	width = static_cast<int>(HEIGHT * frame.width / frame.height) & ~1;

	auto const directory = Mod::get()->getSaveDir() / "renders";
	std::error_code error;
	std::filesystem::create_directories(directory, error);
	auto const path = directory / fmt::format("{}-{}.mp4", play->m_level->m_levelID.value(), std::time(nullptr));

	ffmpeg::RenderSettings settings;
	settings.m_codec = codec;
	settings.m_width = width;
	settings.m_height = HEIGHT;
	settings.m_fps = FPS;
	settings.m_bitrate = 10000000;
	settings.m_outputFile = path;
	// glReadPixels entrega la imagen al revés
	settings.m_doVerticalFlip = true;

	auto instance = std::make_unique<ffmpeg::events::Recorder>();
	if (!instance->isValid())
	{
		message = "No se pudo crear el grabador";
		return;
	}

	auto result = instance->init(settings);
	if (result.isErr())
	{
		message = result.unwrapErr();
		return;
	}

	if (!createBuffers())
	{
		destroyBuffers();
		instance->stop();
		message = "No se pudo crear el buffer de video";
		return;
	}

	pixels.resize(static_cast<std::size_t>(width) * HEIGHT * 4);
	video = std::move(instance);
	message = fmt::format("Grabando: {}", utils::string::pathToString(path));
}

void recorder::stop()
{
	if (!video)
		return;

	video->stop();
	video.reset();
	destroyBuffers();
	message = "Video guardado en la carpeta renders del mod";
}

void recorder::captureFrame()
{
	auto play = PlayLayer::get();
	if (!video || !play || play->m_isPaused)
		return;

	auto director = CCDirector::get();

	GLint oldFBO = 0;
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glViewport(0, 0, width, HEIGHT);
	glClear(GL_COLOR_BUFFER_BIT);

	play->visit();

	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, width, HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

	glBindFramebuffer(GL_FRAMEBUFFER, oldFBO);
	director->setViewport();

	auto result = video->writeFrame(std::span<uint8_t const>(pixels));
	if (result.isErr())
	{
		auto const error = result.unwrapErr();
		recorder::stop();
		message = error;
	}
}

class $modify(PlayLayer)
{
	void onQuit()
	{
		recorder::stop();
		PlayLayer::onQuit();
	}
};
