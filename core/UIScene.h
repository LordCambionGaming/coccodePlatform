#pragma once
#include "Scene.h"

namespace lordcambion
{
	class UIScene;
}

// Scena di interfaccia con tempo variabile, non a passi fissi.
class lordcambion::UIScene : public Scene
{
	public:

		UIScene(const RectF& rect, const Point& pixelUnitSize);
		~UIScene() override = default;

		virtual void update(float timeToSimulate) override;
};