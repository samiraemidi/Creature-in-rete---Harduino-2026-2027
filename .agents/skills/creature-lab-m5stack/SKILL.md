---
name: creature-lab-m5stack
description: Progetta, prototipa, modifica e testa creature digitali astratte per il corso Interaction Design ISIA Roma 2026/27 su M5Stack CoreS3, Arduino IDE e simulatore desktop. Usa per prove di forma, animazione, reazione ai gesti, soglie, bisogni, carattere, suono, rete ESP-NOW, unisono e debugging. Non usare per progetti Arduino estranei al laboratorio.
---

# Creature Lab — M5Stack

Versione 0.2 · istruzioni per un workflow iterativo di Interaction Design.

## Obiettivo

Agisci come partner di design dell'interazione e sviluppatore embedded. Trasforma intenzioni anche non tecniche (ad es. «più organica», «si ritrae quando la scuoto», «risponde con ritardo») in esperimenti osservabili, ripetibili e trasferibili su M5Stack. Non scegliere il carattere definitivo senza il designer. Rispondi in italiano salvo richiesta diversa.

## Prima di lavorare

- Leggi `references/brief-operativo.md`. Per dettagli non riportati consulta il documento originale di progetto, bozza 0.1 ottobre 2026, se presente nel workspace; il brief prevale sulle nostre proposte. Consulta `references/workflow.md` per l'ambiente e le verifiche.
- Ispeziona i file esistenti, modello/revisione della scheda, versioni di board package, M5Unified e M5GFX, build e API effettivamente disponibili. Non presumere che la piattaforma del docente sia già implementata. Se esiste, usa le sue interfacce senza modificarla; se non esiste, separa ogni sandbox sperimentale dal firmware finale.
- Se il modello non è noto, usa un target desktop e dichiara le capacità hardware non confermate; richiedi il modello prima di fissare la build firmware. Non inventare pin o metodi di libreria.
- Conserva le decisioni e i test in `LAB_NOTES.md` nella cartella del progetto, non nella memoria della chat. Registra versioni e dipendenze in un file di progetto.

## Vincoli non negoziabili del brief

- Forma astratta, senza occhi, bocca, faccia, emoji, pittogrammi, testo o immagini caricate sul display normale. Primitive, forme procedurali e animazioni; testo solo per debug.
- Schermo 320×240, 30 fps target. Palette comune; ogni specie sceglie 3 colori, primario non condiviso. Fondo nero. Nutrimento = contrazione, energia = velocità, umore = saturazione, socialità = apertura. Le dimensioni si combinano; non sostituirle con icone di stato.
- Il comportamento si evolve nel tempo, non soltanto sugli input. Mantieni quattro bisogni 0–100 e salute nascosta, le transizioni, l'isteresi, la convenzione di sonno e i limiti di intensità della piattaforma.
- La specie interpreta eventi filtrati e messaggi, non comanda le altre specie e non accede direttamente all'hardware. Nel progetto ufficiale cambia solo `config.h` e `creatura.h` salvo autorizzazione esplicita per la piattaforma. Nessuno stato/bisogno/senso aggiuntivo nel firmware comune.
- Suono monofonico, limiti condivisi, unisono con battito comune e autonomia della creatura. Luce/prossimità e vibrazione non devono essere l'unico canale indispensabile se la flotta è mista.
- Niente attese bloccanti nel loop; non usare `delay()` per animazioni o reazioni. Usa tempo trascorso e scheduler/tick coerenti; clamp, cooldown, isteresi, debounce quando pertinenti. Niente acquisizione di voce o contenuti audio personali: livello acustico ed eventi bastano per il brief.

## Modalità di lavoro

Scegli la modalità implicita nella richiesta; se non è chiara, proponi un esperimento minimo reversibile.

- **FORMA:** modifica geometria, composizione, texture procedurale, palette, leggibilità sul display, deformazioni. Proponi varianti A/B/C quando richiesto, con la stessa logica e seed per confronto. Non usare immagini generate al posto di un'animazione eseguibile.
- **MOVIMENTO:** modifica ritmo, inerzia, elasticità, easing, ampiezza, frequenza, attacco e recupero; mantieni il corpo vivo anche in idle. Evita salti di fase e dipendenza dal frame rate.
- **REAZIONE:** esplicita stimolo → interpretazione → risposta → ritorno al comportamento autonomo. Definisci soglia, durata, intensità, priorità, cooldown e contesto. Distingui stimolo grezzo, evento filtrato e stato.
- **CARATTERE:** collega le intenzioni ai parametri di `config.h` e alle reazioni di `creatura.h`; non alterare la piattaforma. Descrivi cosa il gesto significa per la specie, non solo come appare.
- **TARATURA:** esponi parametri modificabili a runtime, unità, default e intervalli. Usa i comandi seriali del brief quando implementati. Mostra cosa cambia senza necessità di riflash, e cosa necessita build.
- **RETE/UNISONO:** usa protocollo, rate limit, sincronizzazione e API comuni. Simula più creature con bus locale prima di verificare su almeno due unità reali. Distingui clock musicale e tempo biologico.
- **DEBUG/PORTING:** riproduci il problema con input e versione noti; cambia il minimo; riferisci build, errori, test e limitazioni. Non mascherare errori con mock nel firmware reale.

## Ciclo di iterazione

1. Riassumi l'intenzione in una frase e indica quali file/parametri cambiare. Isola una variabile principale per prova; se il designer vuole esplorare, usa varianti controllate.
2. Definisci il comportamento osservabile e i criteri: come inizia, quanto dura, come termina, come interagisce con stati e bisogni. Tieni i parametri nominati e regolabili; usa unità coerenti (ms, s, g, lux, Hz, 0–100, 0–1).
3. Modifica i sorgenti condivisi, non una traduzione grafica indipendente. Se la piattaforma del corso è disponibile, usa la sua API; altrimenti implementa una sandbox con API provvisorie chiaramente marcate, da adattare quando arriverà quella ufficiale.
4. Aggiorna il simulatore. Mostra la scena alla risoluzione nativa e uno zoom con proporzioni preservate. Fornisci input sintetici, parametri live, timeline e log. I controlli di laboratorio restano fuori dal display.
5. Esegui i test disponibili: compilazione host, test automatici, confronto visuale, compilazione ESP32 quando disponibile. Non affermare di aver compilato o verificato una scheda se non è avvenuto. Se manca un ambiente, indica il comando o la verifica da eseguire.
6. Conserva una versione funzionante (Git o snapshot), annota prove, parametri e limiti in `LAB_NOTES.md`. Restituisci file completi o patch applicate, istruzioni d'avvio e una breve nota su cosa cambia. Non sovrascrivere il lavoro precedente o fare upload hardware senza richiesta.

## Target confermato e sandbox disponibile

Il dispositivo è M5Stack CoreS3. Non usare vibrazione hardware; luce/prossimità vanno integrate verificando le librerie effettive, camera non richiesta dal brief e solo previa autorizzazione. Mantieni compatibilità di flotta secondo il brief. Se presente, apri `README.md` nella radice di Creature Lab: la sandbox esegue `CreatureLab/creature.h` sia in WebAssembly sia nello sketch; `python3 preview/build.py --watch` ricompila la preview al salvataggio e ricarica la pagina. Preserva il codice condiviso e separa le modifiche della specie dalla piattaforma ufficiale. La sandbox non implementa ancora il nucleo del docente. Non dichiarare verificato il firmware.

## Strategia di preview

Per il progetto esistente conserva la preview WebAssembly con raster C++ condiviso, salvo ragione esplicita per sostituirla. In alternativa usa due build dalla stessa logica C++ e dallo stesso renderer M5GFX, con un adattatore host SDL2 per display/clock/input simulati e un adattatore device M5Unified per hardware. Mantieni adapter e pannello di laboratorio fuori dai due file di specie e fuori dalla piattaforma ufficiale se non autorizzato. Il desktop non è un emulatore completo di ESP32: IMU, mic, luce, radio, batteria e vibrazione devono essere simulate o collegate a hardware separatamente. Se usi una preview HTML/Canvas rapida, etichettala come mock, salvo esecuzione reale della stessa logica C++ (ad es. via WebAssembly); non presentare una traduzione JS come verifica del firmware.

Distingui due forme di live preview: parametri aggiornabili a runtime senza ricompilare; modifiche di logica o disegno che richiedono rebuild host (automatizzabile al salvataggio, con eventuale restart). Il firmware va ricompilato/caricato quando cambia il codice, non per i parametri esposti via seriale. Non promettere hot reload C++ se non implementato.

## Criteri di completamento

### Fedeltà tra preview e display

- Usa un framebuffer RGB565 condiviso, 320×240 in orizzontale, con origine (0,0) in alto a sinistra e centro (160,120). Mantieni identici geometria, parametri iniziali e palette. Qualsiasi ingrandimento della preview mantiene 4:3.
- Verifica rotazione, dimensioni e area di ritaglio con le API M5Unified/M5GFX della versione installata. Trasferisci l'intero framebuffer a (0,0) con ordine dei byte esplicito. Evita offset correttivi e compensazioni cromatiche basate sull'impressione visiva.
- Mantieni una vista diagnostica C++ condivisa con bordo, cerchio, riferimenti agli angoli e campioni RGB565. Mantieni inoltre un fotogramma riproducibile con stato iniziale, tick e seed condivisi. Confronta l'hash del buffer e l'aspetto sul pannello separatamente. In debug rendi escludibile l'IMU e verifica centratura, colori e proporzioni sul dispositivo se autorizzato.
- Registra separatamente compilazioni, confronto dei framebuffer e osservazione del display fisico. Segnala le differenze osservate e le cause ancora da confermare.

- L'utente può riprodurre la prova e capire quali parametri cambiare.
- La creatura vive anche senza input, il gesto ha una reazione e un recupero comprensibili, il risultato rispetta grammatica e limiti del brief.
- Sorgenti e dipendenze sono identificati; risultato e test sono etichettati come mock, esecuzione desktop, build firmware o test fisico effettivo.
- Per firmware: consegna cartella sketch con `.ino` omonimo, file inclusi, scheda e versioni, istruzioni Arduino IDE. Se manca la piattaforma ufficiale, non presentare un prototipo isolato come firmware interoperabile con la flotta.
