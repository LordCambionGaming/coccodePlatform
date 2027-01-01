#pragma once
#include <cstdint>
#include <functional>
#include <vector>
namespace lordcambion {
class PlatformPhysics {
public:
 struct Vec2 { float x=0.0f; float y=0.0f; };
 struct Capsule { float halfHeight=0.36f; float radius=0.17f; float centerOffset=0.19f; };
 using ColliderId=std::uint32_t;
 using AfterStep=std::function<void(Vec2,Vec2)>;
 explicit PlatformPhysics(float gravity=28.0f);
 ~PlatformPhysics();
 PlatformPhysics(const PlatformPhysics&)=delete;
 PlatformPhysics& operator=(const PlatformPhysics&)=delete;
 ColliderId addStaticPolygon(const std::vector<Vec2>& vertices,float friction=0.6f);
 void removeCollider(ColliderId id);
 void createPlayer(Vec2 feetPosition,Capsule capsule,Vec2 velocity={});
 void destroyPlayer();
 bool hasPlayer() const;
 Vec2 playerPosition() const;
 Vec2 playerVelocity() const;
 void setPlayerVelocity(Vec2 velocity);
 void setPlayerPosition(Vec2 centerPosition);
 float advance(float dt,float maxFallSpeed,const AfterStep& afterStep=AfterStep{});
private:
 struct Impl;
 Impl* _impl=nullptr;
};
}
