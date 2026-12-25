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
    return float(v&65535u)*(1/65535.f);
}
// z negativo è il fondo della stanza. La camera resta al centro della faccia aperta.
inline float flightZ(int i,float t){
    return -.32f+.68f*wave(i*2.39996f+t*(.57f+.06f*(i%9)))+.19f*wave(t*.93f+i*.71f);
}
inline float perspective(float z){return creature_lab::detail::inverse(1-.43f*z);}
inline float depthLight(float z){
    const float l=.79f+.33f*z;return l<.24f?.24f:l>1?1:l;
}
inline Rgb distanceTint(Rgb ink,float z){
    if(z>=0)return ink;
    const float gray=(ink.r+2.f*ink.g+ink.b)*.25f;
    const float haze=z< -1.5f?.3f:-.2f*z;
    return {uint8_t(ink.r+(gray-ink.r)*haze),uint8_t(ink.g+(gray-ink.g)*haze),
            uint8_t(ink.b+(gray-ink.b)*haze)};
}
inline Point project(Point p,float z){
    const float k=perspective(z);return {p.x*k,p.y*k};
}
// In fondo alla stanza il banco rimane unito e vibra sul posto.
inline Point trembling(int i,float t){
    const float a=i*2.39996f+.12f*wave(t*1.6f+i);
    const float r=10+59*unit(i,2);
    return {r*wave(a)+7*wave(t*31+i*3.1f)+4*wave(t*20),
            .77f*r*wave(a+Tau/4)+7*wave(t*36+i)+3*wave(t*23)};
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
    float u=displacement*creature_lab::detail::inverse(4*half)+.25f;
    u-=int(u); if(u<0)u+=1;
    return half*(1-4*(u>.5f?u-.5f:.5f-u));
}
inline Point burst(int i,float t,bool intrusive){
    const float a=i*2.39996f, v=86+112*unit(i,1);
    const float bend=intrusive?1.8f:2.6f;
    return {folded(t*v*wave(a)+21*(wave(a+t*bend)-wave(a)),158),
            folded(t*v*wave(a+Tau/4)+18*(wave(a-t*bend)-wave(a)),118)};
}
// Rimbalzo morbido sulla parete: oltre il bordo la traiettoria torna indietro
// a velocità ridotta, sempre meno quanto più l'urto è profondo.
inline float softWall(float p,float low,float high){
    const float over=p<low?low-p:p>high?p-high:0;
    if(over<=0)return p;
    const float back=.45f*over/(1+over*(1/45.f));
    return p<low?low+back:high-back;
}
// Angolo di un vettore in radianti, senza libm. Errore sotto un centesimo di radiante.
inline float angleOf(float x,float y){
    const float ax=x<0?-x:x, ay=y<0?-y:y, big=ax>ay?ax:ay;
    if(big<=0)return 0;
    const float a=(ax<ay?ax:ay)/big, s=a*a;
    float r=((-.0464964749f*s+.15931422f)*s-.327622764f)*s*a+a;
    if(ay>ax)r=Tau/4-r;
    if(x<0)r=Tau/2-r;
    return y<0?-r:r;
}
inline float wrapAngle(float a){return a>Tau/2?a-Tau:a< -Tau/2?a+Tau:a;}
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
// Posizioni locali. Ogni individuo conserva gli stessi semi durante l'intera scena.
// Tutto ciò che nella nube dipende solo dal tempo: una volta per fotogramma.
struct CloudFrame {
    float t,breathe,x,y,cs[3],sn[3];
    explicit CloudFrame(float time):t(time),breathe(1+.09f*wave(Tau*time/1.5f)),
        x(16*wave(.27f*time)),y(10*wave(.31f*time+.8f)){
        for(int k=0;k<3;++k){
            const float heading=.18f*t+2.1f*k;
            cs[k]=wave(heading+Tau/4);sn[k]=wave(heading);
        }
    }
};
inline Point cloud(int i,const CloudFrame &f){
    const float a=Tau*unit(i,2), r=unit(i,8), layer=i%5<3?1.30f:1.f;
    float x=82*r*layer*wave(a+Tau/4), y=68*r*layer*wave(a);
    for(int k=0;k<3;++k){
        const float flow=12*wave(.024f*x+.033f*y+.7f*f.t+1.9f*k);
        x+=flow*f.cs[k];y+=flow*f.sn[k];
    }
    return {x*f.breathe+f.x,y*f.breathe+f.y};
}
inline Point massCenter(int group,float t){
    return {folded(73*group+t*(54+7*group),159),folded(48*group-t*(41+9*group),119)};
}
inline Point jelly(int i,float t){
    const float angle=Tau*unit(i,3), radiusField=unit(i,4);
    const float r=radiusField*(2-radiusField);
    const float bend=angle+.21f*wave(2*angle+.51f*t)+.16f*wave(3*angle-.37f*t);
    const Point field={195*r*wave(bend+Tau/4),150*r*wave(bend)};
    const float dist=bounded((field.x*field.x+field.y*field.y)*(1/26300.f));
    const float u=bounded((t-.36f*dist)/(1.64f-.36f*dist));
    const float radial=Tau*unit(i,16);
    const float radius=112*unit(i,13)*(1+.07f*wave(5*radial+.8f*t));
    const Point dome={radius*wave(radial+Tau/4),radius*wave(radial)};
    const Point opening=between(dome,field,ease((u-.23f)*(1/.35f)));
    const float over=.60f+.50f*unit(i,6);
    const float launch=(1+over)*ease(u*(1/.66f))-over*ease((u-.66f)*(1/.34f));
    const Point entry={opening.x*launch,opening.y*launch};
    if(t<1.6f)return entry;
    const int group=i%3, role=i%5;
    const float lag=role<2?0:.35f+.45f*unit(i,10);
    const Point hub=massCenter(group,t-lag);
    const float edge=bounded((hub.x*hub.x/25281.f-.62f)/.38f)+bounded((hub.y*hub.y/14161.f-.62f)/.38f);
    Point dest=field;
    if(role<2){
        const float swirl=bend+.7f*t+1.6f*r+.4f*wave(t+group);
        const float reach=(22+57*edge)*r*(1+.27f*wave(3*swirl-.61f*t));
        dest={hub.x+reach*wave(swirl+Tau/4),hub.y+reach*wave(swirl)};
    }else if(role<4){
        dest={field.x*.85f+.35f*hub.x,field.y*.85f+.35f*hub.y};
    }
    const float beats=(t-2.2f-.19f*dist)*.75f;
    if(beats>0){
        const float f=beats-int(beats);
        const float pulse=-.16f*ease(f/.12f)+.60f*ease((f-.12f)/.11f)-.44f*ease((f-.23f)/.67f);
        const float weight=(role<2?1.f:role<4?.52f:.09f)*(int(beats)%4==3?1.4f:1.f);
        dest.x*=1+pulse*weight;dest.y*=1+pulse*weight;
    }
    dest.x+=2*wave(11*t+i);dest.y+=2*wave(13*t+i*.7f);
    return between(entry,dest,ease((t-2)/.48f));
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
// Urti ogni quattro secondi. Solo alcuni sono fatali, distribuiti
// lungo l'ora di malattia, fino alla scomparsa dell'ultimo individuo.
inline float impactTime(int i,int count){
    const int last=(creature_lab::illnessDurationMs/1000-5)/4;
    return 2.f+4.f*(count<=1?last:i*last/(count-1));
}
struct Collision {
    float x,y,z,spread,contact;
    bool front;
};
inline Collision collision(float t){
    const int turn=int(t*.25f);
    const float age=t-4*turn-2;
    const bool front=turn%2==0;
    const float side=turn%4==1?1.f:-1.f;
    // La rincorsa accelera fino all'urto, poi la velocità cambia segno.
    const float duration=.22f+.07f*unit(turn,14);
    const float u=bounded(1+age/duration);
    const float wind=ease((age+1.12f)/.72f)*(1-u*u);
    const float exit=bounded((age-.035f)/.38f);
    const float hit=u*u*(1-exit)*(1-exit);
    const float rebound=ease((age-.08f)/.27f)*(1-ease((age-.35f)/.48f))
                       -.24f*ease((age-.5f)/.25f)*(1-ease((age-.75f)/.39f));
    const float contact=ease((age+.06f)/.06f)*(1-ease((age-.025f)/.16f));
    const float x=26*wave(t*1.73f), y=22*wave(t*2.19f);
    // Sull'asse Z la massa prima si ritrae, poi si schiaccia sul vetro.
    return {front?x*(1-hit):x*(1-hit)+side*(144*hit-46*wind-49*rebound),
            y*(1-.82f*hit)+17*wave(t*.91f)*hit,
            -.36f-.85f*wind+(front?1.57f:.36f)*hit-.61f*rebound,
            1-.34f*wind+(front?.52f:.04f)*contact,contact,front};
}
inline Point ailingFlock(int i,float t,const Collision &c,float &z){
    const float a=i*2.39996f+.44f*t+.24f*wave(t*3+i);
    const float r=6+34*unit(i,12);
    const float x=r*wave(a)+4*wave(39*t+i), y=r*wave(a+Tau/4)+4*wave(35*t+i*3);
    z=c.z+.24f*wave(a+t)*(1-c.contact);
    return {c.x+c.spread*x*(c.front?1:1-.45f*c.contact),
            c.y+c.spread*y*(c.front?.8f:1+.64f*c.contact)};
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
