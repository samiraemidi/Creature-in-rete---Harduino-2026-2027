#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <vector>
#include "../CreatureLab/control_center.h"
using creature_lab::State;
using Shake=lab::ShakeDetector;
static void run(lab::Creature& c,int ms){for(int i=0;i<ms;i+=20)c.update(c.now+20);}
static lab::Creature awake(){
  lab::Creature c;c.reset();c.update(100);c.forceState(State::Sveglio);c.food=80;run(c,1000);return c;
}
// Quante scosse forti e quanti battiti produce un segnale campionato ogni 30 ms.
struct Count {int strong=0,beats=0;};
template<class F> static Count feel(F g,int ms,bool playing){
  Shake s;Count n;
  for(int t=1000;t<1000+ms;t+=30){
    const float a=g(t-1000);
    const auto e=s.update(t,fabsf(a),fabsf(a),playing);
    n.strong+=e==Shake::strong;n.beats+=e==Shake::beat;
  }
  return n;
}
static void circles(lab::Creature& c,float cx,float cy,float r,int turns,int way,int ms=1000){
  c.input.premuto=true;c.beginTouch(int(cx+r),int(cy));
  for(int t=0;t<=turns*ms;t+=20){
    const float a=way*6.2832f*t/ms;
    c.moveTouch(int(cx+r*cosf(a)),int(cy+r*sinf(a)));c.update(c.now+20);
  }
}
int main(){
  // Appoggiarla: un urto solo, anche violento, con qualche vibrazione. Passarla di mano: sotto 1 g.
  assert(!feel([](int t){return t<60?6.f:t<120?1.5f:0.f;},2000,false).strong);
  assert(!feel([](int t){return .9f*sinf(t*.006f);},6000,false).strong);
  assert(!feel([](int t){return 2.6f*sinf(t*.025f);},6000,false).strong); // scossa media
  assert(!feel([](int t){return t%1500<40?5.f:0.f;},9000,false).strong);   // colpi isolati
  assert(feel([](int t){return 5.f*sinf(t*.028f);},1500,false).strong);    // scossa davvero forte
  // Nel gioco la sensibilità resta quella di prima, fuori dal gioco le scosse leggere non contano.
  const auto light=[](int t){return t%600<90?.4f:0.f;};
  assert(feel(light,3000,true).beats==5&&!feel(light,3000,false).beats);

  // L'uovo nasce solo con i tocchi.
  {
    lab::Creature c;c.reset();run(c,100);
    for(int i=0;i<10;++i){c.gesture(lab::shake);run(c,100);c.gesture(lab::lightShake);run(c,100);}
    assert(c.core.state()==State::Nessuno&&!c.core.cracks());
    for(int i=0;i<3;++i){c.beginTouch(160,120);run(c,200);c.endTouch(60);}
    assert(c.core.cracks()==3);run(c,8200);
    assert(c.core.state()==State::Sveglio&&c.food==20);
    // Nasce col 20% e non si ammala subito: circa dieci minuti di margine.
    run(c,9*60000);assert(c.core.state()!=State::Malato);
    run(c,2*60000);assert(c.core.state()==State::Malato);
  }
  // In Storm una scossa leggera non spaventa più, una molto forte sì.
  {
    auto c=awake();c.forceState(State::Storm);run(c,500);
    c.gesture(lab::lightShake);run(c,100);assert(c.core.state()==State::Storm);
    c.gesture(lab::shake);run(c,40);assert(c.core.state()==State::Spaventato);
  }
  // Ritmo: un po' prima e un po' dopo vanno bene, troppo no.
  for(int shift:{-300,-200,0,200,300,-400,400}){
    auto c=awake();c.gesture(lab::play);run(c,20);assert(c.core.state()==State::GiocoFisico);
    for(int k=0;k<5&&c.core.state()==State::GiocoFisico;++k){
      const uint32_t at=c.rhythm.heartStart+650+1080*k+shift;
      while(c.now<at)c.update(c.now+10);
      c.gesture(lab::lightShake);c.update(c.now+10);
    }
    const bool near=shift>=-320&&shift<=320;
    assert((c.core.state()==State::Storm)==near);
  }
  // Cerchi nei due versi: un giro alla volta, poco umore.
  for(int way:{1,-1}){
    auto c=awake();c.mood=40;c.boredomClock=0;
    circles(c,110,150,60,4,way);
    assert(c.core.state()==State::Sveglio&&c.circle.turns==4&&c.circle.way==way);
    assert(c.mood>=41&&c.mood<=42&&c.purr>.9f);
    c.input.premuto=false;c.endTouch(4000);run(c,3000);
  }
  // Strofinare avanti e indietro è una carezza, non un cerchio.
  {
    auto c=awake();c.input.premuto=true;c.beginTouch(100,150);
    for(int t=0;t<4000;t+=20){const int s=t/20%40;c.moveTouch(100+5*(s<20?s:40-s),150+(s%3));c.update(c.now+20);}
    assert(!c.circle.turns);
    const float mood=c.mood;c.input.premuto=false;c.endTouch(4000);run(c,40);assert(c.mood==mood+1);
  }
  // Fusa: entrano ed escono senza scatti, il respiro si vede e i bisogni non cambiano.
  for(bool asleep:{false,true}){
    auto c=awake();c.mood=60;
    if(asleep){c.energy=50;c.forceState(State::Dorme);run(c,1000);}
    const auto state=c.core.state();
    assert(state==(asleep?State::Dorme:State::Sveglio)&&!c.purr);
    const float food=c.food,mood=c.mood,energy=c.energy;
    assert(c.showPurr(5000));float before=0,low=2,high=-2;
    for(int t=0;t<12000;t+=20){
      c.update(c.now+20);assert(fabsf(c.purr-before)<.09f);before=c.purr;
      if(t>1700&&t<4900){low=fminf(low,c.purrSwell());high=fmaxf(high,c.purrSwell());}
    }
    assert(low<-.95f&&high>.95f);
    assert(!c.purr&&c.core.state()==state&&c.food==food&&c.mood==mood&&c.energy>=energy&&c.energy<=energy+(asleep?2:0));
  }
  // Nessuna fusa da spaventata o malata: il tremore resta solo loro.
  for(auto s:{State::Spaventato,State::Malato}){
    auto c=awake();c.forceState(s);run(c,200);assert(!c.showPurr());
    c.gesture(lab::caress);run(c,400);assert(c.core.state()!=s||!c.purr);
  }
  // A 100 non mangia e non si raccoglie sotto il dito. A 99 arriva a 100 e smette.
  {
    auto c=awake();c.food=100;c.foodClock=0;
    c.input.premuto=true;c.beginTouch(60,180);run(c,5000);
    assert(c.food==100&&!c.eatingAtFinger&&!c.audio.chewing&&c.curiosity<.01f&&!c.lastMealAt);
    auto d=awake();d.food=99;d.foodClock=0;
    d.input.premuto=true;d.beginTouch(60,180);run(d,1100);assert(d.food==100&&d.lastMealAt);
    run(d,2000);assert(!d.eatingAtFinger&&!d.audio.chewing&&d.curiosity<.05f);
  }
  // Peso: supera di poco il punto d'arrivo, poi si ferma. Le pareti trattengono tutti.
  {
    auto c=awake();c.tilt=1;float top=0;
    for(int i=0;i<200;++i){c.update(c.now+20);if(c.swayX>top)top=c.swayX;}
    assert(top>38&&top<50&&fabsf(c.swayX-36)<.5f);
    for(float x=-400;x<400;x+=7){const auto p=c.aloft(5,{x,-x});assert(p.x>=-157&&p.x<=156&&p.y>=-117&&p.y<=116);}
  }
  puts("Gesti, nascita, ritmo e peso OK");
}
