#include <cassert>
#include <cstdio>
#include "../CreatureLab/control_center.h"
using creature_lab::State;
static void run(lab::Creature& c,int ms){for(int i=0;i<ms;i+=10)c.update(c.now+10);}
static void sick(lab::Creature& c,int wins){
  c.reset();c.update(100);c.forceState(State::Sveglio);run(c,100);
  c.restoreWins(wins);c.food=creature_lab::sickFood;run(c,20);
  assert(c.core.state()==State::Malato&&c.coloredDots()==wins*5);
}
static void feed(lab::Creature& c,int ms){
  c.input.premuto=true;c.beginTouch(160,120);run(c,ms);
  c.input.premuto=false;c.endTouch(ms);run(c,10);
}
int main(){
  lab::Creature c;
  // Curata presto: restano le vittorie, ma i colorati persi non tornano.
  sick(c,4);run(c,9000);
  const int left=c.coloredDots();
  assert(left<20&&left>0&&c.rewardDots==20);
  feed(c,30000);
  assert(c.core.state()==State::Sveglio&&c.food>30&&c.coloredDots()==left&&c.rewardDots==20);
  // Da sana il digiuno non toglie colori.
  c.food=22;run(c,60000);assert(c.coloredDots()==left);
  // Persi tutti i colorati, le vittorie tornano a zero e il cibo porta solo bianchi.
  sick(c,4);run(c,40000);
  assert(c.rewardDots==0&&c.coloredDots()==0&&c.invitationColor==0&&c.core.state()==State::Malato);
  feed(c,30000);assert(c.core.state()==State::Sveglio&&c.coloredDots()==0);
  // Con molte vittorie i colorati non superano mai i pallini rimasti.
  sick(c,30);run(c,3000);
  while(c.food>1){run(c,1000);assert(!c.rewardDots||c.coloredDots()<=60);}
  assert(c.rewardDots==0);
  // Una nuova vittoria aggiunge cinque colorati a quelli rimasti.
  sick(c,2);run(c,5000);const int kept=c.coloredDots();c.rewardDots+=5;assert(c.coloredDots()==kept+5);
  puts("Colorati persi da malata: ok");
}
