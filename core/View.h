#pragma once
#include "geometryUtils.h"

namespace lordcambion
{
	class Scene;
	class View;
}

// Camera della scena: disegna solo cio che entra nella vista.
class lordcambion::View
{
	private:

		RectF _rect;				// view rect in scene coords
		Scene* _scene;				// scene (or world)
		RectF _viewport;			// viewport in relative [0,1] window coords
		RectF _viewportAbs;			// viewport in absolute window coords
		PointF _magf;				// view rect to viewport ratio (magnification factor)			
		Transform _scene2view;		// scene 2 view transform		
		Transform _view2scene;		// view 2 scene transform
		float _aspectRatio;			// fixed width/height aspect ratio (0 = not fixed)
		RectF _clipRect;			// in relative [0,1] coords; if not set, _viewport is used
		RectF _clipRectAbs;			// in absolute window coords

	public:

		View(Scene* scene, const RectF& rect);

		Scene* scene() { return _scene; }
		void setScene(Scene* scene);
		const RectF& rect() const { return _rect; }
		void setRect(const RectF& r);
		const RectF& viewport() const { return _viewport; }
		PointF magf() const { return _magf; }
		void setViewport(const RectF& r) { _viewport = r; updateViewport();}
		void setFixedAspectRatio(float ratio) { _aspectRatio = ratio; updateViewport(); }
		void setX(float x) { _rect.pos.x = x; }
		void setY(float y) { _rect.pos.y = y; }
		void setClipRect(const RectF& clipRect) { _clipRect = clipRect; updateViewport(); }

		void render();

		void move(const Vec2Df& ds);
		void move(float dx, float dy);
		void scale(float f);
		void setPos(const Vec2Df& newPos);

		void updateViewport();

		PointF mapToScene(const PointF& p);
		PointF mapFromScene(const PointF& p);
		PointF mapToScene(float x, float y);
		PointF mapToScene(int x, int y);
		PointF mapFromScene(float x, float y);
		RectF mapToScene(const RectF& r);
		RectF mapFromScene(const RectF& r);
};