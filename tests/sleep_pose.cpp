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
  // Nel sonno il dito non attira e non nutre, fermo o in movimento.
  {
    static uint16_t screen[320*240];
    const auto draw=[&](lab::Creature& c,int ms){for(int i=0;i<ms;i+=30){c.update(c.now+30);c.render(screen);}};
    for(bool moving:{false,true}){
      auto c=asleep(),alone=asleep();c.food=alone.food=60;c.sleepSeed=alone.sleepSeed;
      draw(c,6000);const float x0=c.lastHeads[40].x,food=c.food;
      c.input.premuto=true;c.beginTouch(60,60);
      for(int t=0;t<9000;t+=30){
        if(moving){const int s=t/30%40;c.moveTouch(60+4*(s<20?s:40-s),60);}
        draw(c,30);
        assert(c.core.state()==State::Dorme&&c.food==food&&!c.eatingAtFinger&&!c.audio.chewing);
        assert(c.curiosity<.001f&&!c.flock.on&&!c.flock.amount&&c.audio.purring()<=moving);
      }
      if(!moving)assert(c.lastHeads[40].x==x0);
      else assert(c.purr>.9f);                                     // la carezza fa comunque le fusa
    }
    // Si addormenta mentre mangia: smette con gradualità. Si sveglia col dito giù: riprende da sveglia.
    lab::Creature c;c.reset();c.update(100);c.forceState(State::Sveglio);c.food=60;c.energy=50;draw(c,1500);
    c.input.premuto=true;c.beginTouch(60,60);draw(c,3000);assert(c.eatingAtFinger&&c.food>60&&c.curiosity>.9f);
    c.forceState(State::Dorme);draw(c,60);const float food=c.food;
    assert(!c.eatingAtFinger&&c.curiosity>.6f);draw(c,3000);assert(c.curiosity<.01f&&c.food==food);
    c.forceState(State::Sveglio);draw(c,60);assert(c.food==food);draw(c,3000);assert(c.eatingAtFinger&&c.food>food);
  }
  puts("Sonno: posa, tocco e carezze OK");
}
