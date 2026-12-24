#include <cassert>
#include <cstdio>
#include "../CreatureLab/control_center.h"
using creature_lab::State;

// Gioca cinque centri veri e lascia terminare Storm.
struct Result {int food,energy;State after;};
static Result win(int food,int energy){
  lab::Creature c;
  c.reset();
  c.forceState(State::Sveglio);
  c.update(100);
  c.food=food;c.energy=energy;
  c.gesture(lab::play);
  c.update(c.now+10);
  assert(c.core.state()==State::GiocoFisico);
  for(int i=0;i<2000&&c.core.state()==State::GiocoFisico;++i){
    const int32_t next=int32_t(c.now+10-c.rhythm.due);
    if(next>=0&&next<100)c.gesture(lab::lightShake);
    c.update(c.now+10);
  }
  assert(c.core.state()==State::Storm&&c.rewardDots==5);
  const Result r{int(c.food),int(c.energy),State::Nessuno};
  for(int i=0;i<1700&&c.core.state()==State::Storm;++i)c.update(c.now+10);
  return {r.food,r.energy,c.core.state()};
}
int main(){
  // Lontano dalle soglie il costo resta 10 di nutrimento e 20 di energia.
  Result r=win(80,100);
  assert(r.food==70&&r.energy==80&&r.after==State::Sveglio);
  // Vicino alle soglie si consuma solo ciò che è disponibile.
  r=win(30,60);assert(r.food==25&&r.energy==40&&r.after==State::Sveglio);
  r=win(80,45);assert(r.food==70&&r.energy==35&&r.after==State::Sveglio);
  // Ogni partita avviabile, da sola, torna a Sveglio.
  for(int food=22;food<=100;++food)assert(win(food,100).after==State::Sveglio);
  for(int energy=31;energy<=100;++energy)assert(win(80,energy).after==State::Sveglio);
  assert(win(22,31).after==State::Sveglio);
  puts("Costo della vittoria OK");
}
