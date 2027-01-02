#include "SpriteFactory.h"
#include "SDL_image.h"
#include "graphicsUtils.h"
#include "sdlUtils.h"
#include "Window.h"
#include "AnimatedSprite.h"
#include "TiledSprite.h"
#include "FilledSprite.h"
#include "Game.h"
#include <iostream>
#include <cstdlib>

using namespace lordcambion;

SpriteFactory::SpriteFactory()
{
	if (IMG_Init(IMG_INIT_PNG) == 0)
	{
		SDL_Log("Unable to initialize SDL_image: %s", SDL_GetError());
		return;
	}

	// I fogli del nostro gioco. Per ogni foglio diciamo quanto e'
	// grande un frame e quante colonne e righe ci sono.
	// Il foglio di Coccode ha lo sfondo magenta: glielo passiamo
	// come colore da cancellare, cosi' intorno a lui e' trasparente.
	loadSheet("coccode", "assets/coccode.png", 16, 16, 12, 1, { 255, 0, 255 });
	loadSheet("pollo", "assets/critters/coccode_pollo.png", 16, 16, 7, 10);
	loadSheet("chicken", "assets/critters/crt_chicken.png", 16, 16, 7, 10);
	loadSheet("duck", "assets/critters/crt_duck.png", 16, 16, 6, 10);
	loadSheet("dog", "assets/critters/crt_dog.png", 32, 32, 6, 10);
	loadSheet("cat", "assets/critters/crt_cat.png", 32, 32, 6, 10);

	// Animali del porcile (Cozy Critters): righe idle/walk/azione.
	for (const char* a : { "maiale", "mucca", "pecora", "coniglio", "rana", "cerbiatto" })
		loadSheet(a, std::string("assets/critters/") + a + ".png", 32, 32, 7, 10);
	loadSheet("pulcino", "assets/critters/pulcino.png", 16, 16, 7, 10);

	// Mappa tutta sprite: tileset nostro 16x16 e props 32x32
	// (sole, nuvole, alberi, case di sfondo, ruota del mulino).
	// Sfondo magenta da cancellare, come per Coccode.
	loadSheet("tiles", "assets/tiles.png", 16, 16, 16, 8, { 255, 0, 255 });
	loadSheet("props", "assets/props.png", 32, 32, 9, 1, { 255, 0, 255 });
	loadSheet("birds", "assets/birds.png", 16, 16, 3, 2, { 255, 0, 255 });
	// Interno casa e oggetti: tutto sprite, niente forme
	// disegnate in codice nel mondo. Fiammiferi sprite veri.
	loadSheet("interior", "assets/interior.png", 64, 64, 8, 3, { 255, 0, 255 });
	loadSheet("objects", "assets/objects.png", 64, 64, 8, 1, { 255, 0, 255 });
	loadSheet("matches", "assets/matches.png", 64, 32, 3, 1, { 255, 0, 255 });
	loadSheet("village", "assets/village.png", 64, 64, 8, 2, { 255, 0, 255 });
	loadSheet("night", "assets/night.png", 64, 64, 4, 1, { 255, 0, 255 });
	loadSheet("background", "assets/background.png", 128, 128, 8, 2, { 255, 0, 255 });
	loadSheet("underground", "assets/underground.png", 64, 64, 8, 1, { 255, 0, 255 });
	loadSheet("paper", "assets/paper.png", 128, 64, 1, 1, { 255, 0, 255 });
	loadSheet("paper_blank", "assets/paper_blank.png", 128, 64, 1, 1, { 255, 0, 255 });
}

void SpriteFactory::loadSheet(const std::string& id, const std::string& path,
	int frameW, int frameH, int cols, int rows, const Color& mask)
{
	SDL_Renderer* renderer = Game::instance()->window()->renderer();

	// La cartella assets sta vicino all'eseguibile. Se li' non
	// c'e', proviamo nella cartella da cui e' partito il gioco.
	SDL_Texture* tex = nullptr;
	char* base = SDL_GetBasePath();
	try
	{
		tex = loadTexture(renderer, std::string(base ? base : "") + path, mask);
	}
	catch (const std::string&)
	{
		try { tex = loadTexture(renderer, path, mask); }
		catch (const std::string& e) { std::cerr << e << "\n"; }
	}
	if (base)
		SDL_free(base);
	if (!tex)
		return;

	// Pixel netti: ingrandendo il frame non deve sfumare.
	SDL_SetTextureScaleMode(tex, SDL_ScaleModeNearest);
	_spriteSheets[id] = tex;

	// Taglio il foglio in frame: una riga della tabella per
	// ogni riga del foglio, come facevano gli autoTiles.
	_autoTiles[id].clear();
	for (int y = 0; y < rows; y++)
	{
		std::vector<RectI> row;
		for (int x = 0; x < cols; x++)
			row.push_back(RectI(x * frameW, y * frameH, frameW, frameH));
		_autoTiles[id].push_back(row);
	}
}

SpriteFactory::~SpriteFactory()
{
	// todo: deallocate all assets
}

// Prende count frame di fila da una riga del foglio.
static std::vector<RectI> framesInRow(
	const std::vector<std::vector<RectI>>& tiles, int row, int first, int count)
{
	return { tiles[row].begin() + first, tiles[row].begin() + first + count };
}

Sprite* SpriteFactory::get(const std::string& id)
{
	// "maiale_idle", "mucca_azione"...: righe che guardano a destra.
	for (const char* a : { "maiale", "mucca", "pecora", "coniglio", "rana", "cerbiatto", "pulcino" })
	{
		const std::string n = a;
		if (id == n + "_idle")
			return new AnimatedSprite(_spriteSheets[n], framesInRow(_autoTiles[n], 3, 0, 4), 2.2f);
		if (id == n + "_walk")
			return new AnimatedSprite(_spriteSheets[n], framesInRow(_autoTiles[n], 7, 0, 6), 8);
		if (id == n + "_azione")
			return new AnimatedSprite(_spriteSheets[n], framesInRow(_autoTiles[n], 9, 0, 6), 5);
	}

	// Coccode: un foglio solo, 12 frame in fila.
	// idle 0-1, corsa 2-5, salto 6, caduta 7-8, planata 9-10, atterraggio 11.
	if (id == "coccode_cover")
		return new Sprite(_spriteSheets["coccode"], _autoTiles["coccode"][0][0]);
	else if (id == "coccode_idle")
		return new AnimatedSprite(_spriteSheets["coccode"],
			framesInRow(_autoTiles["coccode"], 0, 0, 2), 2, { 0, 0, 0, 1 });
	else if (id == "coccode_run")
		return new AnimatedSprite(_spriteSheets["coccode"],
			framesInRow(_autoTiles["coccode"], 0, 2, 4), 10);
	else if (id == "coccode_jump")
		return new Sprite(_spriteSheets["coccode"], _autoTiles["coccode"][0][6]);
	else if (id == "coccode_fall")
		return new AnimatedSprite(_spriteSheets["coccode"],
			framesInRow(_autoTiles["coccode"], 0, 7, 2), 9);
	else if (id == "coccode_glide")
		return new AnimatedSprite(_spriteSheets["coccode"],
			framesInRow(_autoTiles["coccode"], 0, 9, 2), 3);
	else if (id == "coccode_land")
		return new Sprite(_spriteSheets["coccode"], _autoTiles["coccode"][0][11]);

	// Forma animale: pollo del pack ricolorato.
	// Riga 3 sta fermo, riga 7 cammina, come nel pack.
	else if (id == "pollo_idle")
		return new AnimatedSprite(_spriteSheets["pollo"],
			framesInRow(_autoTiles["pollo"], 3, 0, 4), 2.2f);
	else if (id == "pollo_walk")
		return new AnimatedSprite(_spriteSheets["pollo"],
			framesInRow(_autoTiles["pollo"], 7, 0, 6), 8);

	// Animali del villaggio, idle del pack (riga 3).
	else if (id == "chicken_idle")
		return new AnimatedSprite(_spriteSheets["chicken"],
			framesInRow(_autoTiles["chicken"], 3, 0, 4), 2.2f);
	else if (id == "duck_idle")
		return new AnimatedSprite(_spriteSheets["duck"],
			framesInRow(_autoTiles["duck"], 3, 0, 4), 2.2f);
	else if (id == "dog_idle")
		return new AnimatedSprite(_spriteSheets["dog"],
			framesInRow(_autoTiles["dog"], 3, 0, 4), 2.2f);
	else if (id == "cat_idle")
		return new AnimatedSprite(_spriteSheets["cat"],
			framesInRow(_autoTiles["cat"], 3, 0, 4), 2.2f);
	// Camminata del pack (riga 7): niente animali-statua.
	else if (id == "chicken_walk")
		return new AnimatedSprite(_spriteSheets["chicken"],
			framesInRow(_autoTiles["chicken"], 7, 0, 6), 8);
	else if (id == "duck_walk")
		return new AnimatedSprite(_spriteSheets["duck"],
			framesInRow(_autoTiles["duck"], 7, 0, 6), 8);
	else if (id == "dog_walk")
		return new AnimatedSprite(_spriteSheets["dog"],
			framesInRow(_autoTiles["dog"], 7, 0, 6), 8);
	else if (id == "cat_walk")
		return new AnimatedSprite(_spriteSheets["cat"],
			framesInRow(_autoTiles["cat"], 7, 0, 6), 8);

	// Tile della mappa: "tile_12" e' il tile numero 12 del foglio,
	// contato da sinistra a destra, riga per riga. Stessa cosa per
	// le props di sfondo: "prop_2".
	else if (id.rfind("tile_", 0) == 0)
	{
		int n = std::atoi(id.c_str() + 5);
		return new Sprite(_spriteSheets["tiles"],
			_autoTiles["tiles"][n / 16][n % 16]);
	}
	// Uccelli di sfondo: "bird_0".."bird_5", tre frame d'ala
	// per due colori.
	else if (id.rfind("bird_", 0) == 0)
	{
		int n = std::atoi(id.c_str() + 5);
		return new Sprite(_spriteSheets["birds"],
			_autoTiles["birds"][n / 3][n % 3]);
	}
	else if (id.rfind("interior_", 0) == 0)
	{
		int n = std::atoi(id.c_str() + 9);
		return new Sprite(_spriteSheets["interior"],
			_autoTiles["interior"][n / 8][n % 8]);
	}
	else if (id.rfind("object_", 0) == 0)
	{
		int n = std::atoi(id.c_str() + 7);
		return new Sprite(_spriteSheets["objects"],
			_autoTiles["objects"][0][n]);
	}
	else if (id == "match" || id == "match_ghost" || id == "match_glow")
	{
		int n = id == "match" ? 0 : (id == "match_ghost" ? 1 : 2);
		return new Sprite(_spriteSheets["matches"],
			_autoTiles["matches"][0][n]);
	}
	else if (id.rfind("village_", 0) == 0)
	{
		int n = std::atoi(id.c_str() + 8);
		return new Sprite(_spriteSheets["village"],
			_autoTiles["village"][n / 8][n % 8]);
	}
	else if (id.rfind("night_", 0) == 0)
	{
		int n = std::atoi(id.c_str() + 6);
		return new Sprite(_spriteSheets["night"],
			_autoTiles["night"][0][n]);
	}
	else if (id.rfind("bg_", 0) == 0)
	{
		int n = std::atoi(id.c_str() + 3);
		return new Sprite(_spriteSheets["background"],
			_autoTiles["background"][n / 8][n % 8]);
	}
	else if (id.rfind("underground_", 0) == 0)
	{
		int n = std::atoi(id.c_str() + 12);
		return new Sprite(_spriteSheets["underground"],
			_autoTiles["underground"][0][n % 8]);
	}
	else if (id == "paper" || id == "paper_blank")
		return new Sprite(_spriteSheets[id], _autoTiles[id][0][0]);
	else if (id.rfind("prop_", 0) == 0)
	{
		int n = std::atoi(id.c_str() + 5);
		return new Sprite(_spriteSheets["props"], _autoTiles["props"][0][n]);
	}

	else
	{
		std::cerr << "Cannot find sprite \"" << id << "\"\n";
		return nullptr;
	}
}
