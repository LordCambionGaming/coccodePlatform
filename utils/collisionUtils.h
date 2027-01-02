#pragma once
#include "geometryUtils.h"
#include "mathUtils.h"

namespace lordcambion
{
	static inline bool checkCollisionAABB(
		const RectF& rectA, 
		const RectF& rectB, 
		Direction& collisionAxis, 
		float& collisionDepth)
	{
		if (!rectA.intersects(rectB))
			return false;

		float dx, dy;
		if (rectA.yUp)
		{
			dx = std::min(rectA.right(), rectB.right()) - std::max(rectA.left(), rectB.left());
			dy = std::min(rectA.top(), rectB.top()) - std::max(rectA.bottom(), rectB.bottom());
		}
		else
		{
			dx = std::min(rectA.right(), rectB.right()) - std::max(rectA.left(), rectB.left());
			dy = std::min(rectA.bottom(), rectB.bottom()) - std::max(rectA.top(), rectB.top());
		}

		if (dx < dy)
		{
			collisionDepth = dx;
			if (rectA.center().x < rectB.center().x)
				collisionAxis = Direction::RIGHT;
			else 
				collisionAxis = Direction::LEFT;
		}
		else
		{
			collisionDepth = dy;
			if (rectA.center().y < rectB.center().y)
				collisionAxis = rectA.yUp ? Direction::UP : Direction::DOWN;
			else
				collisionAxis = rectA.yUp ? Direction::DOWN : Direction::UP;
		}

		return true;
	}

	// Collisione SAT tra poligoni.
	
	static inline bool checkCollisionSAT(
		const std::vector < Vec2Df >& polyA,
		const std::vector < Vec2Df >& polyB,
		Vec2Df &collisionAxis,
		float &collisionDepth)
	{
		// Partiamo dall'idea che si tocchino:
		// basta un asse separatore per dire di no.
		bool intersects = true;

		// Assi di A contro B.
		for (int i = 0; i < polyA.size() && intersects; i++)
		{
			Vec2Df normal = (polyA[(i + 1) % polyA.size()] - polyA[i]).perp(); //.norm() is neglected to save computation

			bool edgeTestPassed = true;
			for (int j = 0; j < polyB.size(); j++)
				if ((polyB[j] - polyA[i]).dot(normal) < 0)
					edgeTestPassed = false;

			if (edgeTestPassed)
				intersects = false;
		}

		// Assi di B contro A.
		for (int i = 0; i < polyB.size() && intersects; i++)
		{
			Vec2Df normal = (polyB[(i + 1) % polyB.size()] - polyB[i]).perp(); //.norm() is neglected to save computation

			bool edgeTestPassed = true;
			for (int j = 0; j < polyA.size(); j++)
				if ((polyA[j] - polyB[i]).dot(normal) < 0)
					edgeTestPassed = false;

			if (edgeTestPassed)
				intersects = false;
		}

		// Se si toccano, direzione e profondita della collisione.
		if (intersects)
		{
			std::vector<Vec2Df> normals(polyA.size() + polyB.size());
			Vec2Df centerA, centerB;
			for (int i = 0; i < polyA.size(); i++)
			{
				normals[i] = (polyA[(i + 1) % polyA.size()] - polyA[i]).perp().norm(); //.norm() is necessary since we are measuring projections
				centerA += polyA[i];
			}
			centerA /= float(polyA.size());
			for (int i = 0; i < polyB.size(); i++)
			{
				normals[i + polyA.size()] = (polyB[(i + 1) % polyB.size()] - polyB[i]).perp().norm(); //.norm() is necessary since we are measuring projections
				centerB += polyB[i];
			}
			centerB /= float(polyB.size());

			collisionDepth = inf<float>();
			for (auto& normal : normals)
			{
				float minA = inf<float>();
				float maxA = -inf<float>();
				for (auto& vertex : polyA)
				{
					float proj = vertex.dot(normal);
					minA = std::min(minA, proj);
					maxA = std::max(maxA, proj);
				}
				float minB = inf<float>();
				float maxB = -inf<float>();
				for (auto& vertex : polyB)
				{
					float proj = vertex.dot(normal);
					minB = std::min(minB, proj);
					maxB = std::max(maxB, proj);
				}

				float axisDepth = (std::min(maxB - minA, maxA - minB));
				if (axisDepth < collisionDepth)
				{
					collisionDepth = axisDepth;
					collisionAxis = normal;
				}
			}

			// L'asse deve andare da A verso B.
			if ((centerB - centerA).dot(collisionAxis) < 0)
				collisionAxis = -collisionAxis;
		}

		return intersects;
	}


	// CCD: punto in movimento contro rettangolo.
	static inline bool PointVsRect(
		const Vec2Df& p,
		const Vec2Df& vel,
		const RectF& target,
		Vec2Df& contact_point,
		Vec2Df& contact_normal,
		float& t_hit_near)
	{
		contact_normal = { 0,0 };
		contact_point = { 0,0 };

		// Divisioni riusate sotto.
		// Velocita zero da infinito: va bene,
		// vuol dire nessuna entrata su quell'asse.
		Vec2Df inv_vel = 1.0 / vel;

		// Tempi di entrata e uscita dagli assi.
		Vec2Df t_near = (target.pos - p) * inv_vel;
		Vec2Df t_far = (target.pos + target.size - p) * inv_vel;

		// 0 per infinito darebbe NaN: va evitato.
		// Succede quando il movimento sfiora un lato:
		// in quel caso non e una collisione.
		if (std::isnan(t_far.y) || std::isnan(t_far.x)) return false;
		if (std::isnan(t_near.y) || std::isnan(t_near.x)) return false;

		// Ordina entrata e uscita.
		if (t_near.x > t_far.x) std::swap(t_near.x, t_far.x);
		if (t_near.y > t_far.y) std::swap(t_near.y, t_far.y);

		// Uscita rapida se non puo colpire.		
		if (t_near.x > t_far.y || t_near.y > t_far.x) return false;

		// Contatto: l'ultimo tempo di entrata.
		t_hit_near = std::max(t_near.x, t_near.y);

		// Uscita: il primo tempo di uscita.
		float t_hit_far = std::min(t_far.x, t_far.y);

		// Se si allontana, niente collisione.
		if (t_hit_far < 0)
			return false;

		// Punto di contatto lungo la traiettoria.
		contact_point = p + t_hit_near * vel;

		// Normale del contatto.
		if (t_near.x > t_near.y)
			if (inv_vel.x < 0)
				contact_normal = { 1,  0 };
			else
				contact_normal = { -1,  0 };
		else
			if (inv_vel.y < 0)
				contact_normal = { 0,  1 };
			else
				contact_normal = { 0, -1 };

		// Entrata e uscita insieme vuol dire angolo:
		// lo risolviamo come collisione verticale,
		// scelta semplice e stabile per i platform.
		
		return true;
	}

	// CCD: rettangolo in movimento contro rettangolo fermo.
	static inline bool DynamicRectVsRect(
		const RectF& source,
		const Vec2Df& source_vel,
		const RectF& target,
		Vec2Df& contact_point,
		Vec2Df& contact_normal,
		float& contact_time)
	{
		// Allarga il bersaglio della misura di chi si muove:
		RectF expanded_target;
		expanded_target.pos = target.pos - source.size / 2;
		expanded_target.size = target.size + source.size;

		// cosi basta il test punto contro rettangolo.
		// La precisione puo dare tempi appena fuori da [0,1]:
		// il contatto vero resta dentro l'intervallo.
		float epsilon = 0.001f;
		if (PointVsRect(source.pos + source.size / 2, source_vel, expanded_target, contact_point, contact_normal, contact_time))
		{
			contact_point -= 0.5 * source.size * contact_normal;
			return (contact_time >= 0 - epsilon && contact_time <= 1.0 + epsilon);
		}
		else
			return false;
	}

	// CCD: punto in movimento contro segmento.
	static inline bool PointVsLine(
		const Vec2Df& p,
		const Vec2Df& vel,
		const LineF& target,
		Vec2Df& contact_point,
		Vec2Df& contact_normal,
		float& t_hit)
	{
		// Tempo in cui la traiettoria incrocia la linea.

		
		Vec2Df line_start = target.start;
		Vec2Df line_end = target.end;

		
		Vec2Df line_dir = (line_end - line_start).norm(); // make sure it's normalized
		Vec2Df line_normal = line_dir.perp(); // perpendicular to line direction

		
		float denom = vel.dot(line_normal);
		float epsilon = 0.000f;
		if (abs(denom) < epsilon) // no intersection or parallel movement
			return false; // no collision or line isn't moving towards the point

		float num = (line_start - p).dot(line_normal);
		t_hit = num / denom;

		if (t_hit < 0 - epsilon || t_hit > 1 + epsilon)
			return false; // intersection time must be within the sweeps duration

		// Punto di incrocio.
		contact_point = p + vel * t_hit;

		// Deve stare dentro il segmento, non solo sulla linea.
		float dotStart = (contact_point - line_start).dot(line_dir);
		float dotEnd = (contact_point - line_end).dot(line_dir);
		if (dotStart < 0 || dotEnd > 0)
			return false; // intersection point is not between start and end of the line segment

		// Normale del contatto.
		contact_normal = denom < 0 ? line_normal : -line_normal; // ensure normal points away from source

		// Arrivati qui, il colpo e valido.
		return true;
	}

	static inline bool DynamicLineVsLine(
		LineF lineA,
		Vec2Df velA,
		LineF lineB,
		Vec2Df& contact_point,
		Vec2Df& contact_normal,
		float& t_hit)
	{
		Vec2Df cps[4];
		Vec2Df cns[4];
		float ts[4];
		bool insersections[4];
		insersections[0] = PointVsLine(lineA.start,  velA, lineB, cps[0], cns[0], ts[0]);
		insersections[1] = PointVsLine(lineA.end,    velA, lineB, cps[1], cns[1], ts[1]);
		insersections[2] = PointVsLine(lineB.start, -velA, lineA, cps[2], cns[2], ts[2]);
		insersections[3] = PointVsLine(lineB.end,   -velA, lineA, cps[3], cns[3], ts[3]);
		t_hit = std::numeric_limits<float>::infinity();
		for(int i=0; i<4; i++)
			if (insersections[i] && ts[i] < t_hit)
			{
				t_hit = ts[i];
				contact_point = cps[i];
				contact_normal = cns[i];
			}
		return t_hit != std::numeric_limits<float>::infinity();
	}
}