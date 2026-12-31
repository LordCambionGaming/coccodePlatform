#pragma once
#include <map>
#include <string>
#include "SDL.h"
#include "geometryUtils.h"
#include "graphicsUtils.h"
#include "Singleton.h"

namespace lordcambion
{
	class Sprite;
	class SpriteFactory;
}

// SpriteFactory (singleton)
// - loads spritesheets
// - instances sprites by id
class lordcambion::SpriteFactory : public Singleton<SpriteFactory>
{
	friend class Singleton<SpriteFactory>;

	private:

		std::map<std::string, SDL_Texture*> _spriteSheets;
		std::map<std::string, std::vector< std::vector<RectI > > > _autoTiles;
		std::map<std::string, std::vector<RectI > > _autoComponents;

		// constructor inaccesible due to singleton
		SpriteFactory();

		// Carica un foglio e lo taglia in frame tutti uguali:
		// frameW x frameH pixel, cols colonne e rows righe.
		// I rettangoli dei frame finiscono in _autoTiles[id],
		// una riga del foglio per ogni riga della tabella.
		// mask e' il colore di sfondo da cancellare (trasparenza):
		// i pixel di quel colore non si vedono in gioco.
		void loadSheet(const std::string& id, const std::string& path,
			int frameW, int frameH, int cols, int rows,
			const Color& mask = { 0, 0, 0, 0 });

	public:

		~SpriteFactory();

		// factory methods
		Sprite* get(const std::string& id);
};
