#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include "../CreatureLab/control_center.h"
// Basta la parte di progress_sd.h che non tocca la scheda.
struct File {
  operator bool() const{return false;} unsigned size(){return 0;}
  unsigned read(uint8_t*,unsigned){return 0;} unsigned write(const uint8_t*,unsigned){return 0;}
  void flush(){} void close(){}
};
struct Card {bool exists(const char*){return false;} File open(const char*,int){return {};}} SD;
struct Port {template<class... A> void printf(A...){} void println(const char*){}} Serial;
enum {FILE_READ,FILE_WRITE};
struct BusLock {BusLock(){} ~BusLock(){}};
#include "../CreatureLab/progress_sd.h"
using creature_lab::State;

static void run(lab::Creature &c,uint32_t ms){for(uint32_t end=c.now+ms;c.now<end;)c.update(c.now+20);}
// Una sessione come la vede il firmware: tempo trascorso, 60 s, poi la radio torna libera.
static void session(lab::Creature &c,uint32_t from=0,uint32_t to=60000){
  for(uint32_t t=from;t<to;t+=20){
    c.followSession(true,t,60000);c.update(c.now+20);
    assert(c.core.state()==State::Unisono&&c.core.stateAge(c.now)==t);
  }
  c.followSession(false);c.update(c.now+20);
}
static lab::Creature in(State state){
  lab::Creature c;c.reset();
  if(state!=State::Nessuno){c.forceState(state);c.update(100);run(c,300);}
  assert(c.core.state()==state);
  return c;
}
int main(){
  // Si entra da ogni stato, senza energia e in piena pausa di specie; si torna dov'era.
  const State all[]={State::Sveglio,State::GiocoFisico,State::Storm,State::Dorme,State::Annoiato,
                     State::Spaventato,State::Malato,State::Morto,State::Nessuno};
  for(State s:all){
    auto c=in(s);
    if(s!=State::Dorme&&s!=State::Malato&&s!=State::Morto)c.energy=31;
    const float food=c.food,energy=c.energy,mood=c.mood;
    const uint32_t age=c.core.stateAge(c.now);
    session(c);
    assert(c.core.state()==s&&c.core.stateAge(c.now)==age+20);
    assert(c.food==food&&c.energy==energy&&c.mood==mood);
    assert(c.core.incontroRestante(c.now,c.input.cooldownIncontroMs)>0);
    c.followSession(true,0,60000);c.update(c.now+20); // la pausa non impedisce di accettare
    assert(c.core.state()==State::Unisono);
    c.followSession(false);c.update(c.now+20);
    assert(c.core.state()==s);
  }
  // Uovo toccato tre volte: gli 8 s della schiusa si fermano durante l'incontro.
  {
    lab::Creature c;c.reset();
    for(int i=0;i<3;++i){c.beginTouch(160,120);c.update(c.now+200);c.endTouch(60);}
    run(c,3000);assert(c.core.state()==State::Nascita);
    c.followSession(true,0,60000);c.update(c.now+20);
    progress::Record r;r.capture(c);
    assert(State(r.state)==State::Nascita&&r.taps==3&&r.age<4000);
    session(c,20);assert(c.core.state()==State::Nascita);
    run(c,3000);assert(c.core.state()==State::Nascita);
    run(c,3000);assert(c.core.state()==State::Sveglio);
  }
  // Un salvataggio durante l'incontro non guarisce, non resuscita e non fa nascere.
  for(State s:{State::Nessuno,State::Morto,State::Malato,State::Dorme,State::Spaventato}){
    auto c=in(s);const uint32_t age=c.core.stateAge(c.now);
    c.followSession(true,30000,60000);c.update(c.now+20);
    progress::Record r;r.capture(c);
    assert(State(r.state)==s&&r.age<=age+20&&r.motion<=r.age);
    lab::Creature d;r.restore(d,c.now);assert(d.core.state()==s);
  }
  // La calma già ottenuta e il ritmo della malattia restano.
  {
    auto c=in(State::Spaventato);
    c.gesture(lab::caress);c.update(c.now+20);assert(c.core.soothed()==1);
    session(c);assert(c.core.soothed()==1&&c.fearTarget>.6f&&c.fearTarget<.7f);
    auto m=in(State::Malato);run(m,9000);
    const float food=m.food;session(m);run(m,1000);
    assert(m.core.state()==State::Malato&&food-m.food<=1);
  }
  // Chi entra a metà sessione parte dal tempo comune.
  {
    auto c=in(State::Sveglio);
    c.followSession(true,41000,60000);c.update(c.now+20);
    assert(c.audio.sessionMs==41000&&c.lastEncounterBeat==61);
  }
  // Pressione lunga: esce solo il dito appoggiato a Unisono iniziato. Il tap cambia il muto.
  {
    auto hold=[](lab::Creature &c,uint32_t from,uint32_t ms){
      for(uint32_t t=0;t<ms;t+=20){c.followSession(true,from+t,60000);c.update(c.now+20);}
    };
    auto c=in(State::Sveglio);
    c.input.premuto=true;c.beginTouch(160,120);run(c,3000);
    hold(c,0,4000);assert(!c.wantsToLeave());
    c.input.premuto=false;c.endTouch(7000);
    const bool muted=c.rhythm.muted;
    c.input.premuto=true;c.beginTouch(160,120);hold(c,4000,1500);assert(!c.wantsToLeave());
    hold(c,5500,600);assert(c.wantsToLeave()&&c.rhythm.muted==muted);
    c.holding=c.unisonTouch=false;c.input.premuto=false;
    hold(c,6100,100);c.beginTouch(160,120);hold(c,6200,100);c.endTouch(100);
    assert(c.rhythm.muted!=muted);
  }
  // Il dito che raccoglie lo Storm apre l'incontro e, se resta fermo, non lo chiude.
  {
    auto c=in(State::Storm);
    c.input.premuto=true;c.beginTouch(160,120);run(c,2600);assert(c.stormPending);
    for(uint32_t t=0;t<5000;t+=20){c.followSession(true,t,60000);c.update(c.now+20);assert(!c.wantsToLeave());}
    assert(c.core.ingressoUnisono()==1);
    c.followSession(false);c.update(c.now+20);
    assert(c.core.state()==State::Sveglio&&!c.stormPending);
  }
  // Uno stato scelto a mano durante la sessione vince sull'incontro.
  {
    auto c=in(State::Sveglio);
    c.followSession(true,0,60000);c.update(c.now+20);
    c.forceState(State::Storm);c.followSession(false);c.update(c.now+20);
    assert(c.core.state()==State::Storm);
  }
  // La prova locale dal menu resta di 8 s e non consuma la pausa.
  {
    auto c=in(State::Sveglio);
    c.forceState(State::Unisono);c.localTest=true;c.followSession(false);c.update(c.now+20);
    run(c,7000);assert(c.core.state()==State::Unisono);
    run(c,1500);assert(c.core.state()==State::Sveglio&&!c.core.incontroRestante(c.now,240000));
  }
  puts("Unisono v2 OK");
}
