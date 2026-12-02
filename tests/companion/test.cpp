#include <cassert>
#include "../../src/features/companion/Pet.h"
using namespace companion;
int main(){
 Pet p; assert(p.food==85&&p.level()==1);
 p.advance(60,false);assert(p.food==81&&p.energy==81);
 assert(p.act(Action::Feed));assert(p.food==100);
 assert(!p.act(Action::Feed));
 p.advance(10080,false);assert(p.food==0&&p.energy==0);
 assert(p.mood(false,0)==Mood::Sleepy);
 assert(p.act(Action::Rest));p.advance(600,true);assert(p.energy==100);
 Eyes e;e.look(100,-100);e.setMood(Mood::Surprised);
 for(uint32_t t=0;t<2000;t+=33)e.update(t);
 assert(e.left().x==20&&e.left().y==-25&&e.left().h==116);
 e.blink(2000);e.update(2110);assert(e.left().h==4);
 e.update(2300);assert(e.left().h==116);
}
