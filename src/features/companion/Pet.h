#pragma once
#include <stdint.h>
#include "Eyes.h"
namespace companion {
enum class Action:uint8_t { Feed, Play, Pet, Rest };
struct Pet {
 uint8_t food=85,energy=85,attention=85,happiness=85;
 uint32_t xp=0,ageMinutes=0;
 bool resting=false;
 static uint8_t add(uint8_t v,int d){int n=int(v)+d;return n<0?0:n>100?100:n;}
 uint32_t level()const{return 1+xp/100;}
 void advance(uint32_t minutes,bool night){
  // Bounded work, with fractional rates maintained by the cumulative minute counter.
  if(minutes>10080)minutes=10080;
  uint32_t old=ageMinutes;ageMinutes+=minutes;
  uint32_t a=old/15,b=ageMinutes/15;
  int steps=int(b-a);
  food=add(food,-steps);
  attention=add(attention,-steps);
  energy=add(energy,(night||resting)?steps*3:-steps);
  happiness=add(happiness,(food<30||attention<30)?-steps:0);
  if(energy>=95)resting=false;
 }
 bool act(Action a){
  switch(a){
   case Action::Feed:if(food>=95)return false;food=add(food,20);happiness=add(happiness,3);break;
   case Action::Play:if(energy<15||food<10)return false;energy=add(energy,-8);food=add(food,-4);attention=add(attention,20);happiness=add(happiness,15);break;
   case Action::Pet:if(attention>=98&&happiness>=98)return false;attention=add(attention,15);happiness=add(happiness,8);break;
   case Action::Rest:if(resting)return false;resting=true;break;
  }
  if(xp<1000000)xp+=5;
  return true;
 }
 Mood mood(bool night,uint8_t variation,uint8_t spontaneous=0)const{
  if(night||resting||energy<20)return Mood::Sleepy;
  if(food<20)return Mood::Angry;
  if(attention<25||happiness<30)return Mood::Sad;
  if(variation%5!=0){Mood m=static_cast<Mood>(spontaneous%8);if(m==Mood::Love&&level()<2)return Mood::Happy;if(m==Mood::Surprised&&level()<3)return Mood::Curious;return m;}
  if(happiness>75&&attention>65)return Mood::Happy;
  return variation%4==0?Mood::Curious:Mood::Calm;
 }
};
}
