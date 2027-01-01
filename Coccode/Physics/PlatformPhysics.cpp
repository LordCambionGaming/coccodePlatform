#include "PlatformPhysics.h"
#include <box2d/box2d.h>
#include <algorithm>
#include <utility>
namespace lordcambion {
namespace { constexpr float FIXED_STEP=1.0f/240.0f; constexpr int SUB_STEPS=4; }
struct PlatformPhysics::Impl {
 b2WorldId world{}; b2BodyId player{};
 std::vector<std::pair<ColliderId,b2BodyId>> colliders;
 ColliderId nextColliderId=1; float accumulator=0.0f;
};
PlatformPhysics::PlatformPhysics(float gravity):_impl(new Impl()) {
 b2WorldDef d=b2DefaultWorldDef(); d.gravity={0.0f,-gravity}; _impl->world=b2CreateWorld(&d);
}
PlatformPhysics::~PlatformPhysics() {
 if(!_impl)return; if(B2_IS_NON_NULL(_impl->world))b2DestroyWorld(_impl->world);
 delete _impl; _impl=nullptr;
}
PlatformPhysics::ColliderId PlatformPhysics::addStaticPolygon(const std::vector<Vec2>& v,float friction) {
 if(v.size()<3)return 0; std::vector<b2Vec2> points; points.reserve(v.size());
 for(const Vec2& p:v)points.push_back({p.x,p.y});
 b2BodyDef bd=b2DefaultBodyDef(); const b2BodyId body=b2CreateBody(_impl->world,&bd);
 const b2Hull hull=b2ComputeHull(points.data(),static_cast<int>(points.size()));
 const b2Polygon polygon=b2MakePolygon(&hull,0.0f); b2ShapeDef sd=b2DefaultShapeDef();
 sd.material.friction=friction; sd.material.restitution=0.0f; b2CreatePolygonShape(body,&sd,&polygon);
 const ColliderId id=_impl->nextColliderId++; _impl->colliders.emplace_back(id,body); return id;
}
void PlatformPhysics::removeCollider(ColliderId id) {
 if(!id)return; for(auto it=_impl->colliders.begin();it!=_impl->colliders.end();++it)
 if(it->first==id){b2DestroyBody(it->second);_impl->colliders.erase(it);return;}
}
void PlatformPhysics::createPlayer(Vec2 feet,Capsule c,Vec2 velocity) {
 destroyPlayer(); b2BodyDef bd=b2DefaultBodyDef(); bd.type=b2_dynamicBody;
 bd.position={feet.x,feet.y+c.halfHeight}; _impl->player=b2CreateBody(_impl->world,&bd);
 b2Capsule cap; cap.center1={0.0f,c.centerOffset}; cap.center2={0.0f,-c.centerOffset}; cap.radius=c.radius;
 b2ShapeDef sd=b2DefaultShapeDef(); sd.density=1.0f; sd.material.friction=0.0f; sd.material.restitution=0.0f;
 b2CreateCapsuleShape(_impl->player,&sd,&cap); setPlayerVelocity(velocity); _impl->accumulator=0.0f;
}
void PlatformPhysics::destroyPlayer(){if(hasPlayer()){b2DestroyBody(_impl->player);_impl->player={};}}
bool PlatformPhysics::hasPlayer()const{return _impl&&B2_IS_NON_NULL(_impl->player);}
PlatformPhysics::Vec2 PlatformPhysics::playerPosition()const {
 if(!hasPlayer())return {}; const b2Vec2 p=b2Body_GetPosition(_impl->player); return {p.x,p.y};
}
PlatformPhysics::Vec2 PlatformPhysics::playerVelocity()const {
 if(!hasPlayer())return {}; const b2Vec2 v=b2Body_GetLinearVelocity(_impl->player); return {v.x,v.y};
}
void PlatformPhysics::setPlayerVelocity(Vec2 v) {
 if(!hasPlayer())return; b2Body_SetLinearVelocity(_impl->player,{v.x,v.y}); b2Body_SetAngularVelocity(_impl->player,0.0f);
}
void PlatformPhysics::setPlayerPosition(Vec2 p) {
 if(!hasPlayer())return; b2Body_SetTransform(_impl->player,{p.x,p.y},b2Body_GetRotation(_impl->player)); b2Body_SetAngularVelocity(_impl->player,0.0f);
}
float PlatformPhysics::advance(float dt,float maxFallSpeed,const AfterStep& callback) {
 if(!hasPlayer())return 0.0f; _impl->accumulator+=std::min(dt,0.05f);
 float fastest=playerVelocity().y;
 while(_impl->accumulator>=FIXED_STEP) {
  const Vec2 beforePos=playerPosition(); Vec2 v=playerVelocity(); v.y=std::max(v.y,-maxFallSpeed); setPlayerVelocity(v);
  b2World_Step(_impl->world,FIXED_STEP,SUB_STEPS); fastest=std::min(fastest,playerVelocity().y);
  if(callback)callback(beforePos,v); _impl->accumulator-=FIXED_STEP;
 }
 return fastest;
}
}
