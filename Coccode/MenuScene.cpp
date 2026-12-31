#include "MenuScene.h"
#include "CoccodeActor.h"
#include "CoccodeGame.h"
#include "HubScene.h"
#include "PauseMenu.h"
#include "SaveGame.h"
#include <SDL_image.h>
#include "Window.h"
#include <algorithm>
using namespace lordcambion;
using namespace draw;
namespace {
void spr(SDL_Renderer* r,const std::string& id,float x,float y,float w,float h){
 Sprite* s=coccode_actor::sprite(id); if(s)s->render(r,RectF(x,y,w,h),[](const Vec2Df&p){return p;},Point(1,1),0,SDL_FLIP_NONE);}
bool in(float x,float y,float a,float b,float w,float h){return x>=a&&x<=a+w&&y>=b&&y<=b+h;}
void button(SDL_Renderer*r,float x,float y,const std::string&s,bool hover,bool enabled=true){
 const Col fill = !enabled ? Col{190,184,169,255}
                  : hover ? PETROL : Col{248,232,196,255};
 roundedRect(r,x,y,340,64,14,fill);
 rectOutline(r,x,y,340,64,enabled?DBROWN:Col{125,119,108,255},4);
 textCenter(r,x+170,y+20,s,enabled?(hover?WHITE:DBROWN):Col{112,106,96,255},3);}
void startNewGame(){
 auto* game=CoccodeGame::game();
 game->progress=Progress{};
 save_game::write(game->progress);
 Game::instance()->pushScene(new HubScene());
}
}
MenuScene::MenuScene():Scene(RectF(0,0,1280,720),Point(1,1)){setBlocking(true);}
void MenuScene::update(float dt){_time+=dt;}
void MenuScene::event(SDL_Event& evt){
 Scene::event(evt);
 if(evt.type==SDL_KEYDOWN&&evt.key.keysym.sym==SDLK_ESCAPE&&!_page){PauseMenu::quit();return;}
 auto* game=CoccodeGame::game();
 if(evt.type==SDL_MOUSEMOTION) draw::mouseLogical(Game::instance()->window()->renderer(),evt.motion.x,evt.motion.y,&_mx,&_my);
 if(evt.type==SDL_MOUSEBUTTONDOWN&&evt.button.button==SDL_BUTTON_LEFT){
  float x,y;draw::mouseLogical(Game::instance()->window()->renderer(),evt.button.x,evt.button.y,&x,&y);_mx=x;_my=y;
  if(_page==0){
   if(in(x,y,470,330,340,64)) startNewGame();
   else if(in(x,y,470,400,340,64) && save_game::exists())
    Game::instance()->pushScene(new HubScene());
   else if(in(x,y,470,470,340,64)) _page=1;
   else if(in(x,y,470,540,340,64)) _page=2;
   else if(in(x,y,470,610,340,64)) PauseMenu::quit();
  }else if(_page==1){
   if(in(x,y,470,300,340,22)) game->sfxVolume=int(std::clamp((x-470)/340.0f,0.0f,1.0f)*100);
   else if(in(x,y,470,380,340,64)) game->muted=!game->muted;
   else if(in(x,y,470,474,340,64)) _page=0;
  }else if(in(x,y,470,558,340,64)) _page=0;
 }
 if(evt.type==SDL_KEYDOWN&&!evt.key.repeat){
  if(evt.key.keysym.sym==SDLK_ESCAPE&&_page) _page=0;
  else if(_page==0&&(evt.key.keysym.sym==SDLK_RETURN||evt.key.keysym.sym==SDLK_e) && save_game::exists())
   Game::instance()->pushScene(new HubScene());
  else if(_page==0&&evt.key.keysym.sym==SDLK_n) startNewGame();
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
 draw::rect(r,0,556,1280,164,Col{24,18,14,255});draw::rect(r,0,560,1280,160,Col{126,211,33,255});
 if(SDL_Texture*t=IMG_LoadTexture(r,"assets/art/hub_albero.png")){for(int x:{100,988}){SDL_Rect d{x,352,192,224};SDL_RenderCopy(r,t,nullptr,&d);}SDL_DestroyTexture(t);}
 coccode_actor::State a;a.time=_time;a.dir=1;
 coccode_actor::drawCoccode(r,640,390,128,a);
 textCenter(r,640,92,"COCCODE",DBROWN,7);
 textCenter(r,640,164,"LE UOVA RUBATE",PETROL,3);
 if(_page==0){
  const bool hasSave = save_game::exists();
  button(r,470,330,"NUOVA PARTITA",in(_mx,_my,470,330,340,64));
  button(r,470,400,"CONTINUA",hasSave&&in(_mx,_my,470,400,340,64),hasSave);
  button(r,470,470,"OPZIONI",in(_mx,_my,470,470,340,64));
  button(r,470,540,"CREDITI",in(_mx,_my,470,540,340,64));
  button(r,470,610,"ESCI",in(_mx,_my,470,610,340,64));
 }else if(_page==1){
  auto*game=CoccodeGame::game();
  roundedRect(r,390,240,500,400,18,Col{248,232,196,245});rectOutline(r,390,240,500,400,DBROWN,4);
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
