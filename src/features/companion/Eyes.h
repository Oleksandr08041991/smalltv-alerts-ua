#pragma once
#include <stdint.h>
// Independent procedural eye model; no heap allocations or image assets.
namespace companion {
enum class Mood : uint8_t { Calm, Happy, Sad, Angry, Sleepy, Curious, Surprised, Love };
struct Pose { int16_t x=0,y=0,w=68,h=100,tilt=0; };
class Eyes {
 public:
  void setMood(Mood m){ mood_=m; }
  void look(int16_t x,int16_t y){ tx_=clamp(x,-20,20); ty_=clamp(y,-25,25); }
  void blink(uint32_t now){ blinkAt_=now; blinking_=true; }
  void update(uint32_t now){
    if(initialized_ && uint32_t(now-last_)<33) return;
    initialized_=true; last_=now;
    int h=100,w=68,t=0;
    switch(mood_){
      case Mood::Happy:h=42;t=-12;break;
      case Mood::Sad:h=72;t=-16;break;
      case Mood::Angry:h=70;t=18;break;
      case Mood::Sleepy:h=20;break;
      case Mood::Curious:h=90;break;
      case Mood::Surprised:h=116;w=76;break;
      case Mood::Love:h=82;w=76;break;
      default:break;
    }
    left_.x=approach(left_.x,tx_); left_.y=approach(left_.y,ty_);
    left_.w=approach(left_.w,w); left_.h=approach(left_.h,h); left_.tilt=approach(left_.tilt,t);
    right_=left_; right_.tilt=-left_.tilt;
    if(mood_==Mood::Curious) right_.h=left_.h*2/3;
    visibleLeft_=left_; visibleRight_=right_;
    if(blinking_){
      uint32_t age=now-blinkAt_;
      if(age>=220) blinking_=false;
      else { int scale=age<110?110-age:age-110;
        visibleLeft_.h=4+(left_.h-4)*scale/110;
        visibleRight_.h=4+(right_.h-4)*scale/110;
      }
    }
  }
  const Pose& left()const{return visibleLeft_;}
  const Pose& right()const{return visibleRight_;}
 private:
  static int clamp(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
  static int approach(int a,int b){int d=b-a;return a+(d>0?(d+3)/4:(d-3)/4);}
  Mood mood_=Mood::Calm;
  Pose left_,right_,visibleLeft_,visibleRight_;
  int16_t tx_=0,ty_=0;
  uint32_t last_=0,blinkAt_=0;
  bool initialized_=false,blinking_=false;
};
}
