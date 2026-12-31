#include <algorithm>
#include "Game.h"
#include "Window.h"
#include "Scene.h"
#include "timeUtils.h"

using namespace lordcambion;

Game::Game(
	const std::string& windowTitle, 
	const Point& windowSize, 
	float aspectRatio,
	Rendering rendering)
{
	_aspectRatio = aspectRatio;
	_scenesToPop = 0;
	_running = false;
	_reset = false;
	_running = false;

	if (rendering == Rendering::SDL)
		_window = new Window(windowTitle, int(_aspectRatio * windowSize.x), windowSize.y);
	else
		throw "Shader rendering removed in Coccode clean core: use Rendering::SDL";
	_window->init();
	_currentFPS = 0;
}

void Game::run()
{
	_running = true;

	FPS fps;
	Timer <float> frameTimer;

	while (_running)
	{
		processEvents();

		float frameTime = frameTimer.restart();
		for (int i = int(_scenes.size()) - 1; i >= 0; i--)
		{
			_scenes[i]->update(frameTime);
			if (_scenes[i]->blocking())
				break;
		}

		_window->render(_scenes);

		if (fps.update(false))
			_currentFPS = int(round(fps.lastFPS()));
	}

	destroy();
}

void Game::destroy()
{
	for (auto scene : _scenes)
		delete scene;

	if(_window)
		delete _window;

	SDL_Quit();
}

void Game::processEvents()
{
	SDL_Event evt;
	while (SDL_PollEvent(&evt))
		dispatchEvent(evt);

	// Le scene da cancellare aspettano la fine degli eventi: cosi nessuno usa oggetti gia morti.
	for (; _scenesToPop > 0; _scenesToPop--)
		popScene();
	
	if (_reset)
	{
		_reset = false;
		for (auto scene : _scenes)
			delete scene;
		_scenes.clear();
		init();
	}
}

void Game::dispatchEvent(SDL_Event& evt)
{
	if (evt.type == SDL_QUIT)
	{
		_running = false;
		return;
	}

	if (evt.type == SDL_KEYDOWN && !evt.key.repeat &&
	    (evt.key.keysym.sym == SDLK_F11 ||
	     (evt.key.keysym.sym == SDLK_RETURN &&
	      (evt.key.keysym.mod & KMOD_ALT))))
	{
		_window->toggleFullscreen();
		return;
	}

	// Gli eventi finestra vanno a tutte le scene, per adattare le viste.
	if (evt.type == SDL_WINDOWEVENT)
	{
		if (evt.window.event == SDL_WINDOWEVENT_RESIZED ||
		    evt.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
			_window->resize(evt.window.data1, evt.window.data2);

		for (auto& scene : _scenes)
			scene->event(evt);
	}

	// Gli altri eventi scendono dalla scena in alto.
	// Una scena bloccante ferma la propagazione.
	else if (_scenes.size())
	{
		for (int i = int(_scenes.size()) - 1; i >= 0; i--)
		{
			_scenes[i]->event(evt);
			if (_scenes[i]->blocking())
				break;
		}
	}
}

void Game::pushScene(Scene* scene)
{
	_scenes.push_back(scene);
}

void Game::popScene()
{
	if (_scenes.size())
	{
		delete _scenes.back();
		_scenes.pop_back();
	}
}