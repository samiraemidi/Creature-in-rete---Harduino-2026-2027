#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include "../CreatureLab/control_center.h"
using creature_lab::State;
using Audio=lab::SwarmAudio;
static int16_t pcm[Audio::block];
static void run(lab::Creature& c,int ms){
  for(int i=0;i<ms;i+=23){c.update(c.now+23);c.audio.render(pcm,c.core.state(),false);}
}
static lab::Creature in(State s){
  lab::Creature c;c.reset();c.update(100);c.forceState(State::Sveglio);c.food=80;run(c,200);
  if(s!=State::Sveglio)c.forceState(s);
  run(c,2500);assert(c.core.state()==s);return c;
}
int main(){
  // Le due ricette: durata, buchi veri e sempre diversi, nessun salto fra campioni.
  for(int kind:{Audio::respiro,Audio::vetro}){
    int first[2]={};
    for(int take=0;take<2;++take){
      static Audio a;a=Audio{};a.startAmbient(kind,take?991:17);
      first[take]=a.holeAt[0];
      int n=0,silent=0;float last=0,jump=0,top=0;
      while(a.ambientLeft){
        const float v=a.ambient();++n;
        if(n>Audio::rate*2&&n<Audio::rate*3&&v==0)++silent;
        if(fabsf(v-last)>jump)jump=fabsf(v-last);
        if(fabsf(v)>top)top=fabsf(v);
        last=v;
      }
      assert(n==(kind==Audio::respiro?Audio::rate*45/10:Audio::rate*55/10));
      assert(top>.6f&&top<=1.01f&&jump<.45f&&fabsf(last)<.001f&&silent>50);
    }
    assert(first[0]!=first[1]);
  }
  // Solo negli stati ammessi, mai sopra un altro suono, e si ritira se arriva un gesto.
  for(State s:{State::Sveglio,State::Annoiato,State::Dorme})for(int kind:{0,1}){
    auto c=in(s);c.forceState(s);run(c,2500);assert(c.playAmbient(kind)&&c.audio.ambientKind==kind);
    assert(!c.playAmbient(kind));
  }
  for(State s:{State::GiocoFisico,State::Storm,State::Spaventato,State::Morto,State::Unisono})assert(!in(s).playAmbient());
  {lab::Creature egg;egg.reset();run(egg,400000);assert(!egg.playAmbient()&&!egg.audio.ambients);}
  {
    auto c=in(State::Sveglio);assert(c.playAmbient(1));run(c,2000);
    c.beginTouch(20,200);c.endTouch(60);run(c,150);assert(!c.audio.ambientLeft&&!c.playAmbient(0));
  }
  // Un solo timer: in tre ore di vita da 60 a 180 suoni in tutto, con entrambi i tipi.
  {
    auto c=in(State::Sveglio);
    unsigned heard=0;int kinds[2]={};uint32_t last=0;
    for(int i=0;i<3*3600*1000/23;++i){
      c.food=80;c.mood=90;c.energy=80;
      c.update(c.now+23);c.audio.render(pcm,c.core.state(),false);
      if(c.audio.ambients!=heard){
        heard=c.audio.ambients;++kinds[c.audio.ambientKind];
        if(last)assert(c.now-last>=60000&&c.now-last<=182000);
        last=c.now;
      }
    }
    printf("Tre ore: respiro %d, vetro %d\n",kinds[0],kinds[1]);
    assert(heard>=60&&heard<=180&&kinds[0]>15&&kinds[1]>15);
  }
  // A volume zero il suono aspetta invece di consumarsi in silenzio, e parte appena si può sentire.
  {
    auto c=in(State::Sveglio);c.audible=false;
    for(int i=0;i<10;++i){c.food=80;c.mood=90;c.energy=80;run(c,30000);}
    assert(!c.audio.ambients&&c.ambientWait==lab::Creature::silent);
    c.audible=true;run(c,100);assert(c.audio.ambients==1);
  }
  puts("Paesaggio sonoro OK");
}
