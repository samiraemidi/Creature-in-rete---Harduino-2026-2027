// Pallini stanchi a terra da svegli: li muove solo la gravità. E il comando "vittorie N".
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
#include "../CreatureLab/control_center.h"
using creature_lab::State;
namespace motion=lab::motion;
static uint16_t screen[320*240];
static void run(lab::Creature& c,int ms){for(int i=0;i<ms;i+=33){c.update(c.now+33);c.render(screen);}}
static lab::Creature awake(float energy,State state=State::Sveglio){
  lab::Creature c;c.reset();c.update(100);c.forceState(State::Sveglio);c.food=90;c.mood=80;c.energy=energy;run(c,1500);
  if(state!=State::Sveglio){c.forceState(state);run(c,4000);}
  c.energy=energy;run(c,5000);assert(c.core.state()==state);return c;
}
static std::vector<int> grounded(const lab::Creature& c){
  std::vector<int> all;for(int i=1;i<270;++i)if(c.restAmount(i)>=1)all.push_back(i);return all;
}
int main(){
  for(State state:{State::Sveglio,State::Annoiato}){
    auto c=awake(45,state);
    const auto down=grounded(c);assert(down.size()>120&&down.size()<180);
    struct Seen{int x,y;float gx,gy,gz;};std::vector<Seen> before;
    for(int i:down){const auto &g=motion::pool().grains[i];before.push_back({c.lastHeads[i].x,c.lastHeads[i].y,g.x,g.y,g.z});
      assert(g.y>90);} // davvero sul pavimento
    // Carezza a cerchi larghi sopra i pallini, fusa accese, poi dito fermo che dà da mangiare.
    int flying=0;const float food=c.food;
    c.input.premuto=true;c.beginTouch(60,200);
    for(int t=0;t<7000;t+=33){
      const float a=t*.004f;
      if(t<5000)c.moveTouch(int(160+110*sinf(a)),int(170+45*cosf(a*1.3f)));
      c.energy=45;c.mood=state==State::Annoiato?12:80;c.update(c.now+33);c.render(screen);
      if(c.core.state()!=state)break;
      for(unsigned k=0;k<down.size();++k){
        const int i=down[k];const auto &g=motion::pool().grains[i];
        assert(c.lastHeads[i].x==before[k].x&&c.lastHeads[i].y==before[k].y);
        assert(g.x==before[k].gx&&g.y==before[k].gy&&g.z==before[k].gz);
        assert(motion::pool().birds[i].weight==0);
      }
      for(int i=1;i<270;++i)flying+=motion::pool().birds[i].weight>.9f;
    }
    assert(flying>1000&&c.purrs>0);(void)food;
    c.input.premuto=false;c.endTouch(7000);
  }
  { // Inclinando scivolano, insieme e restando dentro.
    auto c=awake(45);const auto down=grounded(c);
    c.tilt=.8f;for(int t=0;t<3000;t+=33){c.energy=45;run(c,33);}
    float middle=0;for(int i:down)middle+=motion::pool().grains[i].x/down.size();
    assert(middle>60);
  }
  { // Stancandosi cadono da dove volano, senza salti. Con l'energia si rialzano poco alla volta.
    auto c=awake(100);assert(grounded(c).empty());
    auto travel=[&](float from,float to,int ms){
      float worst=0;std::vector<lab::Creature::PixelPoint> last(c.lastHeads,c.lastHeads+270);
      for(int t=0;t<ms;t+=33){
        c.energy=from+(to-from)*fminf(1,t/(.8f*ms));run(c,33);
        for(int i=1;i<270;++i){worst=fmaxf(worst,hypotf(c.lastHeads[i].x-last[i].x,c.lastHeads[i].y-last[i].y));last[i]=c.lastHeads[i];}
      }
      return worst;
    };
    const float fall=travel(100,80,3000);const auto down=grounded(c);
    assert(down.size()>40);for(int i:down)assert(motion::pool().grains[i].y>60);
    const float rise=travel(80,100,6000);assert(grounded(c).empty());
    printf("Passo massimo: cadendo %.0f px, rialzandosi %.0f px\n",fall,rise);
    assert(fall<36&&rise<45);
  }
  { // vittorie N
    using C=lab::Creature;
    assert(C::parseWins("0")==0&&C::parseWins("14")==14&&C::parseWins("60")==60&&C::parseWins("007")==7);
    for(const char *bad:{"","-1","61","99999999999999","dieci","1 4","3.5","+2"})assert(C::parseWins(bad)<0);
    auto c=awake(45);const float food=c.food,energy=c.energy,mood=c.mood,social=c.social;
    for(int wins:{20,1,14,60,0}){
      c.restoreWins(wins);assert(c.rewardDots==5*wins&&c.coloredDots()==5*wins);
      assert(c.food==food&&c.energy==energy&&c.mood==mood&&c.social==social&&c.core.state()==State::Sveglio);
      assert(c.visibleColored()==(5*wins<269?5*wins:269));
    }
    c.restoreWins(20);run(c,2000);assert(c.core.state()==State::Sveglio&&c.rewardDots==100);
    c.food=20;assert(c.visibleColored()==59&&c.coloredDots()==100); // gli altri arrivano mangiando
  }
  puts("Stanchi a terra e vittorie OK");
}
