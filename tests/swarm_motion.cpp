// Sonno e carezze: mucchio, profondità e stormo.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <vector>
#include "../CreatureLab/control_center.h"
using creature_lab::State;
namespace motion=lab::motion;
static uint16_t screen[320*240];
static void run(lab::Creature& c,int ms,int frame=33){
  for(int i=0;i<ms;i+=frame){
    c.update(c.now+frame);c.render(screen);
    if(c.core.state()==State::Dorme)for(const auto &g:motion::pool().grains)
      assert(g.x>=-155.1f&&g.x<=155.1f&&g.y>=-118.1f&&g.y<=118.1f&&g.z>=-.1f&&g.z<=motion::Pile::deep+.1f);
  }
}
static int seen(const lab::Creature& c){int n=0;for(int i=0;i<3*int(c.food);++i)n+=c.sight(i)>.02f;return n;}
static lab::Creature start(){
  lab::Creature c;c.reset();c.update(100);c.forceState(State::Sveglio);c.food=80;c.energy=90;run(c,1500);return c;
}
static lab::Creature asleep(){auto c=start();c.energy=40;c.forceState(State::Dorme);run(c,7000);assert(c.pile.still);return c;}
int main(){
  // Ogni inclinazione, a 30 e a 15 fotogrammi: nessuno esce, l'energia si spegne, poi tutto è fermo.
  for(int frame:{33,66})for(float to:{.6f,-1.f,0.f}){
    auto c=asleep();c.tilt=to?to:.8f;run(c,400,frame);const float moving=c.pile.energy(240);
    if(!to)c.tilt=0;
    c.energy=40;run(c,17000,frame);
    assert(c.core.state()==State::Dorme&&c.pile.still&&moving>1000);
    std::vector<motion::Grain> before(motion::pool().grains,motion::pool().grains+motion::most);
    run(c,1000,frame);
    for(int i=0;i<motion::most;++i)assert(before[i].x==motion::pool().grains[i].x&&before[i].y==motion::pool().grains[i].y);
    float middle=0;for(int i=0;i<240;++i)middle+=before[i].x/240;
    if(to)assert(middle*to>50);
  }
  // Schermo in su: cadono in fondo e spariscono, poi riaffiorano. Il conto non cambia.
  if(motion::sleepAbyss){
    auto c=asleep();const float food=c.food;
    c.facing=1;run(c,3200);assert(seen(c)==0&&c.food==food);
    run(c,6500);assert(seen(c)==3*int(food)&&c.food==food);
    c.facing=.2f;run(c,66);c.facing=1;run(c,3000);assert(seen(c)<20);
    assert(c.showPurr(4000));run(c,3000);assert(seen(c)>200);                // la carezza li richiama
    run(c,9000);c.facing=.2f;run(c,66);c.facing=1;run(c,3000);
    c.forceState(State::Sveglio);run(c,33);assert(c.food==food);              // si sveglia mentre sono in fondo
    run(c,2500);assert(c.food==food&&c.core.state()==State::Sveglio);
    auto d=asleep();d.facing=-1;run(d,3000);assert(seen(d)==240);              // verso il basso: contro il vetro
  }
  // Stormo: segue il dito senza salti, non è un anello, poi si scioglie da solo.
  for(int shape=0;shape<3;++shape){
    auto c=start();c.input.premuto=true;
    const auto at=[&](int t){const float a=6.2832f*t/1500;fireflies::Point p={160+70*cosf(a),130+60*sinf(a)};
      if(shape==1)p={160+110*sinf(a*.7f),120+70*sinf(a*1.4f)};
      if(shape==2){const float u=fmodf(t/1200.f,2);p={60+200*(u<1?u:2-u),180-90*fabsf(sinf(a))};}return p;};
    const auto p0=at(0);c.beginTouch(int(p0.x),int(p0.y));
    motion::Pool &p=motion::pool();std::vector<fireflies::Point> last(240);bool ready=false;float jump=0;
    int close=0,all=0;float spread=0;int looks=0;
    for(int t=0;t<6000;t+=33){
      const auto q=at(t);c.moveTouch(int(q.x),int(q.y));run(c,33);
      float mx=0,my=0;int n=0;
      for(int i=1;i<240;++i){
        if(ready)jump=fmaxf(jump,hypotf(p.shown[i].x-last[i].x,p.shown[i].y-last[i].y));
        last[i]={p.shown[i].x,p.shown[i].y};
        if(p.birds[i].weight>.9f){mx+=last[i].x;my+=last[i].y;++n;}
      }
      ready=true;
      if(t>3000&&n){
        mx/=n;my/=n;float mean=0,var=0;
        for(int i=1;i<240;++i)if(p.birds[i].weight>.9f)mean+=hypotf(last[i].x-160,last[i].y-130)/n;
        for(int i=1;i<240;++i)if(p.birds[i].weight>.9f){const float d=hypotf(last[i].x-160,last[i].y-130)-mean;var+=d*d/n;}
        spread+=sqrtf(var);++looks;
        for(int i=1;i<240;++i)if(p.birds[i].weight>.9f){++all;close+=hypotf(last[i].x-q.x,last[i].y-q.y)<115;}
      }
    }
    printf("Forma %d: %d nello stormo, vicini al dito %d%%, spessore %.0f px, passo massimo %.0f px\n",
      shape,all/(looks?looks:1),100*close/(all?all:1),spread/(looks?looks:1),jump);
    assert(all/looks>90&&close>all*6/10&&spread/looks>9&&jump<45);
    c.input.premuto=false;c.endTouch(6000);run(c,5000);
    for(int i=1;i<240;++i)assert(p.birds[i].weight<.02f);
  }
  puts("Mucchio, profondità e stormo OK");
}
