// Il suono non deve grattare: niente campioni ripetuti, click o tagli nel mix finale.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
#include "../CreatureLab/control_center.h"
using creature_lab::State;
using Audio=lab::SwarmAudio;
// Un click è un salto della derivata terza molto sopra la sua media vicina.
static int clicks(const std::vector<int16_t> &x,int from=0){
  int found=0,last=-1000;float mean=0;
  for(int i=0;i+3<int(x.size());++i){
    const float d=fabsf(float(x[i+3]-3*x[i+2]+3*x[i+1]-x[i]));
    if(i>=from+256&&d>14*mean+60&&i-last>400){++found;last=i;}
    mean+=(d-mean)/(i<256?i+1:256);
  }
  return found;
}
static void run(Audio &a,State s,int blocks,std::vector<int16_t> &x){
  int16_t b[Audio::block];
  for(int k=0;k<blocks;++k){a.render(b,s,false);x.insert(x.end(),b,b+Audio::block);}
}
int main(){
  // Voce ed eco, dalla creatura riposata a quella stanca.
  for(State s:{State::Sveglio,State::Annoiato,State::Dorme})for(int energy:{100,90,60,30,10}){
    static Audio a;a=Audio{};a.needs(90,energy,90,90);
    std::vector<int16_t> x;run(a,s,360,x);
    int top=0;for(int v:x)top=abs(v)>top?abs(v):top;
    const int n=clicks(x,Audio::rate);
    printf("stato %d energia %d: picco %d, click %d\n",int(s),energy,top,n);
    assert(!n&&top<32000);
  }
  // Paesaggio: i buchi non fanno click.
  for(int kind:{Audio::respiro,Audio::vetro})for(uint32_t seed=1;seed<40;++seed){
    static Audio a;a=Audio{};a.startAmbient(kind,seed*977);
    std::vector<int16_t> x;
    while(a.ambientLeft)x.push_back(int16_t(32767*.09f*a.ambient()));
    assert(!clicks(x));
  }
  // Masticazione.
  {static Audio a;a=Audio{};a.needs(90,90,90,90);a.chewing=true;std::vector<int16_t> x;run(a,State::Sveglio,200,x);
   printf("pasto: click %d\n",clicks(x,Audio::rate));}
  // Cambio di stato: il primo campione continua l'ultimo.
  int worst=0;
  for(int wait=60;wait<100;++wait)for(State to:{State::Annoiato,State::Dorme,State::GiocoFisico}){
    static Audio a;a=Audio{};a.needs(90,60,90,90);
    std::vector<int16_t> x;run(a,State::Sveglio,wait,x);const size_t at=x.size();run(a,to,4,x);
    const int jump=abs(x[at]-x[at-1]);worst=jump>worst?jump:worst;
  }
  printf("salto al cambio di stato: %d\n",worst);assert(worst<40);
  puts("Suono pulito OK");
}
