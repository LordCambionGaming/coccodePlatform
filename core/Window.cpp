#include <algorithm>
#include "Window.h"
#include "Scene.h"

using namespace lordcambion;

Window::Window(const std::string& title, int width, int height)
{
	_window = nullptr;
	_renderer = nullptr;
	_title = title;
	_color = Color(128, 128, 128);
	_width = width;
	_height = height;

	if (SDL_Init(SDL_INIT_VIDEO))
		throw SDL_GetError();
}

void Window::init()
{
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
	preWindowCreation();
	initWindow();
	initRenderer();
}

Window::~Window()
{

	SDL_DestroyRenderer(_renderer);
	SDL_DestroyWindow(_window);
}

Uint32 Window::rendererFlags()
{
	return SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC;
}

Uint32 Window::windowFlags()
{
	return SDL_WINDOW_RESIZABLE;
}

void Window::initWindow()
{
	_window = SDL_CreateWindow(
		_title.c_str(),
		SDL_WINDOWPOS_CENTERED,
		SDL_WINDOWPOS_CENTERED,
		_width,
		_height,
		windowFlags()
	);
	if (!_window)
		throw SDL_GetError();
}

void Window::initRenderer()
{
	_renderer = SDL_CreateRenderer(
		_window,
		-1,
		rendererFlags()
	);
	if (!_renderer)
		throw SDL_GetError();

	SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);

	resize(_width, _height);
}

void Window::applyLogicalSize()
{
	if (!_renderer)
		return;
	SDL_RenderSetLogicalSize(_renderer, 1280, 720);
	SDL_RenderSetIntegerScale(_renderer, SDL_FALSE);
}

void Window::toggleFullscreen()
{
	if (!_window)
		return;
	const Uint32 flags = SDL_GetWindowFlags(_window);
	const bool fullscreen =
		(flags & (SDL_WINDOW_FULLSCREEN |
		          SDL_WINDOW_FULLSCREEN_DESKTOP)) != 0;
	SDL_SetWindowFullscreen(
		_window, fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
	applyLogicalSize();
}

void Window::render(const std::vector<Scene*>& scenes)
{
	applyLogicalSize();
	SDL_SetRenderDrawColor(_renderer, _color.r, _color.g, _color.b, 255);
	SDL_RenderClear(_renderer);

	for (auto scene : scenes)
		scene->render();

	SDL_RenderPresent(_renderer);
}

void Window::resize(int newWidth, int newHeight)
{
	// Registra solo la nuova misura: richiamare SetWindowSize
	// durante resize/fullscreen rompe viewport e coordinate mouse.
	_width = newWidth;
	_height = newHeight;
	applyLogicalSize();
}