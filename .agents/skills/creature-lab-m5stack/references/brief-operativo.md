# Brief operativo del laboratorio

Fonte primaria: *Creature in rete — progetto del sistema*, Ultravioletto, bozza 0.1, ottobre 2026, 26 pagine. Fonte teorica: *Mascotte digitali: dal Tamagotchi ai companion AI*, 12 ottobre 2026. Riferimento visuale: registrazione schermo 27 novembre 2026, 9,2 secondi (oggetto a stella con schermo tondo, animazioni di occhi, tavola di varianti sul computer). Il video è un riferimento per iterazione, ritmo e presenza, non per l'uso degli occhi. Questo file è una sintesi operativa, non sostituisce le fonti originali.

## Architettura e responsabilità (pp. 3–6, 19–20)

Arduino ESP32 con versioni fisse da confermare, M5Unified, M5GFX. Core2 e CoreS3: touch 320×240, IMU, microfono, speaker, ESP-NOW, RTC. Core2: vibrazione; CoreS3: luce/prossimità, feedback sostitutivo con suono sordo di 30 ms. Il CoreS3 SE è escluso dal brief per mancanza di IMU. Controllare le revisioni reali.

Piattaforma: `Creatura.ino`, `nucleo.h`, `sensi.h`, `espressione.h`, `rete.h`, `unisono.h`, `strumenti.h`, `flotta.h`. Specie: `config.h` (carattere, soglie, palette, timbro, pattern), `creatura.h` (reazioni, disegno, parte di unisono). Non inventare l'interfaccia ufficiale, che il PDF non implementa. Un solo loop non bloccante: IMU 100 Hz, mic 20 Hz, logica nucleo/specie 10 Hz, decadimento 1 Hz, grafica 30 fps, seriale 1 Hz. Seed individuale MAC ±10% dei coefficienti di carattere.

## Bisogni, stati e tempo (pp. 7–9, 24)

Valori di partenza della specie neutra (non valori definitivi):

| Bisogno | Variazioni base |
|---|---|
| Nutrimento | -1,5/min sveglia; -0,75/min sonno; nutrire +25, massimo ogni 2 min |
| Energia | -1/min sveglia; -3/min gioco; +5/min sonno |
| Umore | -0,5/min; -1/min malattia; carezza +5; gioco +10/min; spavento -10; risveglio forzato -5 |
| Socialità | -1/min senza vicini; +1,5/min con vicini; +2/min in mano; voce vicina +3 max ogni min; saluto/chiamata ricevuta +3 |
| Salute | -2/min per bisogno sotto 15; +1/min se tutti sopra 60; penalità per spaventi ripetuti |

Priorità dichiarata: MORTO, MALATO, UNISONO, SPAVENTATO, DORME, AFFAMATO, GIOCOSO, ANNOIATO, SVEGLIO. Soglie fame entra sotto 30/esce sopra 50; sonno energia sotto 20/esce sopra 80 o risveglio; gioco umore sopra 70 ed energia sopra 50, coda 30 s; noia 10 min senza interazioni e umore sotto 50; spavento 15 s; malattia salute sotto 30/esce sopra 60; morte salute zero; rinascita pressione 5 s, generazione +1, bisogni 70/salute 100. Unisono congela bisogni, ritorno allo stato precedente. Tempo 1×, demo 5–10×; tempo spento massimo 8 h a ritmo di sonno, non causa morte; salvataggio ogni 60 s e transizione. Segnalare le ambiguità al docente, non risolverle in silenzio (ad esempio precedenza MALATO/UNISONO e penalità esatta al terzo spavento).

## Gesti/sensi (pp. 10–11, 24)

Nove gesti umani: scuotere, accarezzare, toccare, tenere premuto, capovolgere, coprire, parlare vicino, tenere in mano, posare. I loro significati sono della specie, le definizioni della piattaforma. IMU scossa oltre 1,5 g (gravità rimossa, finestra <300 ms), forte oltre 3 g; capovolto 1 s (sonno dopo 5 s di capovolto/buio secondo tabella transizioni); fermo 30 s; uscita in mano dopo 3 s quiete. Tap <200 ms, doppio tap entro 400 ms, pressione lunga >1 s, debug 3 s angolo inferiore destro, rinascita 5 s; carezza >40 px a <150 px/s. Mic livello log 0–1, voce 0,3–0,7 per >1 s, picco >0,8. Luce (solo CoreS3): buio <5 lux per 2 s; coperto da >50 a <5 lux in 0,5 s. Contesto tavolo/mano/tasca (passi 1–3 Hz con buio; Core2 movimento). Il filtro appartiene alla piattaforma. Testare eventi e dati sintetici separatamente.

## Espressione e design system (pp. 12–13, 21)

- Nutrimento: scala 0,4–1; energia: velocità 0,25×–2×; umore: saturazione 10–100%; socialità: apertura 30–100%. Direzioni indipendenti e combinabili.
- Palette comune HEX: corallo FF5A4E; arancio FF9F1C; giallo FFD23F; lime 9BE564; verde 2EC27E; acqua 20C9C0; azzurro 3FA7FF; blu 3457D5; viola 7B4DFF; magenta E040A0; rosa FF8FB1; sabbia E8C9A0. Tre neutri comuni: nero/fondo, grigio/sonno, grazia/battito; confermare gli HEX mancanti. Tre colori per specie; primario esclusivo.
- Sussurro: fino a 20% di ampiezza e 0,5 Hz; normale: ampiezza piena fino a 2 Hz; urgente: fino a 4 Hz, max 10 s e cooldown 60 s. Normale: una nota fino a 300 ms e impulso 100 ms al massimo ogni 10 s. Suono fuori unisono <=10% del tempo. Vibrazione 30–300 ms Core2, solo normale/urgente.
- Sonno comune: luminosità <=10%, desaturazione, respiro 0,2 Hz, niente vibrazione; eventuale nota grave sommessa al massimo ogni 20 s. Debug separato, chiusura 30 s.
- Timbri: seno, triangolo, quadra, soffio; inviluppo di specie. Scala comune pentatonica maggiore, Do4 di partenza, 2 ottave; una voce. Nel video ci sono occhi: non riprodurli.

## Rete e unisono (pp. 14–19, 25–26)

ESP-NOW, canale comune 1 di partenza, annunci ogni 2 s + jitter fino a 0,5 s, timeout vicini 10 s, max 16, vicinanza RSSI stimata, rate limit 5 msg/s, niente risposte a catena eccetto RISPOSTA a CHIAMATA. Codici comuni: SALUTO, UMORE, REGALO, SPAVENTO, CHIAMATA, RISPOSTA, CAREZZA (verificare numeri nel PDF prima di implementare); codici specie 100–199, sconosciuti ignorati. Protocollo e pacchetti: copiare esattamente appendice B o usare la piattaforma fornita, non derivare struttura da questa sintesi.

Unisono: 90 bpm, quattro suddivisioni per battito nel diagramma (passo 166,7 ms a 90 bpm), scala comune; SYNC ogni 2 s, durata 180 s, correzione max 10 ms/s, origine assente 6 s → elezione id minore, meno di 2 partecipanti per 10 s → scioglimento, cooldown 30 s. Ruoli ritmo/melodia/bordone/eco, pattern 16 passi, docilità/ascolto, prontezza 0–10 s, quorum 0–4; battito visivo comune. Inclinazione e tap per suonare, voce autonoma torna in dissolvenza 2 s dopo posa. Verificare regole complete nel brief; distinguere terminologia «griglia a quarti» dalla durata del battito vero.

## Strumenti e questioni aperte (pp. 22–23)

Seriale a 115200 baud: telemetria CSV 1 Hz, eventi/transizioni marcati. Comandi `set nome valore`, `get nome`, `get *`, `save`, `load`, `fabbrica`, `tempo n`, `evento nome`, `stato NOME`, `bisogno nome valore`, `msg codice valore dest`, `unisono avvia`, `unisono fine`, `vicini`, `ora AAAA-MM-GG HH:MM`, `info`. L'osservatore è un ESP32 di solo ascolto, opzionale per una dashboard. Questioni ancora aperte: modello flotta, rapporto cura/unisono, effetti rinascita sul carattere, gesto comune per unisono, scala/tonica, dashboard. Non fissarle unilateralmente.

## Lente di interaction design (documento mascotte)

Valutare indizi sociali, funzione relazionale, contesto d'uso, gestione dell'errore e della fine. Evitare intrusione continua, ricatto emotivo, promesse di capacità non reali. Progettare quiete, risposta, congedo e autonomia. Trattare la forma come grammatica comunicativa, non decorazione.
