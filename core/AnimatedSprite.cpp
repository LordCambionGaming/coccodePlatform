#include "AnimatedSprite.h"

using namespace lordcambion;

AnimatedSprite::AnimatedSprite(
	SDL_Texture* spritesheet,
	const std::vector<RectI>& frames,
	float FPS,
	const std::vector <int> resampling,
	int loops)
	: Sprite(spritesheet, frames[0])
{
	if (resampling.size())
		for (auto& i : resampling)
			_frames.push_back(frames[i]);
	else 
		_frames = frames;

	_loops = loops;
	_loopsStored = loops;
	_FPS = FPS;
	_frameIterator = 0;
	_paused = false;
	_ended = false;
}

void AnimatedSprite::update(float dt)
{
	Sprite::update(dt);

	if (_loops <= 0 || _paused)
		return;

	_frameIterator += _FPS * dt;

	while (_frameIterator >= _frames.size())
	{
		_frameIterator -= _frames.size();
		_loops--;
	}

	if (_loops <= 0)
	{
		_rect = _frames.back();
		_ended = true;
	}
	else
		_rect = _frames[static_cast<int>(_frameIterator)];
}

// Riparte dal primo frame.
void AnimatedSprite::reset()
{
	_ended = false;
	_frameIterator = 0;
	_loops = _loopsStored;
}