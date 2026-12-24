#include <cassert>
#include <cstdio>
#include <initializer_list>
#include "../CreatureLab/control_center.h"
using creature_lab::State;
static void run(lab::Creature& c,int ms){for(int i=0;i<ms;i+=30)c.update(c.now+30);}
static lab::Creature asleep(float x=0,float y=0){
  lab::Creature c;c.reset();c.update(100);c.forceState(State::Sveglio);
  c.tilt=x;c.tiltY=y;c.energy=50;run(c,1800);
  c.forceState(State::Dorme);run(c,4000);
  assert(c.core.state()==State::Dorme);
  return c;
}
int main(){
  // Passarla di mano, rovesciarla o appoggiarla non la spaventa, qualunque sia la velocità.
  for(float to:{-1.f,0.f,1.f})for(int ms:{30,210,1000}){
    auto c=asleep(-to,to);
    for(int t=30;t<=ms;t+=30){c.tilt=-to+2*to*t/ms;c.tiltY=to-2*to*t/ms;c.update(c.now+30);}
    run(c,3000);assert(c.core.state()==State::Dorme);
  }
  // Una scossa davvero forte sì.
  {auto c=asleep();c.gesture(lab::shake);run(c,60);assert(c.core.state()==State::Spaventato);}
  // Un tocco la sveglia, al rilascio. Una carezza no.
  {auto c=asleep();c.input.premuto=true;c.beginTouch(160,120);run(c,120);assert(c.core.state()==State::Dorme);
   c.input.premuto=false;c.endTouch(120);run(c,30);assert(c.core.state()==State::Sveglio);}
  // La stessa carezza, da ferma e in movimento: la ricarica è quattro volte più veloce.
  {
    auto still=asleep(),stroked=asleep();
    still.energyClock=stroked.energyClock=0;
    const float from=stroked.energy,mood=stroked.mood;
    stroked.input.premuto=true;stroked.beginTouch(120,120);
    for(int t=0;t<20000;t+=30){
      const int step=t/30%40;stroked.moveTouch(120+4*(step<20?step:40-step),120);
      stroked.update(stroked.now+30);assert(stroked.core.state()==State::Dorme);
    }
    stroked.input.premuto=false;stroked.endTouch(20000);run(stroked,60);run(still,20000);
    assert(stroked.core.state()==State::Dorme&&stroked.mood==mood);
    assert(still.energy-from<=2&&stroked.energy-from>=7&&stroked.energy-from<=9);
  }
  puts("Sonno: posa, tocco e carezze OK");
}
