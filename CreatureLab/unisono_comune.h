// =====================================================================
//  unisono_comune.h  ·  protocollo comune dell'UNISONO  ·  versione 2
//  Creature in rete, ISIA 2026-27
//
//  QUESTO FILE È UGUALE PER TUTTE LE SPECIE: NON SI MODIFICA.
//  Si copia così com'è nella cartella dello sketch. Se serve cambiare una
//  regola, la si cambia nell'originale e si ricopia in tutti i progetti.
//  Va incluso da UN SOLO file dello sketch (le variabili sono "static").
//
//  Deriva dallo sketch "Test Sincronia CoreS3": stessa radio, stessi
//  pacchetti (ANNUNCIO, SYNC, FINE), stesso orologio condiviso.
//
//  LE REGOLE
//   1. Ingresso senza condizioni: chi è libero e sente un SYNC entra subito.
//   2. Si entra da tutti gli stati della creatura.
//   3. 90 bpm, griglia 4. Chi apre manda 90; chi entra usa il valore del SYNC.
//   4. Una sessione dura DURATA_S secondi (60). È il limite massimo.
//   5. La chiamata non si ferma: l'origine manda SYNC ogni 2 s per tutta la
//      sessione e i partecipanti lo inoltrano. Chi arriva a metà entra al
//      passo corrente e finisce con gli altri.
//   6. Uscita personale: esci() fa uscire SOLO questa creatura. Niente FINE.
//   7. Fine alla durata: ognuno la calcola sul proprio orologio. Il FINE lo
//      manda solo l'origine, solo alla durata, come conferma.
//   8. Il primo SYNC è l'invito: nessuna stretta di mano prima.
//   9. Se l'origine esce o sparisce, dopo 6 s di silenzio prende l'orologio
//      il partecipante con l'id più basso. Stesso inizio, stessa fine.
//  10. Chi è uscita non rientra da sola in quella sessione. Rientra solo con
//      un gesto esplicito: rientra().
//  11. Riposo di 10 s dopo ogni uscita: non si entra e non si apre.
//  12. Non si apre se si sente già una sessione: si entra in quella.
//      Tra due sessioni vince l'origine con l'id più basso.
//  13. Non si entra se alla fine mancano meno di 2 s.
//  14. Accettare sempre, proporre quando si vuole: QUANDO chiamare proponi()
//      lo decide la specie. Le pause di specie valgono solo per proporre.
//
//  COME SI USA
//    #define UNISONO_SPECIE 3          // (facoltativo) codice della specie
//    #include "unisono_comune.h"
//
//    setup():  unisono::inizia();
//    loop():   unisono::aggiorna();                       // a ogni giro
//              if (unisono::attivo() && !inUnisono)  { salva lo stato, entra in UNISONO }
//              if (!unisono::attivo() && inUnisono)  { torna allo stato salvato }
//    gesti:    unisono::proponi();   // apre una sessione (o entra in quella che sente)
//              unisono::esci();      // uscita personale
//              unisono::rientra();   // rientro esplicito dopo un'uscita personale
//    tempo:    unisono::passo(), battiti(), battuta(), residuoMs(), bpm, griglia, tonica
//    debug:    unisono::rigaDebug(buf, sizeof buf);   unisono::stampaStato();
//
//  Scheda: ESP32 (M5Stack CoreS3 / Core2), core Arduino-ESP32 2.x o 3.x.
// =====================================================================
#pragma once
#include <Arduino.h>
#include <WiFi.h>        // per mettere la radio in modalità stazione
#include <esp_now.h>     // ESP-NOW: pacchetti radio senza rete Wi-Fi
#include <esp_wifi.h>    // canale e indirizzo MAC
#include <esp_timer.h>   // orologio in microsecondi a 64 bit
#include <math.h>
#include <stdarg.h>
#include <string.h>

// ---------------------------------------------------------------- scelte della specie
// Si definiscono PRIMA di includere questo file. Sono le uniche cose che cambiano.
#ifndef UNISONO_SPECIE
#define UNISONO_SPECIE 0      // codice della specie nell'intestazione (nessuno filtra per specie)
#endif
#ifndef UNISONO_ID
#define UNISONO_ID 0          // 0 = id ricavato dal MAC; 1..250 = id fissato a mano (per gli id doppi)
#endif
#ifndef UNISONO_LOG
#define UNISONO_LOG 1         // 1 = righe "# unisono ..." su seriale a ogni cambio; 0 = silenzio
#endif

namespace unisono {

// ---------------------------------------------------------------- costanti comuni
static constexpr uint8_t  CANALE            = 1;      // tutti i dispositivi sullo stesso canale
static constexpr uint16_t MAGIC             = 0xC7EA; // i pacchetti di altri sistemi si ignorano
static constexpr uint8_t  VERSIONE          = 2;      // e anche quelli di un'altra versione del protocollo
static constexpr uint8_t  BPM               = 90;     // regola 3
static constexpr uint8_t  GRIGLIA           = 4;      // passi per battito
static constexpr uint8_t  BATTITI_BATTUTA   = 4;      // una battuta = 4 battiti (2,67 s a 90 bpm)
static constexpr uint8_t  SCALA             = 0;      // pentatonica maggiore
static constexpr uint8_t  TONICA            = 60;     // do4 (nota MIDI)
static constexpr uint16_t DURATA_S          = 60;     // regola 4: secondi di una sessione (da rivedere dopo le prove)
static constexpr uint32_t RIPOSO_MS         = 10000;  // regola 11: dopo ogni uscita
static constexpr uint32_t RESIDUA_MIN_MS    = 2000;   // regola 13: se ne mancano meno non si entra
static constexpr uint32_t OGNI_SYNC_MS      = 2000;   // l'origine manda un SYNC ogni 2 s
static constexpr uint32_t OGNI_ANNUNCIO_MS  = 1000;   // "ci sono" ogni secondo (±100 ms a caso)
static constexpr uint8_t  HOP_MAX           = 2;      // un SYNC si inoltra al massimo due volte
static constexpr uint32_t RITARDO_MIN_MS    = 50, RITARDO_MAX_MS = 300;   // ritardo casuale dell'inoltro
static constexpr uint32_t OGNI_INOLTRO_MS   = 1500;   // al massimo un inoltro ogni 1,5 s
static constexpr uint32_t ELEZIONE_MS       = 6000;   // regola 9: origine muta, si elegge un'altra
static constexpr uint32_t SENTITA_MS        = 3000;   // regola 12: un SYNC più vecchio non conta come "sessione che si sente"
static constexpr uint32_t VICINO_MS         = 3000;   // un vicino è presente se ha annunciato da meno di così
static constexpr double   CORREZIONE_MAX    = 10.0;   // ms di correzione dell'orologio per secondo
static constexpr double   SALTO_MS          = 150.0;  // oltre questo scarto si salta subito
static constexpr double   LATENZA_MS        = 2.0;    // ms stimati di volo radio (uguale per tutti)
static constexpr uint32_t FINE_OGNI_MS      = 15;     // il FINE si manda tre volte, a 15 ms l'una dall'altra

// ---------------------------------------------------------------- pacchetti (Appendice B)
// packed: la struct È il pacchetto, byte per byte. little-endian, senza spazi tra i campi.
enum : uint8_t { T_ANNUNCIO = 1, T_MESSAGGIO = 2, T_SYNC = 3, T_NOTA = 4, T_FINE = 5 };
enum : uint8_t { FLAG_UNISONO = 1 };   // bit 0 del flag dell'annuncio; gli altri bit sono della specie (annFlag)

struct __attribute__((packed)) Intestazione { uint16_t magic; uint8_t versione, tipo, specie, id; uint16_t seq; };
struct __attribute__((packed)) Annuncio {
  Intestazione h; uint8_t stato, bisogni[5], flag, generazione; uint16_t sessione;
};
struct __attribute__((packed)) Sync {
  Intestazione h; uint16_t sessione; uint8_t origine, hop, bpm, griglia, scala, tonica;
  uint32_t trascorso; uint16_t durata;
};
struct __attribute__((packed)) Fine { Intestazione h; uint16_t sessione; uint8_t motivo, riservato; };
static_assert(sizeof(Intestazione) == 8 && sizeof(Annuncio) == 18 && sizeof(Sync) == 22 && sizeof(Fine) == 12, "pacchetti");

enum Ruolo : uint8_t { LIBERO, ORIGINE, PARTECIPANTE };
enum Uscita : uint8_t { USCITA_NESSUNA, USCITA_DURATA, USCITA_FINE, USCITA_PERSONALE };
static const char* const NOMI_RUOLO[]  = { "libero", "ORIGINE", "partecipante" };
static const char* const NOMI_USCITA[] = { "-", "durata", "FINE", "personale" };

// ---------------------------------------------------------------- stato (si legge, non si scrive)
static bool     radioOk = false;
static uint8_t  mioMac[6] = { 0 }, mioId = 0;       // id 1..250
static uint16_t mioSeq = 0;
static Ruolo    ruolo = LIBERO;
static uint16_t sessione = 0;                       // numero casuale scelto dall'origine
static uint16_t sessioneChiusa = 0;                 // finita: i suoi SYNC e FINE in ritardo si ignorano
static uint16_t sessioneLasciata = 0;               // lasciata con esci(): si ignora finché non si chiama rientra()
static uint8_t  origine = 0, bpm = BPM, griglia = GRIGLIA, scala = SCALA, tonica = TONICA;
static uint16_t durata = DURATA_S;                  // durata della sessione corrente, s (arriva col SYNC)
static uint32_t riposoFino = 0;
static Uscita   ultimaUscita = USCITA_NESSUNA;
static double   t0 = 0;                             // inizio della sessione nel MIO orologio, ms
static double   scarto = 0, ultimoErrore = 0;       // correzione di t0 da applicare; errore all'ultimo SYNC
static uint8_t  ultimoHop = 0;
static volatile bool idDoppio = false;              // un annuncio col mio id da un altro MAC
// contatori per il debug. "scartati" = pacchetti ESP-NOW con un altro magic o un'altra versione:
// se cresce, nella stanza c'è un dispositivo con un firmware vecchio (magicVisto e versioneVista dicono quale)
static volatile uint32_t ricevuti = 0, scartati = 0;
static volatile uint16_t magicVisto = 0;
static volatile uint8_t  versioneVista = 0;
static uint32_t inviati = 0;

// i vicini, indicizzati per id (0..255)
static uint32_t tVivo[256];        // quando ho sentito il suo ultimo annuncio (millis; 0 = mai)
static uint16_t sessVicino[256];   // in che sessione dice di essere (0 = nessuna)
static uint8_t  statoVicino[256], specieVicino[256], flagVicino[256];
static int8_t   rssiVicino[256];   // forza dell'ultimo annuncio, dBm

// ---------------------------------------------------------------- quello che la creatura racconta di sé
// Si scrivono quando si vuole: partono con l'annuncio successivo.
static uint8_t annStato = 0, annBisogni[5] = { 0, 0, 0, 0, 0 }, annGenerazione = 0;
static uint8_t annFlag = 0;        // bit 1..7 a disposizione della specie (il bit 0 lo mette questo file)

// ---------------------------------------------------------------- agganci per la specie (facoltativi)
// suAnnuncio: chiamato a ogni annuncio di un vicino (per una tabella propria, o per l'RSSI).
// suAltroPacchetto: chiamato per i pacchetti con magic e versione giusti ma di un altro tipo
// (MESSAGGIO, NOTA, tipi propri): l'unisono li ignora, la specie può usarli. Le copie sono già scartate.
static void (*suAnnuncio)(const Annuncio& a, int rssi) = nullptr;
static void (*suAltroPacchetto)(const uint8_t* dati, int len, int rssi) = nullptr;

// ---------------------------------------------------------------- interni
struct Arrivo { uint8_t dati[32]; uint8_t len; int8_t rssi; int64_t t; };
static constexpr int CODA = 16;
static Arrivo   coda[CODA];
static int      testa = 0, fondo = 0;
static portMUX_TYPE muxCoda = portMUX_INITIALIZER_UNLOCKED;
static const uint8_t BROADCAST[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

static Sync     ultimoSentito;                      // l'ultimo SYNC sentito, di qualsiasi sessione
static double   tUltimoSentito = -1e12;             // e quando è arrivato, ms
static uint32_t tUltimoSync = 0, tInvioSync = 0, tAnnuncio = 0, tUltimoInoltro = 0;
static double   tCorrezione = 0;
static bool     inoltroPendente = false;
static Sync     daInoltrare;
static uint32_t tInoltro = 0;
static uint16_t ultimoSeq[256];
static uint32_t tVisto[256];
static uint16_t fineSessione = 0; static uint8_t fineDaMandare = 0; static uint32_t tFine = 0;

static inline double oraMs() { return esp_timer_get_time() / 1000.0; }   // ms con le frazioni, non torna mai a zero
static inline bool inRiposo() { return (int32_t)(riposoFino - millis()) > 0; }
static inline uint32_t riposoResiduoMs() { return inRiposo() ? riposoFino - millis() : 0; }

// la seriale non deve mai fermare il loop: se non c'è posto la riga si perde
static void stampa(const char* formato, ...) {
#if UNISONO_LOG
  char buf[160];
  va_list ap; va_start(ap, formato);
  int n = vsnprintf(buf, sizeof(buf), formato, ap);
  va_end(ap);
  if (n > (int)sizeof(buf) - 1) n = sizeof(buf) - 1;
  if (n > 0 && Serial.availableForWrite() >= n) Serial.write((const uint8_t*)buf, n);
#else
  (void)formato;
#endif
}

// ---------------------------------------------------------------- ricezione (nel task del Wi-Fi)
// Prende l'istante d'arrivo come PRIMA cosa (è la precisione dell'orologio), copia in coda e basta.
static void accoda(const uint8_t* mac, const uint8_t* dati, int len, int rssi) {
  int64_t t = esp_timer_get_time();
  if (len < (int)sizeof(Intestazione) || len > 32) return;
  const Intestazione* h = (const Intestazione*)dati;
  if (h->magic != MAGIC || h->versione != VERSIONE) { scartati++; magicVisto = h->magic; versioneVista = h->versione; return; }
  ricevuti++;
  if (h->tipo == T_ANNUNCIO && h->id == mioId && mac && memcmp(mac, mioMac, 6) != 0) idDoppio = true;
  portENTER_CRITICAL(&muxCoda);
  int prossima = (testa + 1) % CODA;
  if (prossima != fondo) {
    memcpy(coda[testa].dati, dati, len);
    coda[testa].len = (uint8_t)len; coda[testa].rssi = (int8_t)rssi; coda[testa].t = t;
    testa = prossima;
  }
  portEXIT_CRITICAL(&muxCoda);
}
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
static void ricevi(const esp_now_recv_info_t* info, const uint8_t* dati, int len) {
  accoda(info ? info->src_addr : nullptr, dati, len, (info && info->rx_ctrl) ? info->rx_ctrl->rssi : -127);
}
#else
static void ricevi(const uint8_t* mac, const uint8_t* dati, int len) { accoda(mac, dati, len, -127); }
#endif
static bool estrai(Arrivo& a) {
  bool c = false;
  portENTER_CRITICAL(&muxCoda);
  if (fondo != testa) { a = coda[fondo]; fondo = (fondo + 1) % CODA; c = true; }
  portEXIT_CRITICAL(&muxCoda);
  return c;
}

// ---------------------------------------------------------------- invio
// Tutto in broadcast: nessuna conferma, quindi tutto ciò che conta si ripete.
// intestazione() e invia() sono pubbliche: una specie può mandare pacchetti propri (tipo 2, 4 o >= 6).
static void intestazione(Intestazione& h, uint8_t tipo) {
  h.magic = MAGIC; h.versione = VERSIONE; h.tipo = tipo;
  h.specie = UNISONO_SPECIE; h.id = mioId; h.seq = ++mioSeq;
}
static bool invia(const void* p, size_t n) {
  if (!radioOk || esp_now_send(BROADCAST, (const uint8_t*)p, n) != ESP_OK) return false;
  inviati++;
  return true;
}
static void inviaAnnuncio() {
  Annuncio a = {};
  intestazione(a.h, T_ANNUNCIO);
  a.stato = annStato; memcpy(a.bisogni, annBisogni, 5); a.generazione = annGenerazione;
  a.flag = (uint8_t)((annFlag & ~FLAG_UNISONO) | (ruolo != LIBERO ? FLAG_UNISONO : 0));
  a.sessione = ruolo != LIBERO ? sessione : 0;
  invia(&a, sizeof(a));
  tAnnuncio = millis() + random(0, 200) - 100;      // ±100 ms: i dispositivi non trasmettono sempre insieme
}
static void inviaSync() {
  Sync s = {};
  intestazione(s.h, T_SYNC);
  s.sessione = sessione; s.origine = mioId; s.hop = 0;
  s.bpm = bpm; s.griglia = griglia; s.scala = scala; s.tonica = tonica;
  s.trascorso = (uint32_t)(oraMs() - t0);           // calcolato nel momento in cui parte
  s.durata = durata;                                // con trascorso, dice a tutti quando finisce
  invia(&s, sizeof(s));
}

// ---------------------------------------------------------------- orologio della sessione
// Tutto il sistema si riduce a questo: dal tempo trascorso dall'inizio si ricava il passo.
// Due dispositivi con lo stesso t0 (ognuno nel suo orologio) calcolano lo stesso passo senza parlarsi.
static inline bool   attivo()       { return ruolo != LIBERO; }
static inline double trascorsoMs()  { return oraMs() - t0; }
static inline double residuoMs()    { return durata * 1000.0 - (oraMs() - t0); }
static inline long   passo()        { return (long)floor((oraMs() - t0) * bpm * griglia / 60000.0); }
// battiti dall'inizio della sessione, con la frazione; anticipoMs guarda un po' avanti (per l'audio)
static inline double battiti(double anticipoMs = 0) { return (oraMs() + anticipoMs - t0) * bpm / 60000.0; }
static inline long   battuta(double anticipoMs = 0) { return (long)floor(battiti(anticipoMs) / BATTITI_BATTUTA); }
// istante (nel mio orologio, ms di oraMs) in cui comincia la prima battuta dopo "dopoMs"
static inline double inizioBattuta(double dopoMs) {
  const double lunga = BATTITI_BATTUTA * 60000.0 / (bpm ? bpm : BPM);
  return t0 + ceil((dopoMs - t0) / lunga) * lunga;
}

static int viciniInSessione() {
  int n = 0; uint32_t ora = millis();
  for (int id = 1; id < 256; id++)
    if (id != mioId && tVivo[id] && ora - tVivo[id] < VICINO_MS && sessione && sessVicino[id] == sessione) n++;
  return n;
}
static int vicini(uint32_t entroMs = VICINO_MS) {
  int n = 0; uint32_t ora = millis();
  for (int id = 1; id < 256; id++) if (id != mioId && tVivo[id] && ora - tVivo[id] < entroMs) n++;
  return n;
}

// ---------------------------------------------------------------- sessione
static void cambiaRuolo(Ruolo r) {
  if (r != ruolo) stampa("# unisono [%lu] id %u: %s -> %s  sessione %u\n", millis(), mioId, NOMI_RUOLO[ruolo], NOMI_RUOLO[r], sessione);
  ruolo = r;
}

// torno libera: da qui parte il riposo (regola 11), qualunque sia il motivo
static void lasciaSessione(Uscita motivo) {
  stampa("# unisono [%lu] id %u: esce dalla sessione %u (%s)\n", millis(), mioId, sessione, NOMI_USCITA[motivo]);
  if (motivo == USCITA_PERSONALE) sessioneLasciata = sessione;   // regola 10
  else sessioneChiusa = sessione;
  inoltroPendente = false; scarto = 0;
  ultimaUscita = motivo;
  riposoFino = millis() + RIPOSO_MS;
  cambiaRuolo(LIBERO);
  if (radioOk) inviaAnnuncio();                     // subito: gli altri sanno che non ci sono più
}

// divento origine di una sessione nuova: per me la sessione inizia adesso
static void apriSessione() {
  do { sessione = (uint16_t)random(1, 65536); } while (sessione == sessioneChiusa || sessione == sessioneLasciata);
  origine = mioId; bpm = BPM; griglia = GRIGLIA; scala = SCALA; tonica = TONICA; durata = DURATA_S;
  t0 = oraMs(); scarto = 0; ultimoErrore = 0; ultimoHop = 0;
  ultimaUscita = USCITA_NESSUNA;
  tInvioSync = millis() - OGNI_SYNC_MS;             // il primo SYNC parte subito e vale da invito (regola 8)
  cambiaRuolo(ORIGINE);
}

// un id più basso tra i partecipanti vivi della mia sessione? Nessuno vota: ognuno guarda la propria
// tabella dei vicini e arriva alla stessa conclusione degli altri
static bool sonoIlPiuBasso() {
  uint32_t ora = millis();
  for (int id = 1; id < mioId; id++)
    if (tVivo[id] && sessVicino[id] == sessione && ora - tVivo[id] < ELEZIONE_MS) return false;
  return true;
}

static void gestisciSync(const Sync& s, double tArrivo) {
  if (s.hop > HOP_MAX || s.sessione == 0) return;
  ultimoSentito = s; tUltimoSentito = tArrivo;      // lo ricordo comunque: serve a proponi() e a rientra()
  if (s.sessione == sessioneChiusa || s.sessione == sessioneLasciata) return;

  // regole 1 e 2: da libera entro sempre. Le sole eccezioni sono del protocollo, uguali per tutte:
  // il riposo (11), una sessione senza durata, una sessione che sta per finire (13)
  if (ruolo == LIBERO) {
    if (inRiposo() || s.durata == 0) return;
    if (s.durata * 1000.0 - s.trascorso < RESIDUA_MIN_MS) return;
  }
  // regola 12: "vince l'id più basso" è deterministica, ognuno la applica da solo
  bool accetta;
  if (ruolo == LIBERO)              accetta = true;
  else if (s.sessione == sessione)  accetta = ruolo == PARTECIPANTE || s.origine < mioId;   // doppia origine: cede l'id più alto
  else                              accetta = s.origine < origine;                          // due sessioni: vince l'origine più bassa
  if (!accetta) return;

  double stimato = tArrivo - (double)s.trascorso - LATENZA_MS;   // t0 secondo questo SYNC
  bool nuova = ruolo != PARTECIPANTE || s.sessione != sessione;
  if (nuova) {
    sessione = s.sessione;
    t0 = stimato; scarto = 0; ultimoErrore = 0;
    ultimaUscita = USCITA_NESSUNA;
    cambiaRuolo(PARTECIPANTE);
  } else {
    ultimoErrore = stimato - t0;
    if (fabs(ultimoErrore) > SALTO_MS) { t0 = stimato; scarto = 0; }   // troppo lontano: salto
    else scarto = ultimoErrore;                                       // applicato piano in aggiorna()
  }
  origine = s.origine; durata = s.durata; ultimoHop = s.hop;
  bpm = s.bpm ? s.bpm : BPM; griglia = s.griglia ? s.griglia : GRIGLIA; scala = s.scala; tonica = s.tonica ? s.tonica : TONICA;
  tUltimoSync = millis();
  if (nuova) inviaAnnuncio();                       // alzo subito il flag: gli altri mi contano

  // regola 5: inoltro, una volta ogni 1,5 s, dopo un ritardo casuale, fino a hop 2.
  // Così la chiamata arriva anche a chi non sente l'origine.
  if (s.hop < HOP_MAX && !inoltroPendente && millis() - tUltimoInoltro >= OGNI_INOLTRO_MS) {
    daInoltrare = s; daInoltrare.hop = s.hop + 1;
    tInoltro = millis() + random(RITARDO_MIN_MS, RITARDO_MAX_MS + 1);
    inoltroPendente = true;
  }
}

static void gestisciPacchetto(const Arrivo& a) {
  const Intestazione* h = (const Intestazione*)a.dati;
  if (h->id == mioId || h->id == 0) return;         // i miei, tornati indietro da un inoltro
  // copie già viste (un inoltro conserva id e seq dell'originale); dopo 10 s di silenzio si riparte
  uint32_t ora = millis();
  if (tVisto[h->id] && ora - tVisto[h->id] < 10000 && (int16_t)(h->seq - ultimoSeq[h->id]) <= 0) return;
  ultimoSeq[h->id] = h->seq;
  tVisto[h->id] = ora ? ora : 1;
  double tArrivo = a.t / 1000.0;
  switch (h->tipo) {
    case T_ANNUNCIO:
      if (a.len == sizeof(Annuncio)) {
        const Annuncio* an = (const Annuncio*)a.dati;
        tVivo[h->id] = ora ? ora : 1;
        sessVicino[h->id] = (an->flag & FLAG_UNISONO) ? an->sessione : 0;
        statoVicino[h->id] = an->stato; specieVicino[h->id] = h->specie; flagVicino[h->id] = an->flag;
        rssiVicino[h->id] = a.rssi;
        if (suAnnuncio) suAnnuncio(*an, a.rssi);
      }
      break;
    case T_SYNC:
      if (a.len == sizeof(Sync)) gestisciSync(*(const Sync*)a.dati, tArrivo);
      break;
    case T_FINE:
      if (a.len == sizeof(Fine)) {
        const Fine* f = (const Fine*)a.dati;
        if (f->sessione == sessioneChiusa) break;
        if (ruolo != LIBERO && f->sessione == sessione) {
          // regola 7: il FINE è solo la conferma della durata. Uno arrivato prima non chiude niente.
          if (residuoMs() > RESIDUA_MIN_MS) break;
          invia(a.dati, a.len);                     // inoltro una volta, i duplicati li scarta chi riceve
          lasciaSessione(USCITA_FINE);
        } else {
          invia(a.dati, a.len);
          sessioneChiusa = f->sessione;             // non ero dentro, ma non devo entrarci più
        }
      }
      break;
    default:
      if (suAltroPacchetto) suAltroPacchetto(a.dati, a.len, a.rssi);
      break;
  }
}

// ================================================================ per la creatura

// Regola 14: la specie decide QUANDO chiamarla (un gesto, una condizione interna, mai).
// Se si sente già una sessione ci entra (regola 12), altrimenti ne apre una nuova.
// Ritorna true se adesso è in sessione. Nel riposo non fa niente.
static bool proponi() {
  if (!radioOk) return false;
  if (ruolo != LIBERO) return true;
  if (inRiposo()) { stampa("# unisono [%lu] id %u: riposo, ancora %lu ms\n", millis(), mioId, riposoResiduoMs()); return false; }
  if (oraMs() - tUltimoSentito < SENTITA_MS && ultimoSentito.sessione != sessioneChiusa) {
    if (ultimoSentito.sessione == sessioneLasciata) sessioneLasciata = 0;   // proporre è un gesto esplicito
    gestisciSync(ultimoSentito, tUltimoSentito);    // col suo istante d'arrivo vero: t0 resta esatto
    return ruolo != LIBERO;                         // se sta per finire non entro e non ne apro un'altra sopra
  }
  apriSessione();
  return true;
}

// Regola 6: uscita personale. Esce SOLO questa creatura: niente FINE, la sessione degli altri continua.
// Se teneva l'orologio, dopo 6 s lo prende il partecipante con l'id più basso (regola 9).
static void esci() { if (ruolo != LIBERO) lasciaSessione(USCITA_PERSONALE); }

// Regola 10: rientro esplicito nella sessione lasciata con esci(), se si sente ancora.
// È un gesto della persona, quindi non aspetta il riposo. Ritorna true se è rientrata.
static bool rientra() {
  if (!radioOk || ruolo != LIBERO || !sessioneLasciata) return false;
  if (oraMs() - tUltimoSentito >= SENTITA_MS || ultimoSentito.sessione != sessioneLasciata) return false;
  sessioneLasciata = 0; riposoFino = millis();
  gestisciSync(ultimoSentito, tUltimoSentito);
  return ruolo != LIBERO;
}
// c'è una sessione lasciata in cui si può ancora rientrare?
static bool puoRientrare() {
  return ruolo == LIBERO && sessioneLasciata && ultimoSentito.sessione == sessioneLasciata && oraMs() - tUltimoSentito < SENTITA_MS;
}

// la riga di debug uguale per tutte le specie: id, ruolo, sessione, origine, secondi rimasti.
// Da libera dice anche se è in riposo, se può rientrare nella sessione lasciata, e se sente
// dispositivi con un altro firmware ("altri fw": quanti pacchetti scartati e di che versione).
static void rigaDebug(char* buf, size_t n) {
  if (!radioOk) { snprintf(buf, n, "unisono: RADIO SPENTA"); return; }
  if (ruolo == LIBERO) {
    char coda2[40] = "";
    if (scartati) snprintf(coda2, sizeof coda2, "  altri fw %lu (v%u)", (unsigned long)scartati, (unsigned)versioneVista);
    if (puoRientrare()) snprintf(buf, n, "id %u libero  puo' rientrare in %u  vicini %d%s%s", mioId, sessioneLasciata, vicini(), idDoppio ? "  ID DOPPIO" : "", coda2);
    else if (inRiposo()) snprintf(buf, n, "id %u libero  riposo %lus  vicini %d%s%s", mioId, (unsigned long)((riposoResiduoMs() + 999) / 1000), vicini(), idDoppio ? "  ID DOPPIO" : "", coda2);
    else            snprintf(buf, n, "id %u libero  vicini %d  uscita: %s%s%s", mioId, vicini(), NOMI_USCITA[ultimaUscita], idDoppio ? "  ID DOPPIO" : "", coda2);
  } else {
    snprintf(buf, n, "id %u %s  sess %u  orig %u  resta %lds  vicini %d  hop %u%s", mioId, NOMI_RUOLO[ruolo], sessione, origine,
             (long)ceil(fmax(0.0, residuoMs()) / 1000.0), viciniInSessione(), ultimoHop, idDoppio ? "  ID DOPPIO" : "");
  }
}
static void stampaStato() { char b[128]; rigaDebug(b, sizeof b); Serial.printf("# unisono v%u: %s\n", VERSIONE, b); }

// spegne la radio (es. modalità aereo). Attenzione: con la radio spenta l'unisono non esiste.
static void ferma() {
  if (!radioOk) return;
  if (ruolo != LIBERO) { sessioneLasciata = sessione; cambiaRuolo(LIBERO); }
  esp_now_unregister_recv_cb(); esp_now_deinit();
  radioOk = false; inoltroPendente = false; fineDaMandare = 0;
  portENTER_CRITICAL(&muxCoda); testa = fondo = 0; portEXIT_CRITICAL(&muxCoda);
  stampa("# unisono: radio spenta\n");
}

// accende la radio. Ritorna true se ESP-NOW è pronto. Si può richiamare dopo ferma().
static bool inizia() {
  if (radioOk) return true;
  WiFi.mode(WIFI_STA);                              // stazione, senza collegarsi a nessuna rete
  WiFi.disconnect();
  esp_wifi_set_ps(WIFI_PS_NONE);                    // niente risparmio energetico: non perde i broadcast
  esp_wifi_set_channel(CANALE, WIFI_SECOND_CHAN_NONE);
  esp_wifi_get_mac(WIFI_IF_STA, mioMac);
  mioId = UNISONO_ID ? (uint8_t)UNISONO_ID : (uint8_t)(mioMac[5] % 250 + 1);
  randomSeed(esp_random());                         // sessioni e ritardi diversi su ogni dispositivo
  bool ok = esp_now_init() == ESP_OK;
  if (ok) {
    esp_now_register_recv_cb(ricevi);
    if (!esp_now_is_peer_exist(BROADCAST)) {
      esp_now_peer_info_t peer;
      memset(&peer, 0, sizeof(peer));
      memcpy(peer.peer_addr, BROADCAST, 6);
      peer.channel = 0; peer.ifidx = WIFI_IF_STA; peer.encrypt = false;   // 0 = il canale corrente
      ok = esp_now_add_peer(&peer) == ESP_OK;
    }
  }
  radioOk = ok;
  tCorrezione = oraMs();
  tAnnuncio = millis() - OGNI_ANNUNCIO_MS;
  Serial.printf("# unisono v%u: id %u, specie %u, mac %02X:%02X:%02X:%02X:%02X:%02X, canale %u, durata %u s, esp-now %s\n",
                VERSIONE, mioId, UNISONO_SPECIE, mioMac[0], mioMac[1], mioMac[2], mioMac[3], mioMac[4], mioMac[5],
                CANALE, DURATA_S, ok ? "ok" : "ERRORE");
  return ok;
}

// da chiamare a OGNI giro di loop, prima della macchina a stati della creatura
static void aggiorna() {
  if (!radioOk) return;
  uint32_t ora = millis();
  Arrivo a;
  while (estrai(a)) gestisciPacchetto(a);

  // correzione lisciata di t0: al massimo 10 ms al secondo
  double adesso = oraMs();
  double passoMax = CORREZIONE_MAX * (adesso - tCorrezione) / 1000.0;
  tCorrezione = adesso;
  if (scarto != 0) {
    double c = scarto > passoMax ? passoMax : (scarto < -passoMax ? -passoMax : scarto);
    t0 += c; scarto -= c;
  }

  // regola 7: la fine. Ognuno la calcola sul proprio orologio, quindi tutti escono allo stesso passo.
  // Solo l'origine manda il FINE, tre volte, come conferma per chi ha l'orologio un istante indietro.
  if (ruolo != LIBERO && residuoMs() <= 0) {
    if (ruolo == ORIGINE) { fineSessione = sessione; fineDaMandare = 3; tFine = ora - FINE_OGNI_MS; }
    lasciaSessione(USCITA_DURATA);
  }
  if (fineDaMandare && ora - tFine >= FINE_OGNI_MS) {
    Fine f = {};
    intestazione(f.h, T_FINE);
    f.sessione = fineSessione; f.motivo = 1;        // motivo 1: durata raggiunta (l'unico che esiste)
    invia(&f, sizeof(f));
    fineDaMandare--; tFine = ora;
  }

  // annuncio ogni secondo
  if ((int32_t)(ora - tAnnuncio) >= (int32_t)OGNI_ANNUNCIO_MS) inviaAnnuncio();

  // regola 5: l'origine chiama per tutta la sessione, un SYNC ogni 2 s
  if (ruolo == ORIGINE && ora - tInvioSync >= OGNI_SYNC_MS) { tInvioSync = ora; inviaSync(); }

  // inoltro pendente, col trascorso aggiornato al mio orologio (quello ricevuto è vecchio di 50..300 ms)
  if (inoltroPendente && (int32_t)(ora - tInoltro) >= 0) {
    inoltroPendente = false;
    if (ruolo == PARTECIPANTE && daInoltrare.sessione == sessione) {
      daInoltrare.trascorso = (uint32_t)(oraMs() - t0);
      invia(&daInoltrare, sizeof(daInoltrare));
      tUltimoInoltro = ora;
    }
  }

  // regola 9: origine muta da 6 s, l'id più basso prende l'orologio (stessa sessione, stesso t0,
  // stessa durata: la musica non si ferma). Chi non è il più basso continua sul proprio orologio.
  if (ruolo == PARTECIPANTE && (int32_t)(ora - tUltimoSync) > (int32_t)ELEZIONE_MS && sonoIlPiuBasso()) {
    stampa("# unisono [%lu] id %u: origine %u muta, prendo l'orologio\n", millis(), mioId, origine);
    origine = mioId; scarto = 0;
    tInvioSync = ora - OGNI_SYNC_MS;
    cambiaRuolo(ORIGINE);
  }
}

}  // namespace unisono
