#include "MascotMode.h"
#include "Gfx.h"
#include <Arduino_GFX_Library.h>
MascotMode g_mascotMode;
namespace {
using companion::Pose;
using companion::Mood;
struct Gesture { Mood mood; int8_t x,y; };
constexpr Gesture gestures[]={
{Mood::Calm,0,0},{Mood::Happy,0,-8},{Mood::Curious,-18,0},{Mood::Curious,18,0},
{Mood::Surprised,0,-15},{Mood::Sleepy,0,12},{Mood::Sad,-8,15},{Mood::Angry,0,0},
{Mood::Love,0,0},{Mood::Calm,-20,-15},{Mood::Calm,20,-15},{Mood::Calm,-20,15},
{Mood::Calm,20,15},{Mood::Happy,-15,0},{Mood::Happy,15,0},{Mood::Curious,0,-20},
{Mood::Curious,0,20},{Mood::Surprised,-15,0},{Mood::Surprised,15,0},{Mood::Sleepy,-10,0},
{Mood::Sleepy,10,0},{Mood::Sad,12,10},{Mood::Angry,-12,0},{Mood::Angry,12,0},
{Mood::Love,-12,-8},{Mood::Love,12,-8},{Mood::Calm,0,-25},{Mood::Calm,0,25}
};
bool due(uint32_t now,uint32_t at){return int32_t(now-at)>=0;}
bool inside(const Pose& p,int cx,int x,int y){
 int dx=x-cx-p.x,dy=y-120-p.y;
 dy-=dx*p.tilt/64;
 int ax=abs(dx),ay=abs(dy),hw=p.w/2,hh=p.h/2;
 if(ax>=hw||ay>=hh)return false;
 int r=min(20,min(hw,hh));
 int qx=max(0,ax-hw+r),qy=max(0,ay-hh+r);
 return qx*qx+qy*qy<=r*r;
}
void render(Arduino_GFX* gfx,const Pose* fresh,const Pose* old,bool valid){
 static uint16_t tile[16*16];
 const uint16_t color=gfxTint(0x667F);
 for(int y=16;y<224;y+=16){
  for(int x=0;x<240;x+=16){
   bool changed=false;
   for(int j=0;j<16;j++)for(int i=0;i<16;i++){
    bool a=inside(fresh[0],68,x+i,y+j)||inside(fresh[1],172,x+i,y+j);
    bool b=valid&&(inside(old[0],68,x+i,y+j)||inside(old[1],172,x+i,y+j));
    changed|=a!=b;tile[j*16+i]=a?color:C_BLACK;
   }
   if(changed)gfx->draw16bitRGBBitmap(x,y,tile,16,16);
  }
  yield();
 }
}
}
void MascotMode::begin(const Settings&){
 painted_=false;active_=false;eyes_=companion::Eyes();
 uint32_t now=millis();nextFrame_=nextGesture_=now;nextBlink_=now+2000;nextPopup_=now+120000;
}
bool MascotMode::overlayActive() const{return active_&&!due(millis(),until_);}
void MascotMode::tick(const Settings& s,bool dedicated){
 uint32_t now=millis();
 if(!s.mascot.enabled||dedicated||s.mode==MODE_CAROUSEL){active_=false;return;}
 if(active_&&due(now,until_)){active_=false;painted_=false;}
 if(!active_&&due(now,nextPopup_)){active_=true;painted_=false;until_=now+15000;nextPopup_=now+max(1UL,(unsigned long)s.mascot.intervalMin)*60000UL;}
}
void MascotMode::renderOverlay(const Settings& s){service(s);}
void MascotMode::service(const Settings& s){
 Arduino_GFX* gfx=gfxDev();if(!gfx)return;
 uint32_t now=millis();
 if(!s.mascot.enabled){if(!painted_){gfx->fillScreen(C_BLACK);painted_=true;}return;}
 if(!due(now,nextFrame_)&&painted_)return;
 nextFrame_=now+33;
 if(due(now,nextGesture_)){
  gesture_=random(sizeof(gestures)/sizeof(gestures[0]));
  eyes_.setMood(gestures[gesture_].mood);eyes_.look(gestures[gesture_].x,gestures[gesture_].y);
  nextGesture_=now+random(1800,6500);
 }
 if(due(now,nextBlink_)){eyes_.blink(now);nextBlink_=now+random(1800,5200);}
 eyes_.update(now);
 if(!painted_)gfx->fillScreen(C_BLACK);
 Pose fresh[]={eyes_.left(),eyes_.right()};
 render(gfx,fresh,previous_,painted_);
 previous_[0]=fresh[0];previous_[1]=fresh[1];painted_=true;
}
