#pragma once
#include "creature.h"

namespace lab {
struct DeviceSettings {
  int volume=75, brightness=100;
  bool airplane=false, light=false;
  unsigned packed() const {
    return volume | (brightness<<8) | (unsigned(airplane)<<16) | (unsigned(light)<<17);
  }
  void load(unsigned value){
    volume=limited(value&255);brightness=limited((value>>8)&255);
    airplane=value&(1u<<16);light=value&(1u<<17);
  }
  static int limited(int v){return v<0?0:v>100?100:v;}
  int backlight() const {return 18+(237*brightness+50)/100;}
};

struct PanelPalette {
  uint16_t sheet,tile,ink,muted,track;
  static uint16_t rgb(int r,int g,int b){return ((r>>3)<<11)|((g>>2)<<5)|(b>>3);}
  static uint16_t gray(int v){return rgb(v,v,v);}
  static PanelPalette forTheme(bool light){
    return light?PanelPalette{gray(215),gray(245),gray(18),gray(62),gray(185)}
                :PanelPalette{gray(38),gray(58),gray(255),gray(206),gray(91)};
  }
  static uint16_t vital(int value,bool light){
    const int level=(255*value+50)/100;
    return light?rgb(255-level,0,0):rgb(255,level,level);
  }
  // Il raster della specie usa nero come fondo e luminosità come copertura.
  // Sul fondo carta il pigmento neutro diventa nero. Le tinte mantengono la loro dominante.
  static uint16_t paper(uint16_t pixel){
    if(!pixel)return 0xffff;
    int r=pixel>>11,g=(pixel>>5)&63,b=pixel&31;
    r=(r<<3)|(r>>2);g=(g<<2)|(g>>4);b=(b<<3)|(b>>2);
    const int hi=r>g?(r>b?r:b):(g>b?g:b);
    const int lo=r<g?(r<b?r:b):(g<b?g:b);
    const int background=255-hi;
    return rgb(background+r-lo,background+g-lo,background+b-lo);
  }
};

// Raster minimo condiviso, in coordinate del pannello. Il clipping avviene sul display.
struct PanelCanvas {
  uint16_t *pixels;
  int offset;
  void row(int x,int y,int w,uint16_t ink){
    y+=offset;if(y<0||y>=height||w<=0)return;
    const int end=x+w<width?x+w:width;
    for(int i=x<0?0:x;i<end;++i)pixels[y*width+i]=ink;
  }
  void box(int x,int y,int w,int h,int radius,uint16_t ink){
    if(radius>w/2)radius=w/2;
    if(radius>h/2)radius=h/2;
    for(int j=0;j<h;++j){
      int d=radius-j-1;if(j>=h-radius)d=j-(h-radius);
      int inset=0;
      while(d>0&&(radius-inset)*(radius-inset)+d*d>radius*radius)++inset;
      row(x+inset,y+j,w-2*inset,ink);
    }
  }
  void line(int x,int y,int u,int v,uint16_t ink){
    int dx=u>x?u-x:x-u,dy=v>y?v-y:y-v,sx=x<u?1:-1,sy=y<v?1:-1,err=dx-dy;
    for(;;){row(x,y,1,ink);if(x==u&&y==v)break;int e=2*err;
      if(e>-dy){err-=dy;x+=sx;}if(e<dx){err+=dx;y+=sy;}}
  }
  void text(int x,int y,const char *s,uint16_t ink,int scale=1){
    static constexpr uint8_t glyph[][5]={
      {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},{24,20,18,127,16},
      {39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54},{6,73,73,41,30},
      {126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},
      {127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},
      {127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},
      {127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},
      {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},{7,8,112,8,7},{97,81,73,69,67}};
    for(;*s;++s,x+=6*scale){
      int k=*s>='0'&&*s<='9'?*s-'0':*s>='A'&&*s<='Z'?10+*s-'A':-1;
      if(k<0)continue;
      for(int i=0;i<5;++i)for(int j=0;j<7;++j)if(glyph[k][i]&(1<<j))
        for(int n=0;n<scale;++n)row(x+i*scale,y+j*scale+n,scale,ink);
    }
  }
  void number(int right,int y,int value,uint16_t ink,int scale=1){
    char digits[4];int i=3;digits[3]=0;
    do{digits[--i]='0'+value%10;value/=10;}while(value&&i);
    text(right-(3-i)*6*scale,y,digits+i,ink,scale);
  }
};

struct DeviceStatus {
  // -1 indica un dato indisponibile. Zero tacche indica Wi-Fi scollegato.
  int percent=-1, bars=-1;
  bool charging=false, absent=false;
  static int signalBars(int dbm){
    return dbm>=-55?4:dbm>=-67?3:dbm>=-78?2:1;
  }
  void draw(PanelCanvas &g,const PanelPalette &p,bool airplane,bool light) const {
    for(int i=0;i<4;++i){
      const int h=3+3*i;
      g.box(13+5*i,20-h,3,h,1,!airplane&&bars>i?p.ink:p.track);
    }
    const char *network=airplane?"AEREO":bars<0?"WIFI N D":bars==0?"WIFI OFFLINE":"WIFI";
    g.text(38,11,network,p.muted);
    const bool low=percent>=0&&percent<=20;
    const auto ink=charging?PanelPalette::rgb(light?0:80,light?102:220,light?62:147)
                           :low?PanelPalette::rgb(light?165:255,light?23:104,light?36:108):p.ink;
    const char *label=absent?"SENZA BATTERIA":charging?"IN CARICA":low?"SCARICA":percent<0?"BATTERIA N D":"";
    g.text(151,11,label,ink);
    if(percent>=0){
      g.number(262,11,percent,ink);
      g.row(264,11,2,ink);g.line(268,11,264,17,ink);g.row(268,17,2,ink);
    }
    g.box(278,8,27,13,3,ink);g.box(280,10,23,9,2,p.sheet);g.box(306,12,2,5,1,ink);
    if(percent>0)g.box(281,11,(21*percent+50)/100,7,1,ink);
    if(charging){
      g.line(230,8,225,15,ink);g.row(225,15,6,ink);g.line(230,15,226,21,ink);
    }else if(percent<0)g.row(287,14,9,p.muted);
  }
};

struct ControlCenter {
  DeviceSettings settings;
  DeviceStatus status;
  enum Touch { free, opening, closing, volume, brightness, flight, day, blocked, browse, adjust, edit, pick, save, resetButton };
  Touch touch=free;
  int previewValue=-1,commitRow=-1,commitValue=0;
  static int barValue(int x){return DeviceSettings::limited(((x-130)*100+42)/84);}
  int page=0, key=-1, delta=0, pendingState=-1;
  bool saveEnabled=true, hasSD=false, saveError=false, demo=true;
  uint32_t repeatAt=0;
  static int option(int x,int y){
    if(x<10||x>=310||y<28||y>=208)return -1;
    return (y-28)/36*2+(x>=160);
  }
  static int editKey(int x,int y){
    if(y<28||y>=184||x<10||x>=310||(x>53&&x<267))return -1;
    return 2*((y-28)/39)+(x>=267);
  }
  bool resetRequested=false,resetStorage=false;
  static bool onReset(int x,int y){return (x-160)*(x-160)+(y-105)*(y-105)<=55*55;}
  void apply(Creature &c){
    if(resetRequested){
      resetRequested=false;resetStorage=!demo;
      pendingState=commitRow=-1;delta=0;
      c.reset(c.now);
      c.core.reset(c.now,1);
      return;
    }
    if(delta||commitRow>=0){
      const int id=commitRow>=0?commitRow:key/2;
      float &v=id==0?c.food:id==1?c.energy:id==2?c.mood:c.social;
      c.changeNeed(id,v,commitRow>=0?commitValue-int(v):delta,Creature::manual);
      commitRow=-1;
      if(!id&&c.food>creature_lab::sickFood&&c.core.state()==creature_lab::State::Malato){
        c.input.forzaStato=true;
        c.input.statoForzato=creature_lab::State::Sveglio;
      }
      delta=0;
    }
    if(pendingState>=0){
      static constexpr int order[]={9,0,1,2,3,4,5,6,7,8};
      c.forceState(creature_lab::State(order[pendingState]));
      c.localTest=true;
      pendingState=-1;
    }
  }
  float shown=0,flightMix=0,dayMix=0,velocity=0;
  bool open=false;
  uint32_t previous=0,sampleTime=0;
  int startX=0,startY=0,lastY=0;
  float startShown=0;
  static constexpr int topEdge=14,bottomEdge=212,left=12,right=150;
  bool captures() const{return touch!=free;}
  bool moving() const{return shown!=(open?1.f:0.f)||touch==opening||touch==closing;}
  float barLength[4]={};
  bool barReady=false;
  void tick(uint32_t now,const Creature &c){
    const float dt=float(now-previous);previous=now;
    if(touch==edit&&int32_t(now-repeatAt)>=0){delta=key%2?1:-1;repeatAt=now+85;}
    const float k=smoothing(dt,65);
    auto approach=[k](float &v,bool on){float end=on?1.f:0.f;v+=(end-v)*k;if(v<.002f)v=0;if(v>.998f)v=1;};
    if(touch!=opening&&touch!=closing)approach(shown,open);
    const float values[]={c.food,c.mood,c.energy,c.social};
    for(int i=0;i<4;++i){
      if(!barReady||values[i]<=0||shown==0)barLength[i]=values[i];
      else barLength[i]+=(values[i]-barLength[i])*smoothing(dt,100);
    }
    barReady=true;
    approach(flightMix,settings.airplane);approach(dayMix,settings.light);
  }
  static Touch control(int x,int y){
    if(x<left||x>right)return blocked;
    if(y>=30&&y<68)return flight;
    if(y>=73&&y<111)return day;
    if(y>=116&&y<159)return volume;
    if(y>=164&&y<207)return brightness;
    return blocked;
  }
  void slide(int x){
    int value=DeviceSettings::limited((x-23)*100/116);
    if(touch==volume)settings.volume=value;
    if(touch==brightness)settings.brightness=value;
  }
  bool down(int x,int y,uint32_t now){
    if(!open&&shown==0&&y>=topEdge)return false;
    startX=x;startY=lastY=y;sampleTime=now;startShown=shown;velocity=0;
    key=-1;
    if(!open&&y<topEdge){touch=opening;page=0;}
    else if(open&&y>=bottomEdge)touch=closing;
    else if(open&&shown>.98f){
      if(page==1){
        key=editKey(x,y);repeatAt=now+400;
        if(x>=122&&x<=222&&y>=28&&y<184&&(y-28)%39<21){
          touch=adjust;key=(y-28)/39;previewValue=barValue(x);
        }else touch=key>=0?edit:y>=184&&y<211&&!demo&&hasSD?save:browse;
      }else if(page==2){key=option(x,y);touch=key>=0?pick:browse;}
      else if(page==3)touch=onReset(x,y)?resetButton:browse;
      else {touch=control(x,y);if(touch==blocked)touch=browse;}
    }
    else touch=blocked;
    // Il primo contatto regola il cursore solo sulla barra (x>=23): un tocco sull'icona
    // dell'altoparlante portava il volume a 0 e lo salvava, spegnendo lo speaker al riavvio.
    if(x>=23&&y>=(touch==volume?134:182))slide(x);
    return true;
  }
  void move(int x,int y,uint32_t now){
    if(touch==adjust){previewValue=barValue(x);return;}
    const int travel=x-startX,vertical=y-startY;
    if(open&&shown>.98f&&touch!=opening&&
       !(page==0&&((touch==volume&&startY>=134)||(touch==brightness&&startY>=182)))&&
       (travel>15||travel< -15)&&travel*travel>vertical*vertical*2)touch=browse;
    if(touch==resetButton&&(!onReset(x,y)||vertical>15||vertical< -15))touch=browse;
    if(touch==edit){
      if(editKey(x,y)!=key)touch=browse;

    }else if(touch==opening||touch==closing){
      const int dy=y-startY,dx=x-startX;
      if((dx>0?dx:-dx)>14&&(dx>0?dx:-dx)>2*(dy>0?dy:-dy)){touch=blocked;return;}
      if(now!=sampleTime&&lastY!=y){velocity=float(y-lastY)/(now-sampleTime);sampleTime=now;lastY=y;}
      shown=Creature::clamp(startShown+float(dy)/height,0,1);
    }else if((touch==volume&&startY>=134)||(touch==brightness&&startY>=182))slide(x);
    else if((touch==day||touch==flight)&&control(x,y)!=touch)touch=browse;
  }
  void up(int x,int y,uint32_t now,bool cancel=false){
    if(!cancel)move(x,y,now);
    if(touch==adjust){
      if(!cancel){commitRow=key;commitValue=previewValue;}
      touch=free;previewValue=-1;return;
    }
    if(!cancel&&(touch==opening||touch==closing)){
      int dir=touch==opening?1:-1;
      const int travel=(y-startY)*dir;
      if(travel>=75||(travel>=25&&now-sampleTime<110&&velocity*dir>.48f))open=dir==1;
    }else if(!cancel&&touch==flight)settings.airplane=!settings.airplane;
    else if(!cancel&&touch==day)settings.light=!settings.light;
    else if(!cancel&&touch==browse){
      if(x-startX< -36&&page<3)++page;
      else if(x-startX>36&&page>0)--page;
    }else if(!cancel&&touch==edit&&repeatAt==sampleTime+400)delta=key%2?1:-1;
    else if(!cancel&&touch==save&&y>=184&&y<211)saveEnabled=!saveEnabled;
    else if(!cancel&&touch==resetButton&&onReset(x,y)&&
            (x-startX)*(x-startX)+(y-startY)*(y-startY)<225){
      resetRequested=true;open=false;
    }
    else if(!cancel&&touch==pick&&key==option(x,y)){
      // Nascita apre soltanto l'avviso. RESET richiede un nuovo contatto.
      if(key==0)page=3;
      else {pendingState=key;open=false;}
    }
    touch=free;
  }
  void technical(PanelCanvas &g,const PanelPalette &p,const Creature &c) const {
    using creature_lab::State;
    const auto st=c.core.state();
    const bool sleep=st==State::Dorme,meal=c.eatingAtFinger;
    int v[]={int(c.food),int(c.energy),int(c.mood),int(c.social)};
    if(touch==adjust)v[key]=previewValue;
    const char* labels[]={"NUTRIMENTO","ENERGIA","UMORE","SOCIALITA"};
    const char* rate[]={meal?"1 OGNI SEC":"1 OGNI 60 S",sleep?"1 OGNI 10 S":"1 OGNI 60 S","1 OGNI 20 S","1 OGNI 4 GIORNI"};
    const uint32_t period[]={meal?1000u:60000u,sleep?10000u:60000u,Creature::moodPeriodMs,345600000};
    const uint32_t elapsed[]={meal?c.mealClock:c.foodClock,c.energyClock,c.boredomClock,c.solitudeClock};
    const bool pause[]={sleep,!(sleep||Creature::freeFlight(st)||st==State::GiocoFisico||st==State::Storm),
                        sleep||st==State::GiocoFisico||st==State::Storm,false};
    for(int i=0;i<4;i++){
      const int y=28+39*i;
      g.box(11,y,298,36,9,p.tile);
      for(int j=0;j<2;j++){
        const int x=j?272:15;
        g.box(x,y+3,33,30,7,touch==edit&&key==i*2+j?p.muted:p.track);
        g.box(x+10,y+17,13,2,1,p.ink);
        if(j)g.box(x+15,y+12,2,12,1,p.ink);
      }
      g.text(58,y+6,labels[i],p.ink);
      g.number(262,y+5,v[i],PanelPalette::vital(v[i],settings.light),2);
      g.box(130,y+6,85,7,3,p.track);g.box(130,y+6,85*v[i]/100,7,3,p.ink);
      g.box(125+(84*v[i]+50)/100,y+4,11,11,5,p.ink);
      g.row(58,y+25,5,p.muted);
      if((i==0&&meal)||(i==1&&sleep))g.line(60,y+23,60,y+27,p.muted);
      g.text(65,y+22,rate[i],p.muted);
      if(!c.hasHatched()||pause[i]||(i==0&&st==State::Malato&&v[i]<=1&&!meal))g.text(213,y+22,"IN PAUSA",p.muted);
      else {
        unsigned left=(period[i]-elapsed[i]%period[i]+999)/1000;
        g.text(172,y+22,"FRA",p.muted);
        if(i==3){
          g.number(207,y+22,left/3600,p.muted);g.text(208,y+22,"H",p.muted);
          g.number(228,y+22,left/60%60,p.muted);g.text(229,y+22,"M",p.muted);
          g.number(249,y+22,left%60,p.muted);g.text(250,y+22,"S",p.muted);
        }else {g.number(245,y+22,left,p.muted);g.text(249,y+22,"S",p.muted);}
      }
    }
    g.box(11,185,298,24,7,p.tile);
    g.text(21,194,"MEMORIA MICROSD",p.ink);
    g.text(176,194,demo?"SOLO SU CORES3":!hasSD?"SD ASSENTE":saveError?"ERRORE SD":saveEnabled?"ATTIVA":"DISATTIVA",p.ink);
    if(!demo&&hasSD){
      g.box(266,189,34,16,8,p.track);
      g.box(saveEnabled?286:268,191,12,12,6,p.ink);
    }
  }
  void states(PanelCanvas &g,const PanelPalette &p,const Creature &c) const {
    const char* name[]={"NASCITA","SVEGLIO","GIOCO FISICO","STORM","DORME","ANNOIATO","SPAVENTATO","MALATO","MORTO","UNISONO"};
    const int id[]={9,0,1,2,3,4,5,6,7,8};
    for(int i=0;i<10;i++){
      int x=11+151*(i%2),y=28+36*(i/2);
      if(i==0){
        const auto red=touch==pick&&key==0?PanelPalette::rgb(146,12,23):PanelPalette::rgb(201,22,38);
        g.box(x,y,146,32,8,red);
        g.box(x+12,y+9,3,9,1,65535);
        g.box(x+12,y+20,3,3,1,65535);
        g.text(x+24,y+13,name[i],65535);
        g.line(x+129,y+12,x+133,y+16,65535);
        g.line(x+133,y+16,x+129,y+20,65535);
        continue;
      }
      bool selected=id[i]==int(c.core.state());
      g.box(x,y,146,32,8,selected?p.ink:touch==pick&&key==i?p.track:p.tile);
      g.box(x+10,y+13,6,6,3,selected?p.sheet:p.track);
      g.text(x+24,y+13,name[i],selected?p.sheet:p.ink);
    }
  }
  void draw(uint16_t *pixels,const Creature& c) const {
    const int visible=int(height*shown+.5f);
    if(settings.light)for(int i=visible*width;i<pixelCount;++i)pixels[i]=PanelPalette::paper(pixels[i]);
    if(!visible){
      if(c.core.state()==creature_lab::State::Morto)return;
      PanelCanvas g{pixels,0};
      g.box(144,2,32,2,1,PanelPalette::gray(settings.light?148:88));
      return;
    }
    const auto palette=PanelPalette::forTheme(settings.light);
    PanelCanvas g{pixels,visible-height};
    g.box(0,0,width,height,0,palette.sheet);
    status.draw(g,palette,settings.airplane,settings.light);
    if(page==1)technical(g,palette,c);
    else if(page==2)states(g,palette,c);
    else if(page==3){
      const int y=touch==resetButton?110:103;
      g.box(96,44,128,128,64,palette.track);
      g.box(99,47,122,122,61,PanelPalette::gray(16));
      g.box(105,60,110,110,55,PanelPalette::rgb(104,8,15));
      g.box(105,y-55,110,110,55,PanelPalette::rgb(255,103,84));
      g.box(106,y-51,108,106,53,PanelPalette::rgb(218,23,34));
      g.text(116,y-10,"RESET",65535,3);
      g.text(109,181,"UNA NUOVA NASCITA",palette.ink);
      g.text(82,194,"CANCELLA TUTTI I PROGRESSI",palette.ink);
    }
    else {
    for(int i=0;i<2;++i){
      const int y=30+i*43;const float mix=i?dayMix:flightMix;
      const bool pressed=touch==(i?day:flight);
      g.box(left,y,138,38,10,pressed?palette.track:palette.tile);
      if(!i){g.line(21,y+18,40,y+12,palette.ink);g.line(30,y+15,24,y+9,palette.ink);
        g.line(32,y+15,30,y+24,palette.ink);g.line(22,y+17,19,y+13,palette.ink);}
      else{
        g.box(25,y+14,9,9,4,palette.ink);
        for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)
          if(dx||dy)g.line(29+dx*7,y+18+dy*7,29+dx*9,y+18+dy*9,palette.ink);
      }
      g.text(46,y+15,i?"GIORNO":"AEREO",palette.ink);
      const int shade=settings.light?170-int(125*mix):91+int(97*mix);
      g.box(111,y+10,31,18,9,PanelPalette::gray(shade));
      g.box(113+int(13*mix),y+12,14,14,7,settings.light?0xffff:0);
    }
    for(int i=0;i<2;++i){
      int y=116+48*i,v=i?settings.brightness:settings.volume;
      g.box(left,y,138,43,9,palette.tile);
      if(i){
        g.box(23,y+7,7,7,3,palette.ink);
        g.row(21,y+10,1,palette.ink);g.row(31,y+10,1,palette.ink);
        g.row(26,y+5,1,palette.ink);g.row(26,y+15,1,palette.ink);
      }else{
        g.box(22,y+9,4,4,0,palette.ink);g.line(25,y+9,29,y+6,palette.ink);
        g.line(29,y+6,29,y+15,palette.ink);g.line(29,y+15,25,y+12,palette.ink);
      }
      g.text(37,y+7,i?"LUMINOSITA":"VOLUME",palette.ink);g.number(140,y+7,v,palette.ink);
      g.box(23,y+24,117,10,5,palette.track);g.box(23,y+24,(117*v+50)/100,10,5,palette.ink);
    }
    const int vital[]={int(c.food+.5f),int(c.mood+.5f),int(c.energy+.5f),int(c.social+.5f)};
    const char* labels[]={"NUTRIMENTO","UMORE","ENERGIA","SOCIALITA"};
    g.box(161,30,147,177,12,palette.tile);
    for(int i=0;i<4;++i){
      int y=40+44*i,v=DeviceSettings::limited(vital[i]);
      uint16_t ink=PanelPalette::vital(v,settings.light);
      g.text(171,y+3,labels[i],palette.ink);g.number(299,y,v,ink,2);
      g.box(171,y+21,126,6,3,palette.track);g.box(171,y+21,int(1.26f*barLength[i]+.5f),6,3,ink);
      if(!v)g.box(270,y+4,5,5,2,ink);
    }
    }
    for(int i=0;i<4;i++)g.box(139+12*i,214,6,6,3,page==i?palette.ink:palette.track);
    if(visible<height)g.row(0,239,width,palette.track);
    g.box(133,226,54,4,2,palette.muted);
  }
};
}
