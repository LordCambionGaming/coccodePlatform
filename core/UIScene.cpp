#include "UIScene.h"
#include "Object.h"
#include "View.h"

using namespace lordcambion;

UIScene::UIScene(const RectF& rect, const Point& pixelUnitSize)
	: Scene(rect, pixelUnitSize)
{
	_view = new View(this, _rect);
}

void UIScene::update(float timeToSimulate)
{
	Scene::update(timeToSimulate);

	if (_active)
		for (auto& obj : _objects)
			obj->update(timeToSimulate);
}