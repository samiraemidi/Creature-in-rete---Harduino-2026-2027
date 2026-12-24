// Solo trasporto e orologio di TestSincronia.ino. Nessuna dipendenza dal display o dal suono.
#pragma once
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>


namespace unisono {
constexpr uint8_t channel=1, broadcast[]={255,255,255,255,255,255};
constexpr uint32_t syncPeriod=2000, election=6000, minimumLeft=2000;
struct __attribute__((packed)) Header {uint16_t magic; uint8_t version,type,species,id; uint16_t seq;};
struct __attribute__((packed)) Announcement {Header h; uint8_t state,needs[5],flags,generation; uint16_t session;};
struct __attribute__((packed)) Sync {Header h; uint16_t session; uint8_t origin,hop,bpm,grid,scale,tonic; uint32_t elapsed; uint16_t seconds;};
struct __attribute__((packed)) End {Header h; uint16_t session; uint8_t reason,reserved;};
static_assert(sizeof(Announcement)==18 && sizeof(Sync)==22 && sizeof(End)==12,"Protocollo TestSincronia v1");

struct Packet {uint8_t data[22]; uint8_t size; uint32_t arrival;};
static QueueHandle_t inbox=nullptr;
static void receive(const esp_now_recv_info_t*,const uint8_t *bytes,int n){
  const uint32_t arrival=millis();
  if(n!=sizeof(Sync)&&n!=sizeof(Announcement)&&n!=sizeof(End))return;
  Header h;memcpy(&h,bytes,sizeof(h));
  if(h.magic!=0xc7ea||h.version!=1||!h.id)return;
  Packet p{};p.arrival=arrival;p.size=n;memcpy(p.data,bytes,n);
  xQueueSend(inbox,&p,0);
}

struct Link {
  bool ready=false,leader=false,forward=false,requested=false;
  // Estensione ANNUNCIO per distinguere disponibilità e inizio effettivo.
  // SYNC e FINE conservano i formati del test del docente.
  static constexpr uint8_t capable=0x80,accept=0x40,offer=0x20;
  bool pendingReply=false,joined=false,answered=false,legacyProbe=false;
  uint32_t lastOffer=0;
  uint8_t id=0,origin=0;
  uint16_t session=0,closed=0,seq=0;
  uint32_t start=0,duration=0,lastSync=0,lastSend=0,lastAnnounce=0,relayAt=0,lastAdjust=0;
  int32_t adjustment=0;
  Sync relay{};
  struct Peer {uint32_t lastSeen=0,announced=0;uint16_t seq=0,session=0;bool seen=false;};
  Peer peers[256]{};
  Header header(uint8_t type){return {0xc7ea,1,type,0,id,++seq};}
  template<typename T> void send(const T& p){esp_now_send(broadcast,reinterpret_cast<const uint8_t*>(&p),sizeof(p));}
  bool begin(){
    if(ready)return true;
    if(!inbox)inbox=xQueueCreate(16,sizeof(Packet));
    if(!inbox||!WiFi.mode(WIFI_STA))return false;
    WiFi.disconnect();
    uint8_t mac[6];
    if(esp_wifi_set_channel(channel,WIFI_SECOND_CHAN_NONE)!=ESP_OK||
       esp_wifi_get_mac(WIFI_IF_STA,mac)!=ESP_OK||esp_now_init()!=ESP_OK)return false;
    id=mac[5]%250+1;
    esp_now_peer_info_t peer{};memcpy(peer.peer_addr,broadcast,6);peer.ifidx=WIFI_IF_STA;peer.channel=channel;
    ready=esp_now_add_peer(&peer)==ESP_OK&&esp_now_register_recv_cb(receive)==ESP_OK;
    if(!ready)esp_now_deinit();
    return ready;
  }
  void clear(){if(session)closed=session;session=0;leader=forward=requested=false;pendingReply=joined=answered=legacyProbe=false;adjustment=0;}
  void stop(){
    if(ready){esp_now_unregister_recv_cb();esp_now_deinit();ready=false;}
    clear();if(inbox)xQueueReset(inbox);
  }
  uint32_t age(uint32_t now) const {return now-start;}
  void announceSync(uint32_t now){
    Sync s{header(3),session,id,0,90,4,0,60,age(now),uint16_t(duration/1000)};
    send(s);lastSend=now;
  }
  void open(uint32_t now,uint32_t length,bool waitForPeer=false){
    pendingReply=waitForPeer;answered=false;joined=!waitForPeer;
    do{session=1+esp_random()%65535;}while(session==closed);
    origin=id;leader=true;start=now;duration=length;adjustment=0;
    legacyProbe=false;
    if(waitForPeer)ask(now);else announceSync(now);
    Serial.printf("Unisono: invito inviato, sessione %u, %lu ms.\n",session,(unsigned long)duration);
  }
  void sync(const Sync& s,uint32_t arrival,uint32_t now,bool eligible){
    const uint32_t length=1000u*s.seconds, delayMs=(int32_t(now-arrival)>0?now-arrival:0)+2;
    if(!s.session||s.session==closed||!s.origin||s.h.id!=s.origin||s.hop>2||
       s.elapsed>=length||delayMs>=length-s.elapsed)return;
    const uint32_t elapsed=s.elapsed+delayMs;
    const bool replacing=s.session!=session;
    if(!session&&(!eligible||length-elapsed<minimumLeft))return;
    if(session&&(replacing||leader)&&s.origin>=origin)return;
    if(session&&!replacing&&s.origin!=origin&&now-lastSync<election&&s.origin>origin)return;
    const uint32_t estimate=now-elapsed;
    if(replacing||leader){
      if(session&&replacing)closed=session;
      if(pendingReply&&s.origin!=id){pendingReply=false;answered=true;}
      forward=false;start=estimate;adjustment=0;lastAdjust=now;
      Serial.printf("Unisono: seguo sessione %u, origine %u.\n",s.session,s.origin);
    }else{
      adjustment=int32_t(estimate-start);
      if(adjustment>150||adjustment< -150){start=estimate;adjustment=0;}
    }
    leader=false;session=s.session;origin=s.origin;duration=length;lastSync=now;
    if(s.hop<2){relay=s;++relay.hop;relayAt=now+50+esp_random()%251;forward=true;}
  }
  void ask(uint32_t now){
    Announcement a{};a.h=header(1);a.flags=capable|offer;a.session=session;
    send(a);lastOffer=now;
  }
  void announce(uint32_t now){
    Announcement a{};a.h=header(1);a.flags=capable|(joined?1:0);a.session=joined?session:0;
    send(a);lastAnnounce=now;
  }
  void confirm(uint32_t now){
    if(pendingReply&&!legacyProbe){start=now;announceSync(now);}
    joined=true;pendingReply=false;
    announce(now);
  }
  void poll(uint32_t now,bool eligible){
    if(!ready)return;
    Packet p;
    for(int k=0;k<16&&xQueueReceive(inbox,&p,0);++k){
      Header h;memcpy(&h,p.data,sizeof(h));if(h.id==id)continue;
      auto &sender=peers[h.id];
      if(sender.seen&&now-sender.lastSeen<10000&&int16_t(h.seq-sender.seq)<=0)continue;
      sender.seen=true;sender.seq=h.seq;sender.lastSeen=now;
      if(h.type==1&&p.size==sizeof(Announcement)){
        Announcement a;memcpy(&a,p.data,sizeof(a));
        if((a.flags&capable)&&(a.flags&offer)){
          if(eligible&&a.session&&(!session||(pendingReply&&h.id<id))){
            Announcement reply{};reply.h=header(1);reply.flags=capable|accept;
            reply.state=h.id;reply.session=a.session;send(reply);
          }
          continue;
        }
        if((a.flags&capable)&&(a.flags&accept)){
          if(pendingReply&&a.state==id&&a.session==session){
            answered=true;
            if(!legacyProbe)start=now;
          }
          continue;
        }
        sender.session=(a.flags&1)?a.session:0;sender.announced=now;
        if(pendingReply&&a.session==session&&(a.flags&1))answered=true;
        // TestSincronia v1 risponde solo dopo un SYNC, con il suo ANNUNCIO attivo.
        if(pendingReply&&!legacyProbe&&!(a.flags&capable)&&!a.session){
          legacyProbe=true;start=now;announceSync(now);
        }
      }else if(h.type==3&&p.size==sizeof(Sync)){
        Sync s;memcpy(&s,p.data,sizeof(s));sync(s,p.arrival,now,eligible);
      }else if(h.type==5&&p.size==sizeof(End)){
        End e;memcpy(&e,p.data,sizeof(e));
        if(session&&e.session==session&&h.id==origin){send(e);start=now-duration;forward=false;break;}
      }
    }
    if(now-lastAnnounce>=1000)announce(now);
    if(!session||age(now)>=duration)return;
    if(!leader&&now-lastAdjust>=100){
      const int limit=int((now-lastAdjust)/100);lastAdjust=now;
      const int step=constrain(adjustment,-limit,limit);start+=step;adjustment-=step;
    }
    if(!leader&&now-lastSync>election){
      bool lowest=true;
      for(int i=1;i<id;++i)if(peers[i].session==session&&now-peers[i].announced<election){lowest=false;break;}
      if(lowest){leader=true;origin=id;forward=false;adjustment=0;lastSend=now-syncPeriod;}
    }
    if(pendingReply&&!answered&&now-lastOffer>=350)ask(now);
    if(leader&&(!pendingReply||legacyProbe)&&now-lastSend>=syncPeriod)announceSync(now);
    if(forward&&int32_t(now-relayAt)>=0){relay.elapsed=age(now);send(relay);forward=false;}
  }
  void finish(){
    if(leader){End e{header(5),session,1,0};for(int i=0;i<3;i++)send(e);}
    Serial.printf("Unisono: fine sessione %u.\n",session);clear();
  }
};
}
