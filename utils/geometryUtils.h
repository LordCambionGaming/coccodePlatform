#pragma once
#include <ostream>
#include <string>
#include <cmath>
#include <functional>
#include <array>
#include <limits>
#include <vector>
#include "SDL.h"

#ifdef BOX2D_UTILS
#include "box2d/box2d.h"
#endif

namespace lordcambion
{
	template <class T>
	struct Vec2D
	{
		T x = 0;
		T y = 0;

		Vec2D() : x(0), y(0) {}
		Vec2D(T _x, T _y) : x(_x), y(_y) {}
		Vec2D(const Vec2D& v) : x(v.x), y(v.y) {}

		T mag() const { return T(std::sqrt(x * x + y * y)); }
		T mag2() const { return x * x + y * y; }
		T versX() const { return x ? x / std::abs(x) : 0; }
		T versY() const { return y ? y / std::abs(y) : 0; }
		Vec2D  norm() const { T r = 1 / mag(); return Vec2D(x * r, y * r); }
		Vec2D  perp(bool yUp = false) const { return yUp ? Vec2D(y, -x) : Vec2D(-y, x); } // clockwise
		Vec2D  floor() const { return Vec2D(std::floor(x), std::floor(y)); }
		Vec2D  ceil() const { return Vec2D(std::ceil(x), std::ceil(y)); }
		Vec2D  max(const Vec2D& v) const { return Vec2D(std::max(x, v.x), std::max(y, v.y)); }
		Vec2D  min(const Vec2D& v) const { return Vec2D(std::min(x, v.x), std::min(y, v.y)); }
		T dot(const Vec2D& v) const { return this->x * v.x + this->y * v.y; }
		T cross(const Vec2D& v) const { return this->x * v.y - this->y * v.x; }
		T distance(const Vec2D& p) const { return std::sqrt((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y)); }
		T angle(bool yUp) const { return std::atan2(yUp ? y : -y, x); }

		// Rotazione in radianti, antioraria.
		Vec2D rot(T angle, const Vec2D& center, bool yUp = false) const
		{
			if(yUp)
				return Vec2D(
					(x - center.x) * cos(angle) - (y - center.y) * sin(angle) + center.x,
				    (x - center.x) * sin(angle) + (y - center.y) * cos(angle) + center.y
				);
			else
				return Vec2D(
					(x - center.x) * cos(angle) + (y - center.y) * sin(angle) + center.x,
				   -(x - center.x) * sin(angle) + (y - center.y) * cos(angle) + center.y
				);
		}

		const std::string str() const { return std::string("(") + std::to_string(this->x) + "," + std::to_string(this->y) + ")"; }
		friend std::ostream& operator << (std::ostream& os, const Vec2D& v) { os << v.str(); return os; }

		inline SDL_FPoint toSDLf() const
		{
			return SDL_FPoint{ float(x), float(y)};
		}
		inline SDL_Point toSDL() const
		{
			return SDL_Point{ int(x), int(y) };
		}

#ifdef BOX2D_UTILS
		inline b2Vec2 toB2() const
		{
			return { x, y };
		}
#endif

		static inline Vec2D invalid() { return Vec2D(std::numeric_limits<T>::max(), std::numeric_limits<T>::max()); }
		inline bool valid() { return *this != invalid(); }
		
		Vec2D& operator=(const Vec2D& v) = default;
		Vec2D  operator +  (const Vec2D& v) const { return Vec2D(this->x + v.x, this->y + v.y); }
		Vec2D  operator -  (const Vec2D& v) const { return Vec2D(this->x - v.x, this->y - v.y); }
		Vec2D  operator *  (const T& v)     const { return Vec2D(this->x * v, this->y * v); }
		Vec2D  operator *  (const Vec2D& v) const { return Vec2D(this->x * v.x, this->y * v.y); }
		Vec2D  operator /  (const T& v)     const { return Vec2D(this->x / v, this->y / v); }
		Vec2D  operator /  (const Vec2D& v) const { return Vec2D(this->x / v.x, this->y / v.y); }
		Vec2D& operator += (const Vec2D& v) { this->x += v.x; this->y += v.y; return *this; }
		Vec2D& operator += (const T& v) { this->x += v; this->y += v; return *this; }
		Vec2D& operator -= (const Vec2D& v) { this->x -= v.x; this->y -= v.y; return *this; }
		Vec2D& operator -= (const T& v) { this->x -= v; this->y -= v; return *this; }
		Vec2D& operator *= (const T& v) { this->x *= v; this->y *= v; return *this; }
		Vec2D& operator /= (const T& v) { this->x /= v; this->y /= v; return *this; }
		Vec2D& operator *= (const Vec2D& v) { this->x *= v.x; this->y *= v.y; return *this; }
		Vec2D& operator /= (const Vec2D& v) { this->x /= v.x; this->y /= v.y; return *this; }
		Vec2D  operator +  () const { return { +x, +y }; }
		Vec2D  operator -  () const { return { -x, -y }; }
		bool operator == (const Vec2D& v) const { return (this->x == v.x && this->y == v.y); }
		bool operator < (const Vec2D& v) const { return sqrt(x * x + y * y) < sqrt(v.x * v.x + v.y * v.y); }
		bool operator != (const Vec2D& v) const { return (this->x != v.x || this->y != v.y); }

		operator Vec2D<int32_t>() const { return { static_cast<int32_t>(this->x), static_cast<int32_t>(this->y) }; }
		operator Vec2D<float>() const { return { static_cast<float>(this->x), static_cast<float>(this->y) }; }
		operator Vec2D<double>() const { return { static_cast<double>(this->x), static_cast<double>(this->y) }; }
	};

	template<class T> inline Vec2D<T> operator * (const float& lhs, const Vec2D<T>& v)
	{
		return Vec2D<T>((T)(lhs * (float)v.x), (T)(lhs * (float)v.y));
	}
	template<class T> inline Vec2D<T> operator * (const double& lhs, const Vec2D<T>& v)
	{
		return Vec2D<T>((T)(lhs * (double)v.x), (T)(lhs * (double)v.y));
	}
	template<class T> inline Vec2D<T> operator * (const int& lhs, const Vec2D<T>& v)
	{
		return Vec2D<T>((T)(lhs * (int)v.x), (T)(lhs * (int)v.y));
	}
	template<class T> inline Vec2D<T> operator / (const float& lhs, const Vec2D<T>& v)
	{
		return Vec2D<T>((T)(lhs / (float)v.x), (T)(lhs / (float)v.y));
	}
	template<class T> inline Vec2D<T> operator / (const double& lhs, const Vec2D<T>& v)
	{
		return Vec2D<T>((T)(lhs / (double)v.x), (T)(lhs / (double)v.y));
	}
	template<class T> inline Vec2D<T> operator / (const int& lhs, const Vec2D<T>& v)
	{
		return Vec2D<T>((T)(lhs / (int)v.x), (T)(lhs / (int)v.y));
	}
	using Vec2Df = Vec2D<float>;
	using PointF = Vec2Df;
	using Point = Vec2D<int>;

	// Distanza da un punto a un segmento.
	template <class T>
	static T pointToSegmentDistance(const Vec2D<T>& p, const Vec2D<T>& a, const Vec2D<T>& b)
	{
		Vec2D<T> ab = b - a;
		Vec2D<T> ap = p - a;

		T ab_squared = ab.dot(ab);
		T t = ab.dot(ap) / ab_squared;

		// t resta dentro il segmento.
		t = std::max(T(0), std::min(T(1), t));

		Vec2D<T> closest = a + ab * t;

		return (p - closest).mag();
	}

	// Lato del quadrilatero piu vicino al punto.
	template <class T>
	static int closestEdgeIndex(const std::array < Vec2D<T>, 4> &quad, const Vec2D<T>& point, T& minDist)
	{
		minDist = std::numeric_limits<T>::max();
		int closestEdge = -1;

		for (int i = 0; i < 4; ++i)
		{
			const Vec2D<T>& a = quad[i];
			const Vec2D<T>& b = quad[(i + 1) % 4];

			T dist = pointToSegmentDistance(point, a, b);

			if (dist < minDist)
			{
				minDist = dist;
				closestEdge = i;
			}
		}

		return closestEdge;
	}

	
	template <class T> 
	struct Rect
	{
		Vec2D<T> pos;		// upper-left (yUp = false) or bottom-left (yUp = true)
		Vec2D<T> size;
		bool yUp;			// whether y-axis is upwards or downwards

		Rect() : pos(0, 0), size(0, 0), yUp(false) {}
		Rect(T x, T y, T width, T height, bool yUpwards = false) : pos(x, y), size(width, height), yUp(yUpwards){}
		Rect(const Vec2D<T>& v1, const Vec2D<T>& v2, bool yUpwards = false) : pos(v1), size(v2-v1), yUp(yUpwards) {}
		Rect(const Rect& r) : pos(r.pos), size(r.size), yUp(r.yUp) {}

		template<typename U>
		Rect(const Rect<U>& other);

		inline T top() const { return yUp ? T(pos.y + size.y) : T(pos.y); }
		inline T right() const { return T(pos.x + size.x); }
		inline T bottom() const { return yUp ? T(pos.y) : T(pos.y + size.y); }
		inline T left() const { return T(pos.x); }
		inline T area() const { return size.x * size.y; }
		inline Vec2D<T> tl() const { return Vec2D<T>(left(), top()); }
		inline Vec2D<T> tr() const { return Vec2D<T>(right(), top()); }
		inline Vec2D<T> br() const { return Vec2D<T>(right(), bottom()); }
		inline Vec2D<T> bl() const { return Vec2D<T>(left(), bottom()); }
		inline std::array < Vec2D<T>, 4> vertices() const // counterclockwise starting from pos
		{
			if(yUp)
				return {
					Vec2D<T>(left(), bottom()),
					Vec2D<T>(left(), top()),
					Vec2D<T>(right(), top()),
					Vec2D<T>(right(), bottom()) };
			else
				return {
					Vec2D<T>(left(), top()),
					Vec2D<T>(left(), bottom()),
					Vec2D<T>(right(), bottom()),
					Vec2D<T>(right(), top()) };
		}
		inline std::vector < Vec2D<T> > verticesVec() const
		{
			std::array < Vec2D<T>, 4> vertices_arr = vertices();
			return std::vector < Vec2D<T> >(vertices_arr.begin(), vertices_arr.end());
		}

		const std::string str() const { return std::string("R[") + std::to_string(pos.x) + ", " + std::to_string(pos.y) + ", " + std::to_string(size.x) + ", " + std::to_string(size.y) + "]" + "(yUp=" + (yUp ? "true)" : "false)"); }
		friend std::ostream& operator << (std::ostream& os, const Rect& r) { os << r.str(); return os; }

		Rect& operator =  (const Rect& r) = default;
		Rect  operator +  (const T& s) const { return Rect(pos.x + s, pos.y + s, size.x, size.y, yUp); }
		Rect  operator +  (const Vec2D<T>& p) const { return Rect(pos.x + p.x, pos.y + p.y, size.x, size.y, yUp); }
		Rect  operator -  (const T& s) const { return Rect(pos.x - s, pos.y - s, size.x, size.y, yUp); }
		Rect  operator -  (const Vec2D<T>& p) const { return Rect(pos.x - p.x, pos.y - p.y, size.x, size.y, yUp); }
		Rect  operator *  (const T& s) const { return Rect(pos.x, pos.y, size.x * s, size.y * s, yUp); }
		Rect  operator *  (const Vec2D<T>& s) const { return Rect(pos.x, pos.y, size.x * s.x, size.y * s.y, yUp); }
		Rect  operator /  (const T& s) const { return Rect(pos.x, pos.y, size.x / s, size.y / s, yUp); }
		Rect  operator /  (const Vec2D<T>& s) const { return Rect(pos.x, pos.y, size.x / s.x, size.y / s.y, yUp); }
		Rect& operator += (const T& s) { pos.x += s; pos.y += s; return *this; }
		Rect& operator -= (const T& s) { pos.x -= s; pos.y -= s; return *this; }
		Rect& operator *= (const T& s) { size.x *= s; size.y *= s; return *this; }
		bool operator == (const Rect& r) const { return (this->pos == r.pos && this->size == r.size && this->yUp == r.yUp); }
		bool operator != (const Rect& r) const { return (this->pos != r.pos || this->size != r.size || this->yUp != r.yUp); }

		inline bool isValid() const { return size.x > 0 && size.y > 0; }

		inline bool intersects(const Rect& r) const 
		{ 
			if (yUp)
			{
				return
					left() < r.right() && right() > r.left() &&
					bottom() < r.top() && top() > r.bottom();
			}
			else
			{
				return
					left() < r.right() && right() > r.left() &&
					top() < r.bottom() && bottom() > r.top(); 
			}
		}

		// Intersezione linea-rettangolo, algoritmo di Liang-Barsky.
		inline bool intersectsLine(const Vec2D<T>& p0, const Vec2D<T>& p1, T& tNear, T& tFar)
		{
			T t0 = 0.0;
			T t1 = 1.0;
			T dx = p1.x - p0.x;
			T dy = p1.y - p0.y;

			auto clip = [&](T p, T q) -> bool
			{
				if (p == 0.0)
					return q >= 0.0;
				T r = q / p;
				if (p < 0.0) 
				{
					if (r > t1) return false;
					if (r > t0) t0 = r;
				}
				else 
				{
					if (r < t0) return false;
					if (r < t1) t1 = r;
				}
				return true;
			};

			T xMin = pos.x;
			T xMax = pos.x + size.x;
			T yMin = pos.y;
			T yMax = pos.y + size.y;

			if (!clip(-dx, p0.x - xMin)) return false;  // Left edge
			if (!clip(dx, xMax - p0.x)) return false;   // Right edge
			if (!clip(-dy, p0.y - yMin)) return false;  // Bottom edge
			if (!clip(dy, yMax - p0.y)) return false;   // Top edge

			if (t0 > t1) return false;

			tNear = (t0 >= 0.0) ? t0 : t1;
			tFar = (t0 >= 0.0) ? t1 : t0;
			return tNear >= 0.0 && tNear <= 1.0;
		}

		inline bool contains(const Vec2D<T> & p) const
		{
			if (yUp)
				return p.x > left() && p.x < right() && p.y > bottom() && p.y < top();
			else
				return p.x > left() && p.x < right() && p.y > top() && p.y < bottom();
		}

		inline bool contains(const Rect<T>& r) const
		{
			return 
				pos.x <= r.pos.x && (r.pos.x + r.size.x) <= (pos.x + size.x) &&
				pos.y <= r.pos.y && (r.pos.y + r.size.y) <= (pos.y + size.y);
		}

		inline Vec2D<T> center() const
		{
			return Vec2D<T>(pos.x + size.x / 2, pos.y + size.y / 2);
		}

		inline Rect united(const Rect& rect) const
		{
			if (yUp)
				return Rect(
					{ std::min(left(), rect.left()), std::min(bottom(), rect.bottom()) },
					{ std::max(right(), rect.right()), std::max(top(), rect.top()) });
			else
				return Rect(
					{ std::min(left(), rect.left()), std::min(top(), rect.top()) },
					{ std::max(right(), rect.right()), std::max(bottom(), rect.bottom()) });
		}

		inline void adjust(T dx1, T dy1, T dx2, T dy2)
		{
			pos.x += dx1;
			pos.y += dy1;
			size.x += dx2 - dx1;
			size.y += dy2 - dy1;
		}

		inline void scaleOnCenter(float s)
		{
			PointF sizeF(size);
			sizeF *= s;
			pos = center() - sizeF /2;
			size = sizeF;
		}

		Rect<T> scaleOnCenter(float s) const
		{
			PointF sizeF(size);
			sizeF *= s;
			Rect<T> res;
			res.pos = center() - sizeF / 2;
			res.size = sizeF;
			res.yUp = yUp;
			return res;
		}

		inline float aspectRatio() const
		{
			return float(size.x) / float(size.y);
		}

		inline bool isSeparatedFrom(const Rect<T>& r, T epsilon = T(1e-5))
		{
			// Separati se un rettangolo sta tutto da un lato,
			// con un margine oltre epsilon.
			if (yUp)
			{
				// Con y verso l'alto, top() sta sopra bottom().
				// Controllo sui quattro lati, con margine epsilon.
				return (right() < r.left() - epsilon) || // a is to the left of b
					(left() > r.right() + epsilon) || // a is to the right of b
					(top() < r.bottom() - epsilon) || // a is below b in yUp
					(bottom() > r.top() + epsilon);      // a is above b in yUp
			}
			else
			{
				return (right() < r.left() - epsilon) || // a is to the left of b
					(left() > r.right() + epsilon) || // a is to the right of b
					(bottom() < r.top() - epsilon) || // a is below b normally
					(top() > r.bottom() + epsilon);       // a is above b normally
			}
		}

		inline SDL_FRect toSDLf() const
		{
			return SDL_FRect{ float(pos.x), float( pos.y), float(size.x), float(size.y) };
		}
		inline SDL_Rect toSDL() const
		{
			return SDL_Rect{ int(pos.x), int(pos.y), int(size.x), int(size.y) };
		}
	};

	template <class T>
	template <class U>
	Rect<T>::Rect(const Rect<U>& other)
		: pos(other.pos), size(other.size), yUp(other.yUp) {}


	template <class T>
	struct Line
	{
		Vec2D<T> start;
		Vec2D<T> end;

		Line() : start(0, 0), end(0, 0) {}
		Line(T x1, T y1, T x2, T y2) : start(x1, y1), end(x2, y2) {}
		Line(const Vec2D<T>& p1, const Vec2D<T>& p2) : start(p1), end(p2) {}
		Line(const Line& l) : start(l.start), end(l.end) {}

		bool isValid() const { return end != start; }

		Rect<T> boundingRect(bool yUp) const
		{
			return Rect<T>(
				{ std::min(start.x, end.x),std::min(start.y, end.y) },
				{ std::max(start.x, end.x),std::max(start.y, end.y) }, yUp);
		}

		T distance(const Vec2D<T>& point) const
		{
			Vec2D<T> AP(point.x - start.x, point.y - start.y);
			Vec2D<T> AB(end.x - start.x, end.y - start.y);

			T ab2 = AB.x * AB.x + AB.y * AB.y;          // square of the length of AB
			T ap_ab = AP.x * AB.x + AP.y * AB.y;        // dot product of AP and AB

			T t = ap_ab / ab2;                          // parameter t of the projection

			// t resta dentro il segmento.
			if (t < T(0)) t = T(0);
			else if (t > T(1)) t = T(1);

			// Punto piu vicino sul segmento.
			Vec2D<T> closest;
			closest.x = start.x + AB.x * t;
			closest.y = start.y + AB.y * t;

			// Distanza dal punto piu vicino.
			T dx = point.x - closest.x;
			T dy = point.y - closest.y;

			return std::sqrt(dx * dx + dy * dy);
		}
	};
	using LineF = Line<float>;


	template <class T>
	struct RotatedRect
	{
		Vec2Df center;
		Vec2Df size;
		T angle;		// in radians w.r.t. horizontal axis, counterclockwise
		bool yUp;		// whether y-axis is upwards or downwards

		RotatedRect() : center(0, 0), size(0, 0), angle(0), yUp(false) {}
		RotatedRect(const Vec2D<T>& c, const Vec2D<T>& s, T ang = 0, bool yUpwards = false) : center(c), size(s), angle(ang), yUp(yUpwards) {}
		RotatedRect(T cx, T cy, T width, T height, T ang = 0, bool yUpwards = false) : center(cx, cy), size(width, height), angle(ang), yUp(yUpwards) {}
		RotatedRect(const Line<T>& upperEdge, T height, bool yUpwards = false)
		{
			Vec2D<T> upperEdgeVec = upperEdge.end - upperEdge.start;
			size = { upperEdgeVec.mag(), height };
			Vec2D<T> normal = upperEdgeVec.perp(yUpwards).norm();
			center = upperEdge.start + (upperEdgeVec / 2) + (height / 2) * normal;
			angle = upperEdgeVec.angle(yUpwards);
			yUp = yUpwards;
		}
		RotatedRect(const RotatedRect& r) : center(r.center), size(r.size), angle(r.angle), yUp(r.yUp) {}
		RotatedRect(const Rect<T>& rect)  : center(rect.pos + rect.size/2),	size(rect.size), angle(0), yUp(rect.yUp) {}
		
		inline std::array < Vec2D<T>, 4> vertices() const
		{
			Rect<T> rect(center - size / 2, center + size / 2);
			std::array < Vec2D<T>, 4> points = rect.vertices();
			std::array < Vec2D<T>, 4> transformed_points;
			for (int i = 0; i < 4; i++)
				transformed_points[i] = points[i].rot(angle, center, yUp);
			return transformed_points;
		}
		inline std::vector < Vec2D<T> > verticesVec() const
		{
			std::array < Vec2D<T>, 4> vertices_arr = vertices();
			return std::vector < Vec2D<T> >(vertices_arr.begin(), vertices_arr.end());
		}

#ifdef BOX2D_UTILS
		b2Capsule toCapsule()
		{
			b2Capsule capsule;
			capsule.radius = size.x / 2;
			capsule.center1 = (center - Vec2D<T>(0, size.y / 2 - capsule.radius)).toB2();
			capsule.center2 = (center + Vec2D<T>(0, size.y / 2 - capsule.radius)).toB2();
			return capsule;
		}
#endif

		const std::string str() const { return std::string("RR[") + std::to_string(center.x) + ", " + std::to_string(center.y) + ", " + std::to_string(size.x) + ", " + std::to_string(size.y) + " @" + std::to_string(angle) + " yUp=" + (yUp ? "true]" : "false]"); }
		friend std::ostream& operator << (std::ostream& os, const RotatedRect& r) { os << r.str(); return os; }

		RotatedRect& operator=(const RotatedRect& r) = default;
		RotatedRect  operator +  (const T& s) const { return RotatedRect(center.x + s, center.y + s, size.x, size.y, angle, yUp); }
		RotatedRect  operator +  (const Vec2D<T>& s) const { return RotatedRect(center.x + s.x, center.y + s.y, size.x, size.y, angle, yUp); }
		RotatedRect  operator -  (const T& s) const { return RotatedRect(center.x - s, center.y - s, size.x, size.y, angle, yUp); }
		RotatedRect  operator -  (const Vec2D<T>& s) const { return RotatedRect(center.x - s.x, center.y - s.y, size.x, size.y, angle, yUp); }
		RotatedRect  operator *  (const T& s) const { return RotatedRect(center.x, center.y, size.x * s, size.y * s, angle, yUp); }
		RotatedRect& operator += (const T& s) { center.x += s; center.y += s; return *this; }
		RotatedRect& operator -= (const T& s) { center.x -= s; center.y -= s; return *this; }
		RotatedRect& operator *= (const T& s) { size.x *= s; size.y *= s; return *this; }

		inline bool isValid() const { return size.x > 0 && size.y > 0; }

		Rect<T> toRect() const
		{
			return Rect<T>(center.x - size.x / 2, center.y - size.y / 2, size.x, size.y, yUp);
		}

		Rect<T> boundingRect() const
		{
			std::array < Vec2D<T>, 4> verts = vertices();
			T x_min = verts[0].x;
			T x_max = verts[0].x;
			T y_min = verts[0].y;
			T y_max = verts[0].y;
			for (int i = 1; i < 4; i++)
			{
				x_min = std::min(x_min, verts[i].x);
				x_max = std::max(x_max, verts[i].x);
				y_min = std::min(y_min, verts[i].y);
				y_max = std::max(y_max, verts[i].y);
			}
			return Rect<T>({ x_min, y_min }, { x_max, y_max }, yUp);
		}

		inline bool contains(const Vec2D<T>& p) const
		{
			// Vertici antiorari dall'alto a sinistra.
			auto verts = vertices();
			Vec2D<T>& a = verts[0];
			Vec2D<T>& b = verts[1];
			Vec2D<T>& c = verts[2];
			Vec2D<T>& d = verts[3];

			// Se un lato gira dal verso sbagliato, il punto e fuori.
			if ((p - a).cross(b - a) < 0.0f)
				return false;
			if ((p - b).cross(c - b) < 0.0f)
				return false;
			if ((p - c).cross(d - c) < 0.0f)
				return false;
			if ((p - d).cross(a - d) < 0.0f)
				return false;

			// Altrimenti il punto e dentro o sul bordo. 
			return true;
		}

		inline bool intersectsLine(const Vec2D<T>& p0, const Vec2D<T>& p1, T& tNear)
		{
			// Porta la linea nel sistema locale del rettangolo ruotato.
			T anglec = yUp ? -angle : angle; // Adjust for y-axis orientation
			Vec2D<T> localP0 = p0.rot(-anglec, center, yUp);
			Vec2D<T> localP1 = p1.rot(-anglec, center, yUp);

			// Li il rettangolo torna allineato agli assi.
			Rect<T> localRect;
			localRect.pos = { center.x - size.x / 2, center.y - size.y / 2 };
			localRect.size = size;
			localRect.yUp = yUp;

			// Ora basta l'intersezione normale.
			float tFar;
			return localRect.intersectsLine(localP0, localP1, tNear, tFar);
		}

		inline void extendEdgeToPoint(const Vec2D<T>& point, int edgeIndex)
		{
			// Vettore dal centro al punto.
			Vec2D<T> v = point - center;

			T s = std::sin(angle);
			T c = std::cos(angle);

			// Ruota indietro per le coordinate locali.
			T x_local, y_local;
			if (yUp)
			{
				x_local = c * v.x + s * v.y;
				y_local = -s * v.x + c * v.y;
			}
			else
			{
				x_local = c * v.x - s * v.y;
				y_local = s * v.x + c * v.y;
			}

			// Spostamento del centro in coordinate locali.
			T center_shift_local_x = 0;
			T center_shift_local_y = 0;

			// Aggiusta dimensione e centro secondo il lato colpito.
			switch (edgeIndex)
			{
				case 3: // Top edge
				{
					// Lato basso fermo.
					T y_stationary = size.y / 2;

					// Nuova dimensione.
					size.y = std::abs(y_local - y_stationary);

					// Spostamento del centro.
					center_shift_local_y = (y_local + y_stationary) / 2;

					break;
				}
				case 2: // Right edge
				{
					// Lato sinistro fermo.
					T x_stationary = -size.x / 2;

					// Nuova dimensione.
					size.x = std::abs(x_local - x_stationary);

					// Spostamento del centro.
					center_shift_local_x = (x_local + x_stationary) / 2;

					break;
				}
				case 1: // Bottom edge
				{
					// Lato alto fermo.
					T y_stationary = -size.y / 2;

					// Nuova dimensione.
					size.y = std::abs(y_local - y_stationary);

					// Spostamento del centro.
					center_shift_local_y = (y_local + y_stationary) / 2;

					break;
				}
				case 0: // Left edge
				{
					// Lato destro fermo.
					T x_stationary = size.x / 2;

					// Nuova dimensione.
					size.x = std::abs(x_local - x_stationary);

					// Spostamento del centro.
					center_shift_local_x = (x_local + x_stationary) / 2;

					break;
				}
				default:
					throw std::invalid_argument("edgeIndex must be in [0,3]");
			}

			// Riporta lo spostamento nel mondo.
			T delta_center_x, delta_center_y;

			if (yUp)
			{
				delta_center_x = c * center_shift_local_x - s * center_shift_local_y;
				delta_center_y = s * center_shift_local_x + c * center_shift_local_y;
			}
			else
			{
				delta_center_x = c * center_shift_local_x + s * center_shift_local_y;
				delta_center_y = -s * center_shift_local_x + c * center_shift_local_y;
			}

			center.x += delta_center_x;
			center.y += delta_center_y;

			// Step 5: Ensure sizes are positive and non-zero
			size.x = std::max(size.x, std::numeric_limits<T>::epsilon());
			size.y = std::max(size.y, std::numeric_limits<T>::epsilon());
		}

		// not implemented. Suggestion: apply SAT
		//inline bool intersects(const RotatedRect& r) const
		//{

		//}
	};

	using RectF = Rect<float>;
	using AABB = Rect<float>;
	using RectI = Rect<int>;
	using RotatedRectF = RotatedRect<float>;
	using OBB = RotatedRect<float>;
	using Transform = std::function<Vec2Df(const Vec2Df&)>;

	
	// Direzioni con y verso il basso.
	enum class Direction { RIGHT, LEFT, UP, DOWN, NONE };
	static Vec2Df dir2vec(Direction dir, bool yUp = false)
	{
		if (dir == Direction::RIGHT)
			return Vec2Df(1, 0);
		else if (dir == Direction::LEFT)
			return Vec2Df(-1, 0);
		else if (dir == Direction::UP)
			return Vec2Df(0, float(yUp ? 1 : -1));
		else if (dir == Direction::DOWN)
			return Vec2Df(0, float(yUp ? -1 : 1));
		else
			return Vec2Df(0, 0);
	}
	static std::string dir2str(Direction dir)
	{
		if (dir == Direction::RIGHT)
			return "RIGHT";
		else if (dir == Direction::LEFT)
			return "LEFT";
		else if (dir == Direction::UP)
			return "UP";
		else if (dir == Direction::DOWN)
			return "DOWN";
		else
			return "none";
	}
	static Direction inverse(Direction dir)
	{
		if (dir == Direction::RIGHT)
			return Direction::LEFT;
		else if (dir == Direction::LEFT)
			return Direction::RIGHT;
		else if (dir == Direction::UP)
			return Direction::DOWN;
		else if (dir == Direction::DOWN)
			return Direction::UP;
		else
			return Direction::NONE;
	}
	static Direction normal2dir(Vec2Df normal, bool yUp = false)
	{
		if (normal.x == 0 && (yUp ? normal.y == -1 : normal.y == 1))
			return Direction::DOWN;
		else if (normal.x == 0 && (yUp ? normal.y == 1 : normal.y == -1))
			return Direction::UP;
		else if (normal.x == 1 && normal.y == 0)
			return Direction::RIGHT;
		else if (normal.x == -1 && normal.y == 0)
			return Direction::LEFT;
		else
			return Direction::NONE;
	}
	static Direction vec2dir(Vec2Df vec, bool yUp = false)
	{
		if (std::abs(vec.x) > std::abs(vec.y))
			return vec.x > 0 ? Direction::RIGHT : Direction::LEFT;
		else if (std::abs(vec.x) < std::abs(vec.y))
			return vec.y > 0 ? (yUp ? Direction::UP : Direction::DOWN) : (yUp ? Direction::DOWN : Direction::UP);
		else
			return Direction::NONE;
	}
}