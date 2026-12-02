#include "MascotMode.h"
#include "Gfx.h"
#include "Clock.h"
#include "AtomicJson.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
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
bool same(const Pose& a,const Pose& b){return a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h&&a.tilt==b.tilt;}
void render(Arduino_GFX* gfx,const Pose* fresh,const Pose* old,bool valid){
 if(valid&&same(fresh[0],old[0])&&same(fresh[1],old[1]))return;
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
void MascotMode::begin(const Settings& s){
 if(!petLoaded_){loadPet();petLoaded_=true;lastMinute_=millis();lastSave_=lastMinute_;}
 painted_=false;active_=false;eyes_=companion::Eyes();
 uint32_t now=millis();nextFrame_=nextGesture_=now;nextBlink_=now+2000;nextPopup_=now+uint32_t(s.mascot.intervalMin)*60000UL;nextMood_=now;
}
bool MascotMode::overlayActive() const{return active_&&!due(millis(),until_);}
void MascotMode::tick(const Settings& s,bool dedicated){
 uint32_t now=millis();
 if(petLoaded_){uint32_t elapsed=(now-lastMinute_)/60000UL;if(elapsed){lastMinute_+=elapsed*60000UL;pet_.advance(elapsed,isNight());dirty_=true;}if(dirty_&&uint32_t(now-lastSave_)>=900000UL)savePet();}
 if(due(now,nextMood_)){spontaneous_=uint8_t(random(8));nextMood_=now+uint32_t(random(120000,600001));nextGesture_=now;}
 if(!s.mascot.enabled||dedicated||s.mode!=MODE_COMPANION_AUTO){active_=false;return;}
 if(active_&&due(now,until_)){active_=false;painted_=false;}
 if(!active_&&due(now,nextPopup_)){active_=true;painted_=false;until_=now+uint32_t(s.mascot.eyesSec)*1000UL;nextPopup_=until_+uint32_t(s.mascot.intervalMin)*60000UL;}
}
void MascotMode::renderOverlay(const Settings& s){service(s);}
void MascotMode::service(const Settings& s){
 Arduino_GFX* gfx=gfxDev();if(!gfx)return;
 uint32_t now=millis();
 if(!s.mascot.enabled&&s.mode!=MODE_MASCOT){if(!painted_){gfx->fillScreen(C_BLACK);painted_=true;}return;}
 if(!due(now,nextFrame_)&&painted_)return;
 nextFrame_=now+33;
 if(due(now,nextGesture_)){
  gesture_=random(sizeof(gestures)/sizeof(gestures[0]));
  eyes_.setMood(pet_.mood(isNight(),gesture_,spontaneous_));eyes_.look(gestures[gesture_].x,gestures[gesture_].y);
  nextGesture_=now+random(1800,6500);
 }
 if(due(now,nextBlink_)){eyes_.blink(now);nextBlink_=now+random(1800,5200);}
 eyes_.update(now);
 if(!painted_)gfx->fillScreen(C_BLACK);
 Pose fresh[]={eyes_.left(),eyes_.right()};
 render(gfx,fresh,previous_,painted_);
 previous_[0]=fresh[0];previous_[1]=fresh[1];painted_=true;
}

bool MascotMode::isNight()const{tm t{};return clockNow(t)&&(t.tm_hour>=23||t.tm_hour<7);}
void MascotMode::loadPet(){
 File f=LittleFS.open("/companion.json","r");if(!f)return;
 JsonDocument d;if(deserializeJson(d,f))return;
 pet_.food=constrain(d["food"]|85,0,100);pet_.energy=constrain(d["energy"]|85,0,100);
 pet_.attention=constrain(d["attention"]|85,0,100);pet_.happiness=constrain(d["happiness"]|85,0,100);
 pet_.xp=d["xp"]|0UL;pet_.ageMinutes=d["ageMinutes"]|0UL;pet_.resting=d["resting"]|false;
}
void MascotMode::savePet(){
 lastSave_=millis();JsonDocument d;
 d["food"]=pet_.food;d["energy"]=pet_.energy;d["attention"]=pet_.attention;d["happiness"]=pet_.happiness;
 d["xp"]=pet_.xp;d["ageMinutes"]=pet_.ageMinutes;d["resting"]=pet_.resting;
 if(saveJsonAtomically(LittleFS,d,"/companion.json","/companion.tmp"))dirty_=false;
}
bool MascotMode::interact(companion::Action a){
 if(!petLoaded_||(lastAction_&&uint32_t(millis()-lastAction_)<2000))return false;
 if(!pet_.act(a))return false;
 lastAction_=millis();dirty_=true;spontaneous_=uint8_t(companion::Mood::Happy);nextGesture_=millis();return true;
}
