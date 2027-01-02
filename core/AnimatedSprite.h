#pragma once
#include "Sprite.h"
#include <vector>
#include "mathUtils.h"

namespace lordcambion
{
	class AnimatedSprite;
}

// Sprite animata da una sequenza di frame.
class lordcambion::AnimatedSprite : public Sprite
{
	protected:

		std::vector<RectI> _frames;
		float _frameIterator;
		float _FPS;
		int _loops;
		int _loopsStored;
		bool _paused;
		bool _ended;

	public:

		AnimatedSprite(
			SDL_Texture* spritesheet,
			const std::vector<RectI>& frames,
			float FPS,
			const std::vector <int> resampling = std::vector<int>(),
			int loops = MAXINT);

		bool ended() const { return _ended; }
		float FPS() const { return _FPS; }
		void setFPS(float fps) { _FPS = fps; }
		float duration() const { return _frames.size() / _FPS; }
		float currentTime() const { return _frameIterator / _frames.size(); }
		void setPaused(bool paused) { _paused = paused; }


		virtual void update(float dt) override;

		virtual void reset() override;
};