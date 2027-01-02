#pragma once
#include "SDL.h"
#include "geometryUtils.h"

namespace lordcambion
{
	class Sprite;
}

// Sprite presa da un foglio: rettangolo sorgente e disegno.
class lordcambion::Sprite
{
	protected:

		SDL_Texture* _spritesheet;		// spritesheet texture
		RectI _rect;					// in spritesheets coordinates
		
	public:

		Sprite(
			SDL_Texture* spritesheet, 
			const RectI& rect = RectI());
		virtual ~Sprite() = default;
		RectI rect() { return _rect; }

		virtual void render(
			SDL_Renderer* renderer, 
			const RectF& drawRect,		// drawable area in scene coords
			Transform camera,			// scene2view transform
			const Point& pixelUnitSize,	// scene unit size in pixels
			float angle = 0,			// rotation in degrees, clockwise
			SDL_RendererFlip flip = SDL_FLIP_NONE,
			bool fit = true);			// fit within drawRect or expand

		SDL_Texture* getSpritesheet() { return _spritesheet; }
		virtual void update(float dt) {}

		virtual void reset() {}
};