#include "MenuScene.h"
#include "CoccodeActor.h"
#include "CoccodeGame.h"
#include "HubScene.h"
#include "Window.h"
#include <algorithm>
using namespace lordcambion;
using namespace draw;
namespace {
void spr(SDL_Renderer* r,const std::string& id,float x,float y,float w,float h){
 Sprite* s=coccode_actor::sprite(id); if(s)s->render(r,RectF(x,y,w,h),[](const Vec2Df&p){return p;},Point(1,1),0,SDL_FLIP_NONE);}
bool in(float x,float y,float a,float b,float w,float h){return x>=a&&x<=a+w&&y>=b&&y<=b+h;}
void button(SDL_Renderer*r,float x,float y,const std::string&s,bool hover){
 roundedRect(r,x,y,340,64,14,hover?PETROL:Col{248,232,196,255});
 rectOutline(r,x,y,340,64,DBROWN,4);
 textCenter(r,x+170,y+20,s,hover?WHITE:DBROWN,3);}
}
MenuScene::MenuScene():Scene(RectF(0,0,1280,720),Point(1,1)){setBlocking(true);}
void MenuScene::update(float dt){_time+=dt;}
void MenuScene::event(SDL_Event& evt){
 Scene::event(evt);
 auto* game=CoccodeGame::game();
 if(evt.type==SDL_MOUSEMOTION) draw::mouseLogical(Game::instance()->window()->renderer(),evt.motion.x,evt.motion.y,&_mx,&_my);
 if(evt.type==SDL_MOUSEBUTTONDOWN&&evt.button.button==SDL_BUTTON_LEFT){
  float x,y;draw::mouseLogical(Game::instance()->window()->renderer(),evt.button.x,evt.button.y,&x,&y);_mx=x;_my=y;
  if(_page==0){
   if(in(x,y,470,390,340,64)) Game::instance()->pushScene(new HubScene());
   else if(in(x,y,470,474,340,64)) _page=1;
   else if(in(x,y,470,558,340,64)) _page=2;
  }else if(_page==1){
   if(in(x,y,470,300,340,22)) game->sfxVolume=int(std::clamp((x-470)/340.0f,0.0f,1.0f)*100);
   else if(in(x,y,470,380,340,64)) game->muted=!game->muted;
   else if(in(x,y,470,474,340,64)) _page=0;
  }else if(in(x,y,470,558,340,64)) _page=0;
 }
 if(evt.type==SDL_KEYDOWN&&!evt.key.repeat){
  if(evt.key.keysym.sym==SDLK_ESCAPE&&_page) _page=0;
  else if(_page==0&&(evt.key.keysym.sym==SDLK_RETURN||evt.key.keysym.sym==SDLK_e)) Game::instance()->pushScene(new HubScene());
  else if(_page==1&&evt.key.keysym.sym==SDLK_LEFT) game->sfxVolume=std::max(0,game->sfxVolume-5);
  else if(_page==1&&evt.key.keysym.sym==SDLK_RIGHT) game->sfxVolume=std::min(100,game->sfxVolume+5);
  else if(_page==1&&evt.key.keysym.sym==SDLK_m) game->muted=!game->muted;
 }
}
void MenuScene::render(){
 SDL_Renderer*r=Game::instance()->window()->renderer();
 vGradient(r,0,0,1280,720,SKY,{255,224,178,255});
 spr(r,"prop_0",1080,36,120,120);
 for(int i=0;i<5;i++) spr(r,"bg_0",i*300-60,150,340,340);
 for(int i=0;i<5;i++) spr(r,"bg_1",i*300-120,300,340,340);
 for(int i=0;i<6;i++) spr(r,"bg_2",i*240-40,430,260,260);
 for(float y=560;y<720;y+=80)for(float x=0;x<1280;x+=80)spr(r,"bg_4",x,y,80,80);
 spr(r,"bg_5",70,330,260,260);spr(r,"bg_5",950,330,260,260);
 coccode_actor::State a;a.time=_time;a.dir=1;
 coccode_actor::drawCoccode(r,640,390,128,a);
 textCenter(r,640,92,"COCCODE",DBROWN,7);
 textCenter(r,640,164,"LE UOVA RUBATE",PETROL,3);
 if(_page==0){
  button(r,470,390,"GIOCA",in(_mx,_my,470,390,340,64));
  button(r,470,474,"OPZIONI",in(_mx,_my,470,474,340,64));
  button(r,470,558,"CREDITI",in(_mx,_my,470,558,340,64));
 }else if(_page==1){
  auto*game=CoccodeGame::game();
  roundedRect(r,390,240,500,330,18,Col{248,232,196,245});rectOutline(r,390,240,500,330,DBROWN,4);
  textCenter(r,640,262,"OPZIONI AUDIO",DBROWN,3);
  text(r,470,300-34,"EFFETTI",DBROWN,2);
  roundedRect(r,470,300,340,22,10,Col{210,190,160,255});
  roundedRect(r,470,300,340*game->sfxVolume/100.0f,22,10,PETROL);
  textCenter(r,640,330,std::to_string(game->sfxVolume)+"%",DBROWN,2);
  button(r,470,380,game->muted?"AUDIO: MUTO":"AUDIO: ON",in(_mx,_my,470,380,340,64));
  button(r,470,474,"INDIETRO",in(_mx,_my,470,474,340,64));
 }else{
  roundedRect(r,390,390,500,150,18,Col{248,232,196,245});rectOutline(r,390,390,500,150,DBROWN,4);
  textCenter(r,640,420,"UN GIOCO DI LORDCAMBION",DBROWN,2);
  textCenter(r,640,462,"ANIMALI: VOXMILL COZY CRITTERS",DBROWN,2);
  button(r,470,558,"INDIETRO",in(_mx,_my,470,558,340,64));
 }
}
