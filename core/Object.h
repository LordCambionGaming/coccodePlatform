#pragma once
#include <map>
#include "Scheduler.h"
#include "stringUtils.h"
#include "geometryUtils.h"

namespace lordcambion
{
	class Scene;
	class Object;
}

// Oggetto base della scena: posizione, livello e azioni a tempo.
class lordcambion::Object
{
	public:

		RectF _rect;	// subclasses must use getter/setter

	protected:

		Scene* _scene;
		int _layer;
		int _id;
		bool _freezed;	// if false, does not update
		bool _killed;
		int _itersFromKilled;
		float _timeElapsed;		// internal usage to keep track of elapsed time
		bool _persistent;
		std::map<std::string, Scheduler> _schedulers;

		friend class Scene;

	public:

		Object(Scene* scene, const RectF& rect, int layer = 0);
		virtual ~Object() {}

		const RectF& rect() const { return _rect; }
		virtual void setRect(const RectF& newRect);
		virtual const PointF& pos() const { return _rect.pos; }
		virtual void setPos(const PointF& newPos);
		PointF size() const { return _rect.size; }
		virtual void setSize(const PointF& newSize) { _rect.size = newSize; }
		int layer() const { return _layer; }
		virtual void setLayer(int newLayer) { _layer = newLayer; }
		bool freezed() const { return _freezed; }
		virtual void setFreezed(bool on) { _freezed = on; }
		void toggleFreezed() { _freezed = !_freezed; }
		Scene* scene() const { return _scene; }
		bool killed() const { return _killed; }
		bool isPersistent() const { return _persistent; }
		void setPersistent(bool v) { _persistent = v; }

		virtual bool contains(const Vec2Df& p) { return _rect.contains(p); }
		virtual bool intersectsRect(const RectF& r) { return _rect.intersects(r); }
		virtual bool intersectsRectShallow(const RectF& r) { return _rect.intersects(r); }
		virtual bool intersectsLine(const LineF& line, float& tNear) { float tFar;  return _rect.intersectsLine(line.start, line.end, tNear, tFar); }

		virtual void update(float dt);

		virtual void schedule(const std::string& id, float delaySeconds, std::function<void()> action, int loop = 0, bool overwrite = true);
		virtual void unschedule(const std::string& id);

		template <class T>
		T to() { return dynamic_cast<T>(this); }

		virtual void kill();

		int id() const { return _id; }
		virtual std::string name() { return strprintf("Object[%d]", _id); }
};