#pragma once
#include <string>
#include "SDL.h"
#include "graphicsUtils.h"

namespace lordcambion
{
	class Window;
	class Scene;
}

// Finestra SDL e renderer delle scene.
class lordcambion::Window
{
	protected:

		SDL_Window* _window;		// SDL window handle
		SDL_Renderer* _renderer;	// SDL renderer handle
		Color _color;				// window attribute
		int _height, _width;		// window attribute
		std::string _title;			// window attribute
		
		virtual Uint32 windowFlags();
		virtual Uint32 rendererFlags();
		virtual void preWindowCreation() {}
		virtual void initWindow();
		virtual void initRenderer();

	public:

		Window(const std::string& title, int width, int height);
		~Window();

		virtual void init();

		SDL_Renderer* renderer() { return _renderer; }
		void setColor(const Color& c) { _color = c; }

		virtual void render(const std::vector<Scene*> & scenes);

		virtual void resize(int newWidth, int newHeight);
		void toggleFullscreen();
		void applyLogicalSize();
};