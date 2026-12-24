#include <cassert>
#include <cstdio>
#include <cstdlib>
#include "../CreatureLab/creature.h"
static lab::Creature c;
using Audio=lab::SwarmAudio;
using State=creature_lab::State;
static int peak=0;
void blocks(int n){
  int16_t samples[512];
  while(n--){
    c.audio.render(samples,c.core.state(),false);
    for(auto x:samples)if(abs(x)>peak)peak=abs(x);
  }
}
int main(){
 c.reset();
 for(int i=1;i<=3;i++){
   c.beginTouch(160,120);c.update(i*250);c.endTouch(60);
   assert(c.audio.inflection==Audio::pleasure&&c.audio.callLeft>0);blocks(10);
 }
 c.update(9000);assert(c.core.state()==State::Sveglio);
 c.gesture(lab::play);c.update(9010);blocks(5);
 c.gesture(lab::contact);c.update(9220);assert(c.audio.inflection==Audio::miss);blocks(18);
 for(int i=0;i<5;i++){
   c.gesture(lab::contact);c.update(9660+1080*i);
   assert(c.audio.inflection==(i<4?Audio::hit:Audio::release));
   blocks(46);
 }
 assert(c.core.state()==State::Storm);
 c.gesture(lab::contact);c.update(14420);
 assert(c.core.state()==State::Spaventato&&c.audio.inflection==Audio::fear);blocks(16);
 printf("Egg, miss, hit, storm, fear OK. Peak %d\n",peak);assert(peak<32111);
}
