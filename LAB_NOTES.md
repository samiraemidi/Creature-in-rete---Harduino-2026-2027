# Registro prove

## Sandbox 0.1 — 27 novembre 2026
- Target confermato: CoreS3.
- Intenzione: testare pipeline a codice C++ condiviso, non definire la specie.
- Tre forme provvisorie, palette verde, parametri manuali e stimoli sintetici. Shader/raster scanline RGB565 condiviso.
- Verifica: build WASM con clang 17; Node verifica buffer non vuoto, animazione, carezza, scossa, nutrimento.
- Non verificato: Arduino, ESP32, prestazioni fisiche, installazione macOS, interfacce della piattaforma docente.
- Prossimo: ottenere file del docente e definire una prima prova formale.

## Verifica dell'ambiente — 27 novembre 2026
- Mac Apple Silicon con Python 3.9.6. HTML, template, modulo WebAssembly e ID di build corrispondono.
- Modulo WebAssembly incluso eseguito: produce pixel colorati, si anima, la carezza porta l'umore da 90 a 95, la scossa successiva a 85 e nutrire porta il nutrimento da 85 a 100.
- Ricompilazione desktop da configurare: Apple Clang rifiuta il target wasm32 e Homebrew LLVM/LLD non risultano installati.
- Compilazione firmware riuscita per M5CoreS3 con package M5Stack ESP32 3.3.10, M5Unified 0.3.0 e M5GFX 0.3.0. Nessun caricamento o test sul dispositivo.

## Anteprima live — 27 novembre 2026
- Rilevati Homebrew 7.0.16, Python Homebrew 3.15.2 (Python di sistema 3.9.6), LLVM e LLD 23.1.6.
- Avviato `preview/build.py --watch` sulla porta locale 8765 con i binari Homebrew nel PATH. Chrome ha mostrato 30 FPS host e la carezza ha portato l'umore a 95.
- Aggiornata la data di modifica del template per verificare ricompilazione e ricarica senza modificare i contenuti. Nuovo ID di build servito e umore tornato automaticamente a 90 in Chrome.

## Prova palette viola — 27 novembre 2026
- In `CreatureLab/creature.h` sostituito il colore di base #2DD2AF con #7B4DFF, il viola della palette del brief.
- Il simulatore già attivo sulla porta 8765 ha generato un nuovo ID di build dopo la modifica al C++. Chrome ha mostrato la creatura viola a 30 FPS host sulla scheda già aperta, senza ricarica manuale.
- Compilazione M5CoreS3 riuscita. Prova fisica ancora da eseguire.

## Prova filamenti — 27 novembre 2026
- In `CreatureLab/creature.h`, la sagoma è composta da filamenti ondulati in viola #7B4DFF, acqua #20C9C0 e rosa #FF8FB1. L'energia governa la fase dell'animazione, l'umore la saturazione.
- Ricarica automatica osservata in Chrome a 30 FPS host. Verificati nel modulo WebAssembly i tre colori, l'animazione e le reazioni a carezza, scossa e nutrimento.
- Compilazione M5CoreS3 riuscita. Frequenza di aggiornamento e resa cromatica sul display fisico da verificare.

## Prova sciame — 27 novembre 2026
- Sostituiti i filamenti con 89 pallini viola, verde acqua e rosa. I pallini ruotano come gruppo e oscillano con fasi diverse.
- Chrome ha ricaricato automaticamente la preview e ha mostrato 30 FPS host. Nel modulo WebAssembly verificati il movimento nelle tre forme e i gesti carezza, scossa e nutrimento.
- Compilazione M5CoreS3 riuscita. Prova fisica ancora da eseguire.

## Fedeltà preview/CoreS3 — 27 novembre 2026
- Il profilo CoreS3 di M5GFX 0.3.0 usa rotazione 0 e pannello 320×240. Lo sketch forzava rotazione 1 prima di inviare un buffer 320×240. L'IMU grezza muoveva soltanto X; lo spostamento verticale richiede diagnosi sul pannello.
- Impostati orientamento orizzontale e lettura esplicita RGB565 con `setSwapBytes(true)` per `uint16_t` in M5GFX. Verifica dimensioni a runtime, ritaglio azzerato, trasferimento a (0,0). Nessuna compensazione cromatica.
- Aggiunti calibrazione IMU, zona morta, filtro e comandi seriali. Preview con scala nativa e 4:3, griglia, mirino, diagnostica e fotogramma di confronto.
- C++ nativo su Mac e WebAssembly concordano su diagnostica `6a20d7c3` e fotogramma `dd6a3c13`. Disabilitata la fusione moltiplicazione-somma nel calcolo condiviso per evitare arrotondamenti diversi tra i compilatori. Chrome ha mostrato entrambi gli hash e la scala nativa. Compilazione M5CoreS3 riuscita. Hash su ESP32 e resa del pannello restano da misurare con il nuovo firmware.

## 27 novembre 2026 · Monitor della macchina a stati nella preview

Il pannello sotto display e controlli legge lo stato reale da core_state() e le
statistiche da get() della preview WebAssembly. Mostra i nove stati, l'umore
0–100, la fame derivata (100 − nutrimento) e le ultime 12 entrate osservate.
Il rientro in uno stato della stessa generazione evidenzia il percorso recente.
Le viste fisse mostrano l'ultimo stato live, e Reset riparte con un log vuoto.

Verifica host: build WebAssembly e test con il modulo compilato e DOM simulato.
Percorsi verificati: Sveglio → Annoiato → Dorme → Sveglio, Malato → Morto,
Reset e Invito → Unisono → Sveglio. Verificati anche l'aggiornamento indipendente
dell'umore e della fame e il passaggio alla vista diagnostica.

## Alterazioni a pallini e rete — 27 novembre 2026
- Aggiunti pallini blu, rosa e rossi a crescita ciclica e collegamenti bianchi in RGB565. Il livello di attività modula i pallini, i cursori Elasticità e Deformazione ne regolano dimensioni e rete.
- Verificati nel modulo WebAssembly animazione, densità, dimensioni e reazione alla scossa. C++ nativo e WebAssembly concordano sul fotogramma `6f3e32a0`. Diagnostica `059f7223`.

## Rete come unica visualizzazione — 27 novembre 2026
- La macchina a stati continua a pilotare lo sciame. Il raster live usa solo pallini e rete, con reazioni dedicate a carezza, nutrimento, voce, scossa e copertura. In Morto la rete resta ferma anche con IMU attiva.
- Verificati in WebAssembly densità, nutrimento, copertura, scossa e immobilità in Morto. C++ e WebAssembly concordano sul fotogramma `450ec918` e sulla diagnostica `059f7223`.

## 27 novembre 2026 · Stati selezionabili e layout desktop

Il diagramma consente di provare tutti i nove stati con il renderer C++ condiviso.
L'orologio della FSM e il log si fermano durante la prova. Il pallino verde resta
sullo stato live e la selezione è viola. I parametri restano accessibili durante
la prova; le variazioni ai valori manuali vengono lette al ritorno al live.
Display e stimoli, diagramma e storico, quindi controlli e letture occupano tre
colonne su desktop. Il layout passa a due e a una colonna su schermi più stretti.

Verifica host: click e selezione da tastiera, ritorno al live, log invariato
durante la prova e Morto statico. La resa riprende le differenze visive presenti
nel renderer corrente. Hash RGB565 live e delle
viste fisse identici alla build precedente per i campioni verificati.

## Sfera pelosa e gravità — 27 novembre 2026
- Sostituita la rete con sfera ombreggiata e filamenti RGB565 procedurali. I nove stati modulano raggio, lunghezza, moto, luminosità, colore e schiacciamento. Storm mantiene due rese e la sfera in Morto resta immobile.
- Aggiunti gravità X/Y in preview e neutro/calibrazione su entrambi gli assi dell'IMU. Il verso della flessione sul display e le prestazioni vanno verificati fisicamente.
- Il test WebAssembly ha distinto i nove stati e le due rese Storm, misurato il cedimento nei due assi e verificato immobilità in Morto e transizione con scossa. Hash condivisi C++ nativo/WASM: riferimento `2f7b607b`, diagnostica `059f7223`.

## Filamenti stratificati e inerzia — 27 novembre 2026
- Confrontati fotogrammi estratti dal GIF di riferimento. In Sveglio, circa 2.850 filamenti azzurro-ciano da un pixel costruiscono il volume RGB565, con due strati incrociati, tre vortici locali e punte attenuate. Stessa struttura per i nove stati.
- Richiamo verticale verso il piano equatoriale locale y = 0, centro neutro (160,120), punte con inerzia e smorzamento. Prove dal WASM incorporato nell'HTML: a riposo centro visivamente pieno, durante traslazione punte in ritardo, all'arresto breve ritorno elastico. C++ verifica il cambio di segno e lo smorzamento del ritardo.
- Chrome ha mostrato 30 FPS host con i cursori disponibili. Hash di confronto condiviso `8b281474`, diagnostica `059f7223`. Prestazioni e resa sul CoreS3 da verificare dopo il caricamento.

## Bolla di sapone — 27 novembre 2026
- Confrontati i fotogrammi 0, 15, 30 e 45 del GIF di riferimento. Riprodotti bordo iridescente, interno nero, luce morbida in alto a sinistra, glint ciano mobile e velature a destra e in basso.
- Sul WASM incorporato nell'HTML, in quattro istanti a riposo il bordo visibile misura 124–128 × 109–112 px e il centro è entro mezzo pixel da (160,120). Confronto visivo su quadrati 240×240. Verificati spostamento, stabilizzazione e nove rese di stato. Hash di confronto `9e6c9357`.

## Soffio, nascita e scossa — 27 novembre 2026
- Aumentato il contributo blu e ciano sul bordo RGB565. Aggiunti stati AttesaSoffio e Gonfiaggio, filtro a 65 ms, qualificazione a 140 ms, crescita e nutrimento in funzione del tempo, scossa transitoria e smorzata. Preview a 60 FPS host, verificata in Chrome.
- Collegati microfono tramite M5Unified e prossimità LTR-553 via bus interno. Verifica fisica delle soglie ancora da effettuare; valori iniziali nel README e letture con comando seriale i.
- In Chrome, primo soffio fino al 44% e rilascio, poi ripresa a Sveglio con nutrimento 93,2. Nel modulo incorporato verificati distanza, livello debole, picco, blocco a livello alto, crescita, limite e scossa; a 25/60 Hz differenza inferiore a 0,02 punti di nutrimento dopo 3,2 s. Hash RGB565 nativo/WASM `72d84ffb`.

## 27 novembre 2026 · Taratura del soffio dopo prova fisica

Il CoreS3 ha restituito IR 440 a distanza ravvicinata e gonfiaggio 4%.
La fascia audio passa a 0,115–0,70, il filtro a 45 ms e la qualifica a 80 ms.
Un calo sotto soglia fino a 120 ms conserva la qualifica, senza far avanzare
il gonfiaggio. Distanza e volume eccessivo azzerano la qualifica. Il tempo
di gonfiaggio resta 2,2 s di soffio accettato. Soglie IR e crescita invariate.
La taratura aggiornata va verificata con un nuovo caricamento sul CoreS3.

## HARDUINO · sciame, gioco e Unisono — 27 novembre 2026
- Ripristinato il renderer a punti secondo Grammatica dello sciame #1. Verificati i riferimenti Ricerca Concept, Presentazione dell'archetipo, FSM e Unisono. Decisioni fra tavole e versione precedente in README.
- Modulo WASM dell'HTML verificato su nascita da soffio, eco giusto e fuori tempo, pausa interrotta, stadi, Storm, Unisono interno ed esterno, rifiuto durante cooldown, Fuori programma e Germoglio simulato. Browser controllato per disponibilità di stato cliccabile, Torna al live, pannello ritmo e storico.
- CoreS3: sorgenti compilate. Da provare latenza e separazione IMU, contemporaneità microfono/altoparlante, riconoscimento soffio e copertura, feedback sonoro e pieno schermo. Inviti e maturità remota sono simulati; nessuna sincronizzazione di rete.
- Verifica finale C++11/WASM: hash diagnostica `8b9b2243`, confronto `7d02ae67`; Unisono 100% del framebuffer a metà, 7,5% all'ingresso e 19,8% verso l'uscita nei fotogrammi campionati.

## Storm al sesto battito — 27 novembre 2026
- Due motivi di tre battiti, tolleranza ±240 ms, pausa di transizione 1,1 s. Ogni risposta valida aumenta dimensione e cambia colore; al sesto battito lo sciame esplode in 172 punti dei sei colori.
- Con il WASM incorporato nell'HTML verificati errore e ripresa, accettazione a +190/−170 ms, cinque colori successivi e salto immediato a Storm al sesto, animazione dell'esplosione e scossa forte distinta. Soglia ritmica da 0,24 g, scossa forte 2 g; taratura IMU fisica da verificare.

## 30 novembre · Sciame bianco e cuore arancione
Sveglio usa 154 teste in correnti curve e 19 campioni passati per ogni scia. Annoiato frena e lascia cadere tre quarti dei punti con rimbalzo e spegnimento. Le traiettorie sono nello stesso C++ per scheda e preview. Gioco attende un contatto entro 18 pixel dal bersaglio. Un cuore da 820 ms accetta un gesto per battito entro ±240 ms, conserva i centri precedenti e apre Storm al sesto. Il ritorno predefinito è Sveglio dopo 10 s, anche con energia alta.
Prova WebAssembly con nascita, movimento autonomo, caduta, tocco mancato e centrato, gesto fuori tempo, doppio gesto, sei centri, Storm bicolore e ritorno a 10 s riuscita. Fotogramma di confronto RGB565 c4963744. Restano da misurare fluidità e risposta dell’accelerometro sul CoreS3.

## 30 novembre · Stati dello sciame luminoso
Il render condiviso disegna le scie anche in nascita, sonno, paura, malattia e Unisono. Il respiro dura 5 s. In Malato ogni punto cambia traiettoria, arrossisce e cade in un momento diverso. Entro 9,5 s sono tutti sul fondo; a 12 s si fermano e sfumano al grigio in 0,85 s. Nutrimento sopra 50 permette il recupero prima di Morto. Unisono usa otto colori e le traiettorie a rimbalzo di Storm.
Verificato nel WebAssembly incorporato: espansione del respiro, tremore, dispersione nei quattro quadranti, colori di Unisono, punti rossi sul fondo, recupero, morte a 12 s e fotogramma grigio immobile. Superata anche la prova del gioco a sei battiti. Il riferimento Sveglio conserva l'hash c4963744.

## Gioco · cuore e passaggi fra stati
Il cuore arancione ha raggio iniziale di 3 pixel, bordo a copertura frazionaria e pulsazione continua. I battiti accettati fanno crescere gradualmente il nucleo, il raggio dei flussi e lo scarto fra le traiettorie. Il renderer conserva le ultime posizioni dei punti per raccordare gli stati. Il diagramma offre una partita separata con lo stesso motore C++; Torna al live riprende la creatura originale.
Prova in Chrome con il pulsante: sei pressioni sulle pulsazioni hanno mostrato i contatori da 1/6 a 6/6, poi Storm. Torna al live ha ripristinato la generazione originale.

## Uovo maculato e balletto arancione
Il punto iniziale del diagramma apre una prova indipendente con lo stesso motore del CoreS3. Solo tre contatti sull’uovo avviano la sequenza di schiusa; il soffio resta disponibile come nutrimento dopo la nascita. Gli otto secondi dopo il terzo tocco comprendono dispersione, raccolta, osservazione immobile di un secondo, pasto e passaggio dal grigio al bianco.
Nel gioco i sei gruppi si tingono progressivamente a ogni gesto accettato. Lo Storm dura dieci secondi: tre di dispersione e sette di coreografia con quattro flussi intrecciati. Il ritorno a Sveglio sfuma dall’arancione al bianco.
Prove eseguite nel WebAssembly e in Chrome: soffio e tocco esterno non rompono l’uovo, tre tocchi sul guscio portano a Sveglio; il gioco attende senza avanzare, sei pressioni sulle pulsazioni aprono Storm. Verificati colore arancione, termine a 10 s e ritorno al bianco. Sketch compilato per CoreS3, senza caricamento sulla scheda.

## Schiusa · membrana viola e granuli
I tre tocchi deformano fasci curvi e riflessi puntiformi. Al terzo la membrana si dissolve, i granuli cadono sul bordo inferiore e i 154 punti bianchi si disperdono. Al secondo 2 frenano fino a fermarsi, al secondo 3 partono verso i depositi. I granuli sono disegnati dietro ai punti e scompaiono sotto lo sciame. Il decollo usa lo stesso orologio, la stessa inclinazione e le stesse orbite di Sveglio, anche per la storia delle scie. La FSM entra in Sveglio a 8 secondi. Controllati sei fotogrammi della sequenza WebAssembly e il raccordo temporale a cavallo del cambio di stato.

## Ritmo consecutivo, pasto e coreografie
Il metronomo propone un battito ogni 1080 ms (tolleranza iniziale ±240 ms). Il termine di ogni finestra viene controllato anche senza un gesto: omissioni e gesti fuori tempo azzerano la serie e innescano contrazione, lampo rosso e scossa condivisa del nucleo e delle particelle. Al sesto centro consecutivo parte Storm. Un tocco durante Storm attiva Spaventato anche nella prova interattiva del diagramma.
Nel pasto ogni particella avanza e arretra intorno al proprio granulo. In Annoiato la distanza di caduta nella prima metà di secondo passa da 25 a 6 px. In Storm, dopo i 3 s di esplosione, le figure si alternano ai secondi 5, 7 e 9. Unisono aumenta da 160 a 480 particelle e cambia figura ogni 1,5 s. Le traiettorie si interpolano durante il cambio.

## Sei tocchi e ascolto del primo battito
La soglia condivisa di schiusa è sei. Ogni tocco aumenta la deformazione delle correnti interne e produce una breve increspatura. Durante il gioco il metronomo continua a proporre battiti senza penalità finché viene riconosciuta la prima scossa a tempo. Da quel centro partono il conteggio e il timeout della partita. Nel WebAssembly verificati cinque tocchi con attese prolungate, schiusa al sesto, oltre due minuti di ascolto senza errori, gesto iniziale fuori tempo ignorato, primo centro e successivo azzeramento per errore o omissione.

## Paura, sonno e popolazione
Dopo il primo errore o battito mancato la serie si disarma, poi riparte al primo nuovo centro. Da Sveglio cinque contatti nello stesso periodo di veglia portano alla paura; una carezza calma, 60 s di paura non trattata portano alla malattia. Si dorme coprendo e ci si sveglia scoprendo. Sul dispositivo viene usata una rilevazione di prossimità continua di almeno 900 ms. Nel prototipo la veglia attiva consuma 0,075 energia/s e il sonno recupera 0,85/s. Ogni centro vale 2 punti di nutrimento; lo Storm conquistato aggiunge 5 pallini arancioni per la generazione. Unisono combina figure e dispersione individuale su bianco.
Prove sul motore condiviso: 4 tocchi e quinto contatto, carezza a 59 s, passaggio a Malato a 60 s e a Morto dopo il decorso, copertura e rimozione, ricarica dell’energia, silenzio dopo la prima omissione, vittoria e permanenza dei pallini arancioni, sfondo bianco e punti colorati. Restano da calibrare la copertura e la leggibilità dei pixel sul display fisico.

## 1 dicembre · Energia, malattia e ritorno dallo Storm
Energia iniziale 100. In attività si spende un punto ogni 15 s, con un pallino a riposo per ogni punto mancante. Sotto 30 si dorme. In sonno i pallini sono bianchi, le bollicine grigie; si recupera 1 punto ogni 15 s. Un risveglio richiesto sotto soglia consente di restare svegli fino al prossimo consumo. Dopo 20 s di paura non calmata comincia la malattia. L’umore scende di 10 ogni 10 s di paura; durante la malattia il decremento coinvolge anche energia e nutrimento. Il primo punto inizia a cambiare all’ingresso in Malato, poi ne parte un altro ogni 10 s. Un bisogno vitale a zero causa la morte.
Nello Storm le particelle ritrovano singolarmente le orbite di Sveglio prima del cambio di stato, condividendo tempo, scie, centro, inclinazione e posizioni di riposo. In Unisono la popolazione sale a 2400 punti più quelli guadagnati: due quinti in figura e tre quinti in volo libero. Verificate nella preview compilata soglie, risveglio anticipato, tre cause di morte e continuità fra fotogrammi. La frequenza di aggiornamento dell’Unisono resta da misurare sul dispositivo.

## 3 dicembre · Recupero dalla paura
Dieci carezze distinte richiamano dieci gruppi. Ogni gruppo conserva la velocità di fuga e si riallinea con tempi individuali. Il decimo gesto riporta a Sveglio mentre gli ultimi individui completano la virata. Il tempo massimo di 20 s senza carezze riparte a ogni gesto; il metabolismo della paura continua. Il pannello tecnico mostra contatori, scadenze e soglie anche nella prova isolata del diagramma.

## 3 dicembre · Gesti, cure e prova di Unisono

La preview e il touchscreen usano lo stesso riconoscimento al rilascio. Dopo quattro tocchi, una carezza di almeno 270 ms con uno spostamento superiore a 40 pixel lascia il contatore a quattro. Il quinto tocco breve spaventa. In Malato ogni carezza stabilizza un individuo. Per la prova si richiedono almeno tre cure, aumentando il totale se sono stati colpiti più individui. Una volta guarito, lo sciame può giocare per recuperare il nutrimento.

Verificati nel motore WebAssembly i gesti, il recupero, un battito che porta il nutrimento da 12 a 14, il cambio del silenziamento e il rifiuto dell’invito durante il cooldown. In pagina sono stati verificati l’ingresso in Unisono dal diagramma e il ritorno alla sessione live. Sketch compilato per CoreS3. Il comfort della carezza e il suono dell’altoparlante richiedono una prova fisica.

## 3 dicembre · Forma iniziale a filamenti

Il corpo iniziale è una membrana cava con fasci ciano, verde acqua e oro tenue che si aprono ai lati. I tocchi agitano le correnti e al sesto la membrana si dissolve. Verificati il fotogramma WebAssembly a 320 × 240, il conteggio dei sei tocchi e il ritorno a Sveglio dopo la schiusa.

### Radici ancorate
Prima della schiusa il tocco deforma la membrana tra i due punti di attacco. Il confronto fra fotogrammi allo stesso istante, con e senza tocco, mostra la stessa immagine nelle due zone laterali. Al sesto tocco i filamenti cedono in successione. I frammenti partono sia dall’uovo sia dalle radici e raggiungono sul bordo inferiore le posizioni verso cui nuota lo sciame. Verificati il conteggio dei tocchi e il ritorno a Sveglio nel WebAssembly.

### Quattro bisogni e popolazione
Dopo la schiusa ogni 10 s il nutrimento cala di 1 anche durante il sonno e la malattia. Un individuo corrisponde a un punto, fino a 100. In Unisono le copie coreografiche sono temporanee. Un battito corretto dà 2 punti di nutrimento e lo Storm altri 5 entro il limite. Sotto 20 si entra in Malato, al termine dell’eventuale Unisono. Dopo la cura la finestra per nutrirsi è di 30 s. La carezza dà 5 di umore e 1 di socialità, la voce simulata dà 3 di socialità, un incontro 8. In Sveglio e Annoiato l’umore scende di 1 ogni 20 s e la socialità di 1 ogni 30 s. Lo Storm riuscito dà 6 di umore. Questi incrementi sociali e affettivi sono valori di prova. Energia e stress continuano a seguire i tempi dei rispettivi stati. Il pannello mostra la variazione effettiva di ogni bisogno e l’origine, compresi i cambi manuali.
