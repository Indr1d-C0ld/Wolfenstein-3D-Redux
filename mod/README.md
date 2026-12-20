# Melchior · Sala delle lanterne

Dal progetto Wolf3D avvia `./strumenti/gioca.sh` e scegli lingua e partita. Il selettore grafico usa Zenity. Per cambiare lingua esci e riavvia. I quattro avvii sono disponibili anche da terminale, sostituendo it con en per l'inglese.

| Comando | Partita |
|---|---|
| `./strumenti/gioca.sh it base` | Menu della campagna WL6 |
| `./strumenti/gioca.sh it MEL01` | Stanza classica, luce uniforme |
| `./strumenti/gioca.sh it MEL02` | Stessa posizione, luce attenuata in profondità |
| `./strumenti/gioca.sh it MEL03` | Stessa luce con pavimento in lastre originali |

## Come giocare

Parti rivolto a est. Gira a sinistra, cerca la chiave dorata nella nicchia a nord e torna al centro. Vai verso est sotto i lampadari. Usa Spazio davanti alla porta, attraversala e cerca il comando dell'ascensore sulla parete di fronte. Nelle ali laterali trovi munizioni e tesori. Si tratta di una prova senza nemici. Usa le frecce per muoverti e Esc per il menu.

## Struttura

Il PK3 lanterne contiene tre mappe WDC3.1 impacchettate come PWAD con un marcatore e PLANES. L'area disegnata misura 23×17 celle dentro un piano 64×64. Le tre mappe condividono la geometria. Il terzo piano ECWolf assegna pavimenti e soffitti ed evita residui della schermata di caricamento. MAPINFO imposta DefaultLighting e DefaultVisibility a 256 e 8 nella classica, a 162 e 12 nelle altre. MEL03 usa anche il materiale MELSTONE. L'attenuazione dipende dalla distanza. Le lampade sono oggetti decorativi. Luce dinamica per lampada, ombre proiettate e generatore 005 restano esperimenti separati.

Il PK3 italiano sostituisce le stringhe tramite LANGUAGE, le intestazioni grafiche principali, l'HUD, la schermata di caricamento, la pausa, la guida e i finali dei sei episodi. Il motore seleziona enu in src/language.cpp, quindi il lanciatore carica l'overlay enu italiano per ultimo solo se richiesto. L'inglese resta quello di ECWolf. I testi usano apostrofi per le vocali accentate a causa dei font DOS. Le conferme Y/N mantengono i tasti del motore. La guida italiana sintetizza le istruzioni e aggiunge la stanza. Le pagine commerciali storiche si consultano nell'originale inglese. Restano in lingua originale voci, marchi, titoli musicali, alcune immagini e diciture interne del motore, in particolare nella configurazione tasti.

## Verifica

Esegui dalla cartella del progetto con la toolchain locale e Python 3 con Pillow e DejaVu Sans Mono Bold.

~~~bash
python3 mod/crea.py
python3 strumenti/prepara-vga.py
./strumenti/prova-mod.sh
~~~

Gli script ricostruiscono i due archivi, verificano il percorso sulla griglia, avviano otto sessioni SDL senza finestra con profilo labtest e analizzano le catture locali in .re. Nessun dato WL6 viene impacchettato. Confronta la scena escludendo il ritratto animato nelle misure sull'HUD. Il controllo della griglia non sostituisce il percorso nel motore. Verificare a mano partita completa, salvataggi, audio reale, testi di fine episodio e navigazione nei sottomenu.
