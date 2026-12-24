#include <cassert>
#include <cstdio>
#include "../CreatureLab/control_center.h"
using creature_lab::State;
// Addormenta la creatura in una posa, la porta nell'altra in moveMs e restituisce lo stato.
static State sleep(float x,float turn,float toX,float toTurn,int moveMs,int before=4000){
  lab::Creature c;c.reset();c.update(100);c.forceState(State::Sveglio);
  c.tilt=x;c.overturn=turn;
  for(int i=0;i<60;i++)c.update(c.now+30);
  c.forceState(State::Dorme);
  for(int i=0;i<before;i+=30)c.update(c.now+30);
  for(int i=30;i<=moveMs;i+=30){
    const float part=float(i)/moveMs;
    c.tilt=x+(toX-x)*part;c.overturn=turn+(toTurn-turn)*part;c.update(c.now+30);
  }
  for(int i=0;i<60;i++)c.update(c.now+30);
  return c.core.state();
}
int main(){
  // La posa in cui si addormenta non conta, nemmeno in verticale.
  assert(sleep(0,0,0,0,0)==State::Dorme);
  assert(sleep(.93f,.66f,.93f,.66f,0)==State::Dorme);
  assert(sleep(1,1,1,1,0)==State::Dorme);
  // Subito dopo il pulsante può essere mossa liberamente.
  assert(sleep(0,0,1,1,210,600)==State::Dorme);
  assert(sleep(1,1,0,0,210,300)==State::Dorme);
  // Appoggiarla sul tavolo non la spaventa. Rovesciarla di colpo sì.
  assert(sleep(.9f,.58f,0,0,1000)==State::Dorme);
  assert(sleep(0,0,1,1,210)==State::Spaventato);
  assert(sleep(.6f,.25f,-.6f,1.4f,210)==State::Spaventato);
  puts("Posa del sonno: ok");
}
