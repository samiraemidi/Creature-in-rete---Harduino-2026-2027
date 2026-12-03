// Posizioni nel display logico. Ogni campione della scia ripercorre la traiettoria della testa.
#pragma once
#include "creature_lab_core.h"

namespace fireflies {
using creature_lab::detail::wave;
using creature_lab::detail::Tau;
using creature_lab::Rgb;
struct Point { float x,y; };
constexpr Rgb white{255,255,255}, orange{255,124,27};
inline float unit(int i,int salt){
    uint32_t v=uint32_t(i+1)*2654435761u+uint32_t(salt)*2246822519u;
    v^=v>>16; v*=2246822519u; v^=v>>13;
    return float(v&65535u)/65535.f;
}
inline Point orbit(int i,float t){
    // Fasci vicini condividono una corrente; ogni testa ha fase e profondità proprie.
    const int flock=i%21;
    const float a=flock*2.39996f+unit(i,2)*1.02f+t*(.41f+.11f*unit(flock,1));
    const float flow=a+.27f*wave(3*a-.34f*t)+.18f*wave(2*a+.42f*t);
    const float depth=wave(a*2+.37f*t+flock*.53f);
    const float r=67+22*depth+9*wave(4*a+.21f*t)+17*(unit(i,3)-.35f);
    const float x=r*wave(flow+Tau/4);
    const float y=r*wave(flow)*(.32f+.68f*unit(flock,5))+13*wave(2*flow+.21f*t);
    const float twist=unit(flock,7)*Tau+.16f*unit(i,4)+.15f*wave(.24f*t+flock);
    return {x*wave(twist+Tau/4)-y*wave(twist),x*wave(twist)+y*wave(twist+Tau/4)};
}
inline Point target(float t){return orbit(17,t);}
inline float folded(float displacement,float half){
    float u=displacement/(4*half)+.25f;
    u-=int(u); if(u<0)u+=1;
    return half*(1-4*(u>.5f?u-.5f:.5f-u));
}
inline Point burst(int i,float t,bool intrusive){
    const float a=i*2.39996f, v=86+112*unit(i,1);
    const float bend=intrusive?1.8f:2.6f;
    return {folded(t*v*wave(a)+21*(wave(a+t*bend)-wave(a)),158),
            folded(t*v*wave(a+Tau/4)+18*(wave(a-t*bend)-wave(a)),118)};
}
inline float bounded(float v){return v<0?0:v>1?1:v;}
inline float ease(float x){x=bounded(x);return x*x*(3-2*x);}
inline Point between(Point a,Point b,float u){return {a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u};}
constexpr float bubbleRadius=58;
inline Point crumb(int i){
    const int pile=i%5;
    const float sideways=2*unit(i,10)-1;
    const float height=(1-sideways*sideways)*unit(i,11)*5;
    return {(pile-2)*17.f+7*sideways,119-height};
}
inline Point hatching(int i,float t,Point awake){
    // Frenata breve alla fine dei due secondi di caos; il bersaglio resta fermo.
    if(t>=6.81f)return awake;
    const float stop=bounded((t-1.72f)/.28f);
    const float flight=t<1.72f?t:1.72f+.28f*(stop-.5f*stop*stop);
    const Point scattered=burst(i,flight,false);
    if(t<=3)return scattered;
    const Point food=crumb(i);
    const float approach=ease((t-3-.18f*unit(i,5))/1.18f);
    Point feeding=between(scattered,food,approach);
    feeding.x+=11*wave(Tau*.5f*approach)*wave(i*2.39f);
    const float bite=.5f+.5f*wave(t*(13+5*unit(i,2))+i*2.39f);
    feeding.x+=approach*(1.3f+2.6f*bite)*wave(i*.79f+6*t);
    feeding.y-=approach*bite*bite*(2+3*unit(i,7));
    const float lift=ease((t-5.0f-.36f*unit(i,3))/1.45f);
    return between(feeding,awake,lift);
}
// Ogni figura usa una fase comune e corsie vicine: il gruppo resta leggibile.
inline Point figure(int i,float t,int sequence,uint32_t seed){
    const int family=((seed&3)+sequence*((seed&4)?3:1))%4;
    const int parent=i%160, lane=parent%4;
    const float split=ease((t-.35f)/1.3f)*(i/160);
    const float a=Tau*(parent/4)/40.f+.82f*t+.055f*lane+.10f*split;
    const float strand=(lane-1.5f)*3.2f+split*3.4f;
    float x,y;
    if(family==0){ // Rosetta che apre i petali.
      const float r=65+26*wave(4*a+.56f*t)+strand;
      x=r*wave(a+Tau/4);y=r*wave(a);
    }else if(family==1){ // Due nastri che si annodano.
      x=(108+strand)*wave(a);y=(64+strand)*wave(2*a+.42f*wave(t));
    }else if(family==2){ // Spirali gemelle che si inseguono.
      const float r=54+42*wave(a)+strand;
      const float turn=2*a+.46f*t+(lane%2)*Tau/2;
      x=r*wave(turn+Tau/4);y=r*wave(turn);
    }else{ // Onda ripiegata in un ventaglio.
      x=86*wave(a)+18*wave(3*a+.3f*t);
      y=(46+strand)*wave(3*a)+23*wave(a+.75f*t);
    }
    const float spin=.21f*t+sequence*.91f+(seed%97)*.065f;
    return {x*wave(spin+Tau/4)-y*wave(spin),x*wave(spin)+y*wave(spin+Tau/4)};
}
inline Point choreography(int i,float t,bool unison,bool intrusive,uint32_t seed){
    const float age=unison?t:t-3.f;
    if(age<0)return burst(i,t,intrusive);
    const float interval=unison?1.5f:2.f;
    const int section=int(age/interval);
    const float mix=ease((age-section*interval)/.62f);
    const Point target=figure(i,t,section,seed);
    if(mix>=1)return target;
    const Point from=section?figure(i,t,section-1,seed):burst(i%160,t,intrusive);
    return between(from,target,mix);
}
inline Point shiver(int i,float t,float amplitude){
    return {amplitude*wave(31*t+i)*wave(8*t+i*.7f),
            amplitude*wave(39*t+i*.57f)};
}
inline Point restless(int i,float t){
    const Point start=orbit(i,0);
    const float angle=i*2.39996f, velocity=65+82*unit(i,1);
    const auto twitch=shiver(i,t,5);
    return {folded(start.x+t*velocity*wave(angle)+twitch.x,156),
            folded(start.y+t*velocity*wave(angle+Tau/4)+twitch.y,114)};
}
inline Point bed(int i,uint32_t seed){
    const int salt=int(seed%65521);
    return {306*unit(i,salt)-153,118-5*unit(i,salt+1)};
}
inline Point sick(int i,float t,Rgb &color){
    using namespace creature_lab;
    const float fallAt=10.f*i;
    const float flight=t<fallAt?t:fallAt;
    Point pos=restless(i,flight);
    const float drop=ease((t-fallAt)*1000/sickFallMs);
    const float red=ease((t-fallAt)/1.05f);
    const float gray=182+24*unit(i,4);
    color={uint8_t(gray+(255-gray)*red),uint8_t(gray+(20-gray)*red),uint8_t(gray+(24-gray)*red)};
    const float floor=116-6*unit(i,6);
    const float quiet=ease((t-fallAt-2.5f-unit(i,11)*1.1f)/1.4f);
    const auto tremor=shiver(i,t,2.4f*(1-quiet));
    pos.x+=drop*tremor.x;
    pos.y+=(floor-pos.y)*drop*drop+drop*tremor.y;
    return pos;
}
constexpr Rgb spectrum[]={{255,52,81},{255,132,27},{255,226,60},{81,248,92},
                         {30,233,238},{74,128,255},{166,92,255},{252,69,199}};
inline Point bored(int i,float t,float &light){
    const float delay=unit(i,2)*9, u=t-delay;
    // Frenata in due secondi, breve sospensione, poi caduta verticale.
    const float brake=u<0?u:u<2?u-.25f*u*u:1;
    Point p=orbit(i,delay+brake);
    if(u<2.6f)return p;
    const float fall=u-2.6f;
    const float from=p.y, floor=118;
    p.y+=24*fall*fall;
    if(p.y>=floor){
        // Ricava il tempo di impatto dalla distanza (Newton, valori in secondi).
        float impact=1;
        for(int j=0;j<4;j++)impact=.5f*(impact+(floor-from)/(24*impact));
        const float after=fall-impact;
        p.y=floor-(after<.8f?24*after*(.8f-after):0);
        light=after<1.f?1-after:0;
    }
    return p;
}
} // namespace fireflies
