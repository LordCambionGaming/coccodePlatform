#pragma once
#include "Sprite.h"
#include <vector>

namespace lordcambion
{
	class TiledSprite;
}

// Sprite composta da piu tile dello stesso foglio.
class lordcambion::TiledSprite : public Sprite
{
	protected:

		std::vector<RectI> _tiles;		// row-wise sprite tiles
		Vec2Df _tileSize;				// tile size in sceen coords

	public:

		TiledSprite(
			SDL_Texture* spritesheet, 
			const std::vector<RectI>& tiles, 
			Vec2Df tileSize = {1,1},
			const std::vector <int> resampling = std::vector<int>());

		virtual void render(
			SDL_Renderer* renderer, 
			const RectF& drawRect, 
			Transform camera,
			const Point& pixelUnitSize,
			float angle = 0,			
			SDL_RendererFlip flip = SDL_FLIP_NONE,
			bool fit = true) override;
};