#include <cassert>
#include "../CreatureLab/control_center.h"

int main(){
  lab::Creature c;
  c.reset();
  c.forceState(creature_lab::State::Sveglio);
  c.update(100);
  c.restoreWins(4);
  c.food=65;

  lab::ControlCenter panel;
  panel.open=true;
  panel.shown=1;
  panel.page=2;
  panel.demo=false;
  auto gesture=[&](int x,int y,int endX,bool cancel=false){
    panel.down(x,y,c.now);
    panel.up(endX,y,c.now+100,cancel);
    panel.apply(c);
    c.update(c.now+110);
  };
  auto unchanged=[&](){
    assert(panel.open&&!panel.resetStorage&&!panel.resetRequested);
    assert(c.core.state()==creature_lab::State::Sveglio);
    assert(c.rewardDots==20&&c.food==65);
  };
  gesture(72,42,72);
  assert(panel.page==3);
  unchanged();
  gesture(160,105,160,true);
  unchanged();
  gesture(160,105,270);
  assert(panel.page==2);
  unchanged();
  gesture(72,42,72);
  gesture(160,105,160);
  assert(!panel.open&&panel.resetStorage);
  assert(!c.hasHatched()&&c.rewardDots==0&&c.food==creature_lab::birthFood);
}
