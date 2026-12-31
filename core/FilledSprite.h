#pragma once
#include "Sprite.h"

namespace lordcambion
{
	class FilledSprite;
}

// Sprite ripetuta a piastrelle per riempire un'area.
class lordcambion::FilledSprite : public Sprite
{
	protected:

		Vec2Df _tileSize;				// tile size in scene coords

	public:

		FilledSprite(SDL_Texture* spritesheet, const RectI& rect = RectI(), Vec2Df tileSize = {0,0});

		virtual void render(
			SDL_Renderer* renderer,
			const RectF& drawRect,
			Transform camera,
			const Point& pixelUnitSize,
			float angle = 0,
			SDL_RendererFlip flip = SDL_FLIP_NONE,
			bool fit = true) override;
};