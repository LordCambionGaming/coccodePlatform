#include "Audio.h"
#include "SDL.h"
#include "fileUtils.h"
#include <iostream>

using namespace lordcambion;

Audio::Audio()
{
	if (SDL_Init(SDL_INIT_AUDIO))
		throw SDL_GetError();

	if(Mix_OpenAudio(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, 512))
		throw Mix_GetError();

	auto soundFiles = getFilesInDirectory(std::string(SDL_GetBasePath()) + "sounds");
	for (auto& f : soundFiles)
	{
		std::string name = getFileName(f, false);

		Mix_Chunk* chunk = Mix_LoadWAV((std::string(SDL_GetBasePath()) + "sounds/" + f).c_str());
		if (!chunk)
			std::cerr << Mix_GetError() << "\n";
		else
			_sounds[name] = chunk;
	}

	auto musicFiles = getFilesInDirectory(std::string(SDL_GetBasePath()) + "musics");
	for (auto& f : musicFiles)
	{
		std::string name = getFileName(f, false);

		Mix_Music* music = Mix_LoadMUS((std::string(SDL_GetBasePath()) + "musics/" + f).c_str());
		if (!music)
			std::cerr << Mix_GetError() << "\n";
		else
			_musics[name] = music;
	}
}

Audio::~Audio()
{
	for (auto& entry : _musics)
		Mix_FreeMusic(entry.second);
	for (auto& entry : _sounds)
		Mix_FreeChunk(entry.second);

	Mix_CloseAudio();
}

void Audio::playSound(const std::string& id, int loops)
{
	if (_sounds.find(id) == _sounds.end())
	{
		std::cerr << "Cannot find sound \"" << id << "\"\n";
		return;
	}

	Mix_PlayChannel(-1, _sounds[id], loops);
}

void Audio::playMusic(const std::string& id, int loops)
{
	if (_musics.find(id) == _musics.end())
	{
		std::cerr << "Cannot find music \"" << id << "\"\n";
		return;
	}

	Mix_PlayMusic(_musics[id], loops);
}

void Audio::resumeMusic()
{
	Mix_ResumeMusic();
}

void Audio::pauseMusic()
{
	Mix_PauseMusic();
}

void Audio::haltMusic()
{
	Mix_HaltMusic();
}