#pragma once
// Moto con memoria: il mucchio che dorme (materia che rotola, rimbalza e si ammucchia)
// e lo stormo che insegue il dito. Posizioni e velocità vere, passo di tempo fisso.
#include "fireflies.h"
#if defined(ARDUINO)
#include <esp_heap_caps.h>
#endif
namespace lab {
namespace motion {
using fireflies::Point;
using fireflies::unit;
using creature_lab::detail::wave;
using creature_lab::detail::Tau;
using creature_lab::detail::inverse;
using creature_lab::detail::root;
constexpr int most=300, cells=896;
inline float limit(float v,float a,float b){return v<a?a:v>b?b:v;}

struct Grain {float x,y,z,vx,vy,vz;}; // z: profondità in pixel, 0 = vetro
struct Bird {float x,y,vx,vy,weight;};
struct Body {float r,bounce,grip,air;};   // come rotola e rimbalza ognuno: non cambia mai
struct Ripple {int8_t x,y;uint8_t light,mix,pink;}; // fusa già calcolate, ottavi di pixel
struct Pool {
  Grain grains[most];
  Bird birds[most];
  Body bodies[most];bool made;
  uint8_t down[most];                 // 1: è a terra o sta cadendo, lo muove solo il mucchio
  Point shown[most];                  // ultima posizione disegnata, senza le fusa
  int16_t next[most],head[cells];
  Ripple ripples[most];
  uint8_t veil[most];                 // luce di ognuno al risveglio: chi era in fondo riaffiora piano
};
// Una sola copia, condivisa. Sul CoreS3 sta in PSRAM e non tocca la memoria interna.
inline Pool& pool(){
#if defined(ARDUINO)
  static Pool *memory=[]{
    void *p=heap_caps_calloc(1,sizeof(Pool),MALLOC_CAP_SPIRAM);
    return static_cast<Pool*>(p?p:calloc(1,sizeof(Pool)));
  }();
  return *memory;
#else
  static Pool memory;
  return memory;
#endif
}

// Nel sonno la gravità agisce anche in profondità: a schermo in su i pallini possono cadere
// in fondo alla stanza e sparire. Mettere false per tenerli sempre in vista.
constexpr bool sleepAbyss=true;
constexpr float sleepSurfaceS=4;           // secondi di quiete prima che riaffiorino

// IL MUCCHIO. Una scatola con pavimento, pareti, vetro davanti e fondo lontano.
struct Pile {
  static constexpr float wall=155, floor=118, deep=sleepAbyss?1150:250;
  static constexpr float gravity=900;      // px/s²
  static constexpr float fastest=520;      // px/s
  static constexpr float bounceFrom=34;    // sotto questa velocità d'urto non rimbalza
  static constexpr float stepS=.0175f;     // un passo dura al massimo così: due per immagine
  static constexpr float wakeSlope=.045f;  // quanto deve cambiare la gravità per rimetterli in moto
  static float radius(int i){return i?3.3f+1.3f*unit(i,41):8.f;}
  static float bounce(int i){return .35f+.15f*unit(i,42);}
  static float grip(int i){return .09f+.12f*unit(i,43);}   // attrito volvente
  static float air(int i){return .25f+.35f*unit(i,44);}
  static float depth(float z){return -.05f-z*(1/110.f);}         // profondità usata dalla prospettiva
  // Luce rimasta a quella profondità: 1 dove si dorme, 0 in fondo.
  static float sight(float z){return fireflies::ease((fireflies::perspective(depth(z))-.195f)*(1/.24f));}
  static float home(int i){return i?120+75*unit(i,46):90.f;} // fin dove torna chi riaffiora
  bool ready=false,still=false,rising=false;
  float risen=0,fall=0,quiet=99,seenX=0,seenY=0,seenZ=0; // fall: quanto la profondità attira, da 0 a 1
  float age=0,calm=0,restX=0,restY=0;
  float steady=0,leanX=0,leanY=0; // da quanto la gravità non cambia: più a lungo, più il mucchio si assesta
  // Posto di chi è già a terra, sparso senza ordine.
  static void lay(Grain &g,int i,uint32_t seed){
    const int salt=int(seed%65521);
    g={306*unit(i,salt)-153,floor-radius(i),i?48+105*unit(i,salt+1):6.f,0,0,0};
  }
  void disturb(){still=false;calm=0;steady=0;}
  // facing: 1 schermo verso l'alto, 0 in verticale, -1 verso il basso. called: una carezza li richiama.
  void step(float tiltX,float tiltY,float facing,bool called,float seconds,int count){
    tiltX=limit(tiltX,-1,1);tiltY=limit(tiltY,-1,1);facing=limit(facing,-1,1);
    seconds=limit(seconds,0,.1f);
    if(sleepAbyss){
      const float ax=tiltX-seenX,ay=tiltY-seenY,az=facing-seenZ;
      if(quiet>=99){seenX=tiltX;seenY=tiltY;seenZ=facing;quiet=98;} // prima posa: nessuna caduta
      else if(ax*ax+ay*ay+az*az>.012f){seenX=tiltX;seenY=tiltY;seenZ=facing;quiet=0;}
      else if(quiet<90)quiet+=seconds;
      if(called)quiet=sleepSurfaceS;
      const bool falling=quiet<sleepSurfaceS;
      if(rising||(falling&&fall<1))disturb();
      if(!falling&&fall>0&&!rising){rising=true;risen=0;}
      if(falling)rising=false;
      fall=limit(fall+(falling?seconds/.25f:-seconds/.8f),0,1);
    }
    const float slopeZ=sleepAbyss?facing*fall:-tiltY;
    const float dx=tiltX-restX,dy=slopeZ-restY;
    if(still){
      if(dx*dx+dy*dy<wakeSlope*wakeSlope)return;
      disturb();
    }
    if((tiltX-leanX)*(tiltX-leanX)+(slopeZ-leanY)*(slopeZ-leanY)>wakeSlope*wakeSlope){leanX=tiltX;leanY=slopeZ;steady=0;}
    Pool &p=pool();
    const float flat=1-tiltX*tiltX-slopeZ*slopeZ;
    const float down=flat>.0225f?root(flat):.15f;
    if(seconds<=.0005f)return;
    embody(p);
    // Passi tutti uguali. Un'immagine in ritardo non ne chiede tanti da far tardare anche la prossima.
    int steps=int(seconds/stepS)+1;
    const float dt=limit(seconds/steps,0,.025f);
    if(steps>4)steps=4;
    for(;steps>0;--steps){
      age+=dt;steady+=dt;
      const float assest=7*fireflies::ease((steady-1.3f)/2.5f);
      // Addormentandosi scendono leggeri, uno dopo l'altro, poi pesano davvero.
      const float landing=fireflies::ease((age-.15f)/1.5f);
      for(int i=0;i<count;++i){
        if(!p.down[i])continue;
        Grain &g=p.grains[i];
        const float own=landing+(1-landing)*.35f*fireflies::ease((age-.5f*unit(i,45))*(1/.3f));
        const float pull=gravity*dt*own,drag=1-dt*(p.bodies[i].air+assest+1.5f*(1-landing));
        g.vx=(g.vx+tiltX*pull)*drag;g.vy=(g.vy+down*pull)*drag;g.vz=(g.vz+slopeZ*pull)*drag;
        g.vx=limit(g.vx,-fastest,fastest);g.vy=limit(g.vy,-fastest,fastest);g.vz=limit(g.vz,-2*fastest,2*fastest);
        g.x+=g.vx*dt;g.y+=g.vy*dt;g.z+=g.vz*dt;
      }
      if(rising){
        int missing=0;risen+=dt;
        for(int i=0;i<count;++i){
          if(!p.down[i])continue;
          Grain &g=p.grains[i];
          const float far=g.z-home(i);
          if(far<10)continue;
          ++missing;
          g.vz+=(-limit(far*(.9f+.7f*unit(i,47))*(called?1.9f:1),25,called?900:420)-g.vz)*4*dt; // tornano piano, ognuno al suo passo
        }
        if(!missing||(risen>2.5f&&missing*8<count)||risen>7)rising=false; // qualcuno resta dietro gli altri
      }
      collide(p,count);
      float top=0,sum=0;
      for(int i=0;i<count;++i){
        if(!p.down[i])continue;
        Grain &g=p.grains[i];
        const float r=p.bodies[i].r,mu=p.bodies[i].grip,e=p.bodies[i].bounce;
        touch(g.y,g.vy,g.vx,g.vz,-floor+r,floor-r,mu,e);
        touch(g.x,g.vx,g.vy,g.vz,-wall+r,wall-r,mu,e);
        touch(g.z,g.vz,g.vx,g.vy,r,deep-r,mu,e);
        const float speed=g.vx*g.vx+g.vy*g.vy+g.vz*g.vz;
        if(speed<140){g.vx*=.72f;g.vy*=.72f;g.vz*=.72f;} // si ferma, non vibra
        sum+=speed;if(speed>top)top=speed;
      }
      calm=age>2.6f&&!rising&&((top<500&&sum<60*count)||(steady>4.5f&&sum<400*count))?calm+dt:0;
      if(calm>.4f){
        for(int i=0;i<count;++i)p.grains[i].vx=p.grains[i].vy=p.grains[i].vz=0;
        still=true;restX=tiltX;restY=slopeZ;return;
      }
    }
  }
  float energy(int count) const {
    const Pool &p=pool();float sum=0;
    for(int i=0;i<count;++i){const Grain &g=p.grains[i];sum+=g.vx*g.vx+g.vy*g.vy+g.vz*g.vz;}
    return sum/count;
  }
private:
  // Urto con una parete: rimbalzo in proporzione alla velocità, attrito di Coulomb lungo il bordo.
  static void touch(float &at,float &v,float &a,float &b,float low,float high,float mu,float e){
    float hit=0;
    if(at<low){at=low;hit=v<0?-v:0;v=hit>bounceFrom?e*hit:0;}
    else if(at>high){at=high;hit=v>0?v:0;v=hit>bounceFrom?-e*hit:0;}
    if(hit<=0)return;
    const float slide2=a*a+b*b;
    if(slide2<=0)return;
    const float lost=mu*hit*(hit>bounceFrom?1+e:1);
    const float keep=slide2>lost*lost?1-lost*inverse(root(slide2)):0;
    a*=keep;b*=keep;
  }
  static void embody(Pool &p){
    if(p.made)return;
    for(int i=0;i<most;++i)p.bodies[i]={radius(i),bounce(i),grip(i),air(i)};
    p.made=true;
  }
  static void collide(Pool &p,int count){
    constexpr float cell=1/10.f;
    constexpr int across=32,rows=28; // in profondità le file si ripetono: conta la distanza vera
    static_assert(across*rows<=cells);
    for(int c=0;c<across*rows;++c)p.head[c]=-1;
    // Ogni pallino guarda solo chi è già stato messo nelle nove caselle vicine.
    for(int i=0;i<count;++i){
      if(!p.down[i])continue; // chi vola non urta chi è a terra
      Grain &a=p.grains[i];
      const float ra=p.bodies[i].r;
      const int cx=int(limit((a.x+wall)*cell,0,across-1)),cz=int(a.z*cell);
      for(int z=cz+rows-1;z<=cz+rows+1;++z)for(int x=cx?cx-1:0;x<=cx+1&&x<across;++x)
        for(int j=p.head[z%rows*across+x];j>=0;j=p.next[j]){
          Grain &b=p.grains[j];
          const float ry=b.y-a.y;
          if(ry>17||ry<-17)continue;
          const float rx=b.x-a.x,rz=b.z-a.z,near=ra+p.bodies[j].r,d2=rx*rx+ry*ry+rz*rz;
          if(d2>=near*near)continue;
          const float d=d2>.01f?root(d2):.1f,one=inverse(d);
          const float nx=d2>.01f?rx*one:0,ny=d2>.01f?ry*one:1,nz=d2>.01f?rz*one:0;
          const float heavy=j==0?.12f:i==0?.88f:.5f; // il pallino guida sposta gli altri
          const float push=.55f*(near-d);
          a.x-=nx*push*(1-heavy);a.y-=ny*push*(1-heavy);a.z-=nz*push*(1-heavy);
          b.x+=nx*push*heavy;b.y+=ny*push*heavy;b.z+=nz*push*heavy;
          const float ux=b.vx-a.vx,uy=b.vy-a.vy,uz=b.vz-a.vz,along=ux*nx+uy*ny+uz*nz;
          if(along>=0)continue;
          const float impulse=-along*(along<-bounceFrom?1.25f:1.f);
          // Un po' di attrito fra vicini: il mucchio frana, non scorre come acqua.
          constexpr float rub=.12f;
          const float jx=nx*impulse-rub*(ux-along*nx),jy=ny*impulse-rub*(uy-along*ny),jz=nz*impulse-rub*(uz-along*nz);
          a.vx-=jx*(1-heavy);a.vy-=jy*(1-heavy);a.vz-=jz*(1-heavy);
          b.vx+=jx*heavy;b.vy+=jy*heavy;b.vz+=jz*heavy;
        }
      int16_t &slot=p.head[cz%rows*across+cx];
      p.next[i]=slot;slot=int16_t(i);
    }
  }
};

// LO STORMO. Il dito lascia una traccia che svanisce. Ogni pallino la insegue con un proprio
// ritardo, larghezza e prontezza; i vicini si allineano e si tengono a distanza.
struct Flock {
  static constexpr float memoryS=.52f;     // quanto è lunga la coda
  static constexpr float spacing=10;       // distanza che ogni pallino cerca di tenere
  struct Mark {int16_t x,y;uint32_t at;};
  static constexpr int marks=32,samples=12;
  Mark path[marks]{};
  int cursor=0,length=0;
  bool on=false;
  float age=0,clock=0,amount=0,centerX=160,centerY=120;
  void clear(){length=0;}
  void mark(int x,int y,uint32_t now){
    if(length){
      const Mark &l=path[(cursor+marks-1)%marks];
      if((x-l.x)*(x-l.x)+(y-l.y)*(y-l.y)<25)return;
    }
    path[cursor]={int16_t(x),int16_t(y),now};cursor=(cursor+1)%marks;
    if(length<marks)++length;
  }
  // Dov'era il dito, "back" millisecondi fa.
  Point past(uint32_t now,float back,float fx,float fy) const {
    Point newer={fx,fy};float newerAge=0;
    for(int k=1;k<=length;++k){
      const Mark &m=path[(cursor+marks-k)%marks];
      const float old=float(now-m.at);
      if(old>=back){
        const float span=old-newerAge,u=span>0?(back-newerAge)/span:0;
        return {newer.x+(m.x-newer.x)*u,newer.y+(m.y-newer.y)*u};
      }
      newer={float(m.x),float(m.y)};newerAge=old;
    }
    return newer;
  }
  // tired: quanto riposa ognuno. Chi è a terra o sta cadendo non entra nello stormo e ne esce subito.
  template<class Tired> void step(uint32_t now,float seconds,bool active,float fx,float fy,int count,Tired tired){
    seconds=limit(seconds,0,.1f);
    if(active&&!on)age=0;
    on=active;age+=seconds;clock+=seconds;
    if(!on&&amount<=0)return;
    Pool &p=pool();
    Point line[samples+1],flow[samples+1];
    if(on){
      for(int k=0;k<=samples;++k)line[k]=past(now,k*memoryS*1000/samples,fx,fy);
      for(int k=0;k<=samples;++k){
        const Point &a=line[k<samples?k:samples-1],&b=line[k<samples?k+1:samples];
        flow[k]={(a.x-b.x)*samples/memoryS,(a.y-b.y)*samples/memoryS};
      }
    }
    float total=0,sx=0,sy=0;int awake=0;
    for(int i=1;i<count;++i){
      Bird &b=p.birds[i];
      const float rest=tired(i);
      if(on){
        const float dx=p.shown[i].x-fx,dy=p.shown[i].y-fy;
        const float wait=.04f+.38f*unit(i,31)+(dx*dx+dy*dy)*(1/90000.f);
        if(age>wait&&b.weight<1&&rest<=0){
          // Parte dal punto in cui si vede, senza salti.
          b.x=p.shown[i].x;b.y=p.shown[i].y;
          if(b.weight<=0)b.vx=b.vy=0;
          b.weight=1;
        }
      }else if(b.weight>0)b.weight-=seconds*inverse(1.2f+1.7f*unit(i,32));
      if(rest>0){if(b.weight>0)b.weight-=seconds*4;}else ++awake;
      if(b.weight<0)b.weight=0;
      total+=b.weight;sx+=b.weight*b.x;sy+=b.weight*b.y;
    }
    amount=awake?limit(total/awake,0,1):0;
    if(total>.5f){centerX=sx/total;centerY=sy/total;}
    neighbours(p,count,seconds);
    if(seconds<=.0005f)return;
    int steps=int(seconds/.042f)+1;
    const float dt=seconds/steps;
    for(;steps>0;--steps){
      for(int i=1;i<count;++i){
        Bird &b=p.birds[i];
        if(b.weight<=0)continue;
        const float mine=unit(i,22),group=float(i%7);
        float ax=70*wave(clock*1.9f+i*.37f+b.y*.021f),ay=70*wave(clock*1.6f+i*.53f+b.x*.023f);
        if(on){
          // Testa fitta vicino al dito, coda rada: la densità cala col ritardo.
          const float lag=(.05f+.95f*mine*mine)*samples*(.80f+.20f*wave(clock*.8f+group*1.7f));
          const int k=int(lag);const float u=lag-k;
          const Point at=fireflies::between(line[k],line[k<samples?k+1:k],u),way=flow[k];
          const float slow=inverse(root(way.x*way.x+way.y*way.y)+1);
          const float tx=way.x*slow,ty=way.y*slow;
          // Larghezza che si apre e si richiude lungo il corpo, diversa per gruppo.
          const float open=20+13*wave(clock*1.3f+group*.9f)+1.1f*lag;
          const float side=open*(2.1f*unit(i,24)-1.05f)+27*wave(clock*1.25f+group*2.1f);
          const float ahead=17*wave(clock*.9f+i*1.3f);
          const float gx=at.x-ty*side+tx*ahead-b.x,gy=at.y+tx*side+ty*ahead-b.y;
          const float stiff=24+38*unit(i,25),damp=5.2f+3*unit(i,26);
          ax+=stiff*gx-damp*(b.vx-.55f*way.x);ay+=stiff*gy-damp*(b.vy-.55f*way.y);
        }else{ // lasciato il dito prosegue per inerzia e si scioglie
          ax-=1.15f*b.vx;ay-=1.15f*b.vy;
        }
        const float strength=ax*ax+ay*ay;
        if(strength>4.8e6f){const float cut=2190*inverse(root(strength));ax*=cut;ay*=cut;}
        b.vx+=ax*dt;b.vy+=ay*dt;
        const float top=300+190*unit(i,27),v2=b.vx*b.vx+b.vy*b.vy;
        if(v2>top*top){const float cut=top*inverse(root(v2));b.vx*=cut;b.vy*=cut;}
        b.x+=b.vx*dt;b.y+=b.vy*dt;
        if((b.x<6&&b.vx<0)||(b.x>313&&b.vx>0))b.vx*=-.35f;
        if((b.y<6&&b.vy<0)||(b.y>233&&b.vy>0))b.vy*=-.35f;
        b.x=limit(b.x,3,316);b.y=limit(b.y,3,236);
      }
    }
  }
private:
  static void neighbours(Pool &p,int count,float dt){
    constexpr float cell=1/10.f;
    constexpr int across=32,rows=24;
    for(int c=0;c<across*rows;++c)p.head[c]=-1;
    const float follow=limit(3.2f*dt,0,.2f);
    for(int i=1;i<count;++i){
      Bird &a=p.birds[i];
      if(a.weight<=0)continue;
      const int cx=int(limit(a.x*cell,0,across-1)),cy=int(limit(a.y*cell,0,rows-1));
      int seen=0,looked=0; // pochi vicini bastano, come negli stormi veri
      for(int y=cy?cy-1:0;y<=cy+1&&y<rows&&seen<6&&looked<14;++y)for(int x=cx?cx-1:0;x<=cx+1&&x<across&&seen<6&&looked<14;++x)
        for(int j=p.head[y*across+x];j>=0&&seen<6&&looked<14;j=p.next[j]){
          ++looked;
          Bird &b=p.birds[j];
          const float rx=b.x-a.x,ry=b.y-a.y,d2=rx*rx+ry*ry;
          if(d2>=196)continue;
          ++seen;
          const float dx=(b.vx-a.vx)*follow*.5f,dy=(b.vy-a.vy)*follow*.5f;
          a.vx+=dx;a.vy+=dy;b.vx-=dx;b.vy-=dy;
          if(d2<spacing*spacing){
            const float d=d2>.01f?root(d2):.1f,push=1800*dt*(1-d*(1/spacing)),one=inverse(d);
            const float nx=d2>.01f?rx*one:wave(i*2.4f),ny=d2>.01f?ry*one:wave(i*2.4f+Tau/4);
            a.vx-=nx*push;a.vy-=ny*push;b.vx+=nx*push;b.vy+=ny*push;
          }
        }
      int16_t &slot=p.head[cy*across+cx];
      p.next[i]=slot;slot=int16_t(i);
    }
  }
};
}
}
