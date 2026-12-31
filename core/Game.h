#pragma once
#include "geometryUtils.h"
#include "Singleton.h"
#include <vector>

namespace lordcambion
{
	class Game;
	class Scene;
	class Window;
}

// Gioco principale: loop, pila delle scene ed eventi.
class lordcambion::Game : public Singleton<Game>
{ 
	friend class Singleton<Game>;

	public:

		enum class Rendering { SDL, SDL_CPU_SHADERS, SDL_OPENGL_SHADERS };

	protected:

		Window* _window;
		float _aspectRatio;					// -1 if free to vary
		std::vector<Scene*> _scenes;		// scenes stack
		int _scenesToPop;					// for popSceneLater
		bool _running;
		bool _reset;
		int _currentFPS;

		virtual void destroy();
		virtual void processEvents();

	public: 
		
		Game(
			const std::string& windowTitle = "Game", 
			const Point& windowSize = { 600,600 }, 
			float aspectRatio = -1,
			Rendering rendering = Rendering::SDL);

		Window* window() { return _window; }
		float aspectRatio() { return _aspectRatio; }
		int currentFPS() { return _currentFPS; }

		void pushScene(Scene* scene);
		void popScene();
		void popSceneLater() { _scenesToPop++; }

		virtual void dispatchEvent(SDL_Event& evt);

		virtual void init() {};

		virtual void run();

		virtual void quit() { _running = false; }
		virtual void reset() { _reset = true; }
};