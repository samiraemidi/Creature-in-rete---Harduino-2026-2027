// Suono delle fusa: scelta, inviluppo, livello, nessun click.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include "../CreatureLab/control_center.h"
using creature_lab::State;
using Audio=lab::SwarmAudio;
static int16_t pcm[Audio::block];
static lab::Creature in(State s,float food=80){
  lab::Creature c;c.reset();c.update(100);c.forceState(State::Sveglio);c.food=food;c.energy=60;
  if(s!=State::Sveglio)c.forceState(s);
  for(int i=0;i<2500;i+=23){c.update(c.now+23);c.audio.render(pcm,c.core.state(),false);}
  c.food=food;return c;
}
static float expected(float p){
  return p<.42f?.12f+.88f*.75f*powf(sinf(3.14159f*p/.42f),1.2f):.12f+.88f*powf(fmaxf(0,sinf(3.14159f*(p-.42f)/.58f)),.9f);
}
int main(){
  for(int i=0;i<1000;++i)assert(fabsf(Audio::purrEnvelope(i*.001f)-expected(i*.001f))<.05f);
  // Meno di 100 pallini: a granelli. Da 100 in su: di respiro. Non cambia a metà carezza.
  {auto c=in(State::Sveglio,33);assert(c.showPurr(4000));c.update(c.now+23);assert(c.audio.purrKind==Audio::purrGrains);
   for(int i=0;i<60;++i){c.food=60;c.update(c.now+23);c.audio.render(pcm,c.core.state(),false);assert(c.audio.purrKind==Audio::purrGrains);}}
  {auto c=in(State::Sveglio,34);assert(c.showPurr(4000));c.update(c.now+23);assert(c.audio.purrKind==Audio::purrBreathing);}
  for(State s:{State::GiocoFisico,State::Storm,State::Unisono,State::Spaventato,State::Malato,State::Morto}){
    auto c=in(s);if(c.core.state()!=s)continue;assert(!c.showPurr(2000));c.update(c.now+23);assert(!c.audio.purring());}
  for(int kind:{Audio::purrBreathing,Audio::purrGrains})for(bool soft:{false,true}){
    static Audio a;a=Audio{};a.startPurr(kind,soft,0,77);
    const int hold=Audio::rate*9;float last=0,jump=0,top=0;double power=0;int n=0;
    for(;n<Audio::rate*12&&(n<hold||a.purring());++n){
      if(n==hold)a.stopPurr();
      a.purrClock=fmodf(n/float(Audio::rate)/Audio::purrCycle(soft),1);
      const float v=a.purrSample();jump=fmaxf(jump,fabsf(v-last));top=fmaxf(top,fabsf(v));if(n<hold)power+=v*v;last=v;
    }
    const float tail=float(n-hold)/Audio::rate;
    printf("%s %s: rms %.4f picco %.3f salto %.4f coda %.2f s\n",kind?"granelli":"respiro",soft?"sonno":"sveglia",sqrt(power/hold),top,jump,tail);
    assert(top>.03f&&top<.35f&&jump<.12f&&fabsf(last)<.002f&&fabsf(tail-(soft?1.6f:.9f))<.05f);
  }
  // Mix vero: niente saturazione. Le fusa si sentono sopra la voce di fondo.
  for(State s:{State::Sveglio,State::Dorme})for(int kind:{-1,0,1}){
    auto c=in(s);if(kind>=0)assert(c.showPurr(6000,kind));
    double power=0;int top=0,n=0;
    for(int i=0;i<240;++i){c.update(c.now+23);c.audio.render(pcm,c.core.state(),false);
      for(auto v:pcm){power+=double(v)*v;++n;if(abs(v)>top)top=abs(v);}}
    printf("Mix %s, %s: rms %.0f picco %d\n",s==State::Dorme?"sonno":"sveglia",kind<0?"solo voce":kind?"granelli":"respiro",sqrt(power/n),top);
    assert(top<32000);
  }
  puts("Suono delle fusa OK");
}
