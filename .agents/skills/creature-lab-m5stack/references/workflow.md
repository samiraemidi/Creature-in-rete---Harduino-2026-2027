# Workflow tecnico e collaudo

Questa è una proposta di implementazione del laboratorio, non una parte prescritta dal brief.

## Due target, una sorgente

1. Target host: VS Code + PlatformIO Native + SDL2, M5GFX. Usa come riferimento l'esempio ufficiale https://github.com/m5stack/M5GFX/tree/master/examples/PlatformIO_SDL. Su macOS: Command Line Tools (`xcode-select --install`), SDL2 (`brew install sdl2`, se Homebrew presente); scegli `native_arm` per Apple Silicon nell'esempio o `native` per Intel. Verifica la build di esempio prima di integrare la creatura.
2. Target reale: Arduino IDE, board package M5Stack, modello confermato, M5Unified/M5GFX con versioni fissate e compatibili. Apri sketch `.ino` omonimo della cartella. Verifica, quindi carica via USB solo su richiesta. Docs: https://docs.m5stack.com/en/arduino/arduino_library e https://github.com/m5stack/M5Unified .
3. Usa stessi file di specie e algoritmo C++ per entrambe le build; implementa un adapter per clock, primitive grafiche, eventi, audio, persistenza e trasporto. Quando la piattaforma del docente è disponibile, studia il suo contratto e costruisci adattatori compatibili, senza toccare il firmware comune. Non usare SDL o API desktop nel codice della specie.
4. Per il rebuild automatico, usa un task/watch locale solo dopo aver verificato il comando di build host. Salva → build → restart del simulatore se la build riesce. Mantieni l'ultima build funzionante in caso di errore. I parametri editabili a runtime si applicano senza ricompilare; logica C++ e renderer richiedono rebuild.

## Pannello desiderato

Viewport 320×240, zoom intero, limitazione a 30 fps. Debug esterno con stato, contesto, bisogni, salute, tempo, eventi e FPS. Slider per valori sintetici continui (pitch/roll, accelerazione, mic, lux), pulsanti per i nove gesti filtrati, interazione mouse/touch con coordinate convertite nel display. Controllo tempo 1/5/10×, pausa, reset deterministico, seed, forzatura stato temporanea e separata dalla macchina a stati naturale; pulsanti vicini virtuali, messaggi, unisono. Modalità parametri live con intervalli/unità e reset ai valori iniziali. Confronti A/B/C con medesimo input e seed; preset e export dei parametri in formato leggibile. Audio simulato tramite host, disattivabile; vibrazione rappresentata da un indicatore esterno. Il debug e i controlli non devono apparire sul display normale.

## Test minimi per una prova

- Identità/forma: 320×240, fondo nero, no volti o testo, gamma RGB565 verificata sul dispositivo, forma leggibile nei diversi bisogni combinati; 30 fps target, misurati sul device.
- Dinamica: idle 60 s; stessa scena a frame rate diversi; recovery da evento e transizioni in prossimità delle soglie; nessun overflow, valori fuori range o frame bloccante.
- Gesti: un input alla volta, sotto/sopra soglia, durata minima, cooldown, ripetizione rapida; copertura e vibrazione testate solo sulle schede compatibili o con fallback dichiarato. Confronto di stimoli sintetici e tracce reali.
- Cura: tempo accelerato, decadimenti, pasti ravvicinati, sonno/risveglio, noia, spaventi, malattia, morte/rinascita, memoria e riavvio (solo ciò che è implementato; segnalare il resto).
- Rete: simulatori multipli con perdita, latenza e timeout; messaggi ignoti, limiti; prove reali con almeno due M5Stack. Unisono: congelamento bisogni, battito condiviso, ingresso tardivo, perdita origine, uscita e ripresa.
- Hardware: verificare sensibilità IMU/mic, coordinate touch, luminosità, audio, consumo, memoria/heap, FPS, RTC, ESP-NOW e persistenza. La preview host non certifica questi aspetti.

## Registrazione consigliata (LAB_NOTES.md)

```
Data / prova / versione:
Intenzione di design:
File cambiati e parametri (prima → dopo):
Input o seed di riproduzione:
Risultato osservato:
Verifica: mock | host eseguito | build ESP32 | dispositivo reale
Limiti, errori e decisioni aperte:
Prossima variante:
```

## Esempi di invocazione della skill

- «Genera tre varianti di una forma astratta, stessa grammatica, stesso seed.»
- «Rendi la risposta alla carezza più morbida senza modificare il nutrimento.»
- «Simula la perdita di socialità da sola a 10× e controlla la transizione di noia.»
- «Imposta la soglia e il cooldown dello spavento; fammi confrontare prima/dopo.»
- «Prepara i due file della specie per la piattaforma del docente e verifica la build Arduino.»
