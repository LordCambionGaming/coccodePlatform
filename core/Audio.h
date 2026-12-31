#pragma once
#include "SDL_mixer.h"
#include <map>
#include <string>
#include "Singleton.h"

namespace lordcambion
{
	class Audio;
}

// Audio: carica suoni e musiche una volta e li richiama per nome.
class lordcambion::Audio : public Singleton<Audio>
{
	friend class Singleton<Audio>;

	private:

		std::map< std::string, Mix_Chunk*> _sounds;
		std::map< std::string, Mix_Music*> _musics;

		// Creato solo dal Singleton.
		Audio();

	public:

		~Audio();

		void playSound(const std::string & id, int loops = 0);
		void playMusic(const std::string& id, int loops = -1);
		void resumeMusic();
		void pauseMusic();
		void haltMusic();
};