# Laboratorio VGA · Orchestra 004

Confronto, nella stessa posa e allo stesso istante, fra una stanza in modalità classica neutra e la stessa stanza con effetti opzionali. Tutto gira aprendo `index.html`: niente backend, niente rete, niente dipendenze, niente telemetria.

**Copia integrata da Codex** · Il selettore nella sezione Pianta importa i file della 005. La prova A/B/A usa sempre la stanza di riferimento. Per la versione pubblica vedi il [progetto principale](../README.md).

I numeri storici di questo README vengono da `node test/run.mjs` sul campione sintetico. Non sono misure di ECWolf.

## Avvio

Aprire [index.html](index.html) dal disco. Gli script sono classici, la mappa è nel codice e `data/mappa.json` è il file di scambio: non serve un server e non c’è alcun `fetch`.

Prova ripetibile, solo Node, dalla cartella `004-vga`:

```text
node test/run.mjs
```

Scrive `risultati/prove.json` e termina con codice 0 solo se tutte le asserzioni passano.

## Cosa si vede

Alla partenza la camera è al centro della cella di spawn, direzione est.

- Nicchia sul lato nord, con fondo e stipiti propri.
- Pilastro 2×2 che copre la luce verso il muro alle sue spalle.
- Porta a chiave unica, in fondo alla stanza.
- Chiave e targa di segnaletica, entrambe escluse dalla rimappatura.
- Parete di controllo sul lato sud, fuori dal raggio della lampada.
- HUD basso 40 pixel, escluso dalla rimappatura.

La pianta a destra della pagina (sotto, su schermi stretti) legge lo stesso `wolf.piano.v1`. Il cono grigio è la vista dalla partenza, quello chiaro è la camera attuale.

## Controlli

| Azione | Tastiera | Pulsante |
|---|---|---|
| Avanti | W, freccia su | Avanti |
| Indietro | S, freccia giù | Indietro |
| Trasla a sinistra | A | Sinistra |
| Trasla a destra | D | Destra |
| Ruota a sinistra | Q, freccia sinistra | Ruota sinistra |
| Ruota a destra | E, freccia destra | Ruota destra |
| Posa iniziale esatta | R | Ripristina posa |

A e D non sterzano: spostano la camera sul piano, a sinistra e a destra rispetto allo sguardo. La posa iniziale è esatta (`x` e `y` a `.5`, direzione cardinale), non un’approssimazione del percorso fatto.

Le due viste usano sempre la stessa posa e lo stesso tempo di scena. A è la classica, con gli effetti forzati spenti. B segue gli interruttori. «Ferma l'istante» blocca il tempo; «Istante zero» lo riporta a 0, dove il lampo vale zero.

## Effetti

Intensità neutra = 128. A 128 la tabella di rimappatura verso la palette attiva è l’identità, indice per indice. Gli altri valori cercano il colore di palette più vicino dopo la scala `intensità / 128`. Nessun filtro CSS sul framebuffer: l’ingrandimento 2× è nearest-neighbor, un blocco uniforme per ogni pixel logico.

Ordine, solo sui texel di muro non protetti:

1. **Distanza.** Scurisce in base alla distanza perpendicolare. Sul pavimento e sul soffitto usa la distanza di riga rispetto all’orizzonte.
2. **Luce locale.** Aggiunge chiarezza se il punto è nel raggio della lampada (`extensions.lightRadius`, 11 celle). Non consulta l’occlusione.
3. **Ombra da occlusione.** Dipende dalla posizione della lampada. Se la luce locale è accesa, toglie il contributo appena aggiunto. Poi scurisce. Con l’interruttore spento il raggio di occlusione non parte. Pavimento e soffitto non ricevono né luce locale né ombra: non hanno un punto di superficie verticale.
4. **Lampo.** Impulso `sin` del tempo di scena, periodo 2,2 s, solo la semionda positiva. A tempo 0 è nullo. I test usano tempo 0 oppure 0,55.

HUD, sprite della chiave e segnaletica sono disegnati dopo la rimappatura e non la usano.

## Asset

All’apertura l’indicatore dice che palette e texture sono un campione sintetico originale, non WL6. La somma della palette è mostrata per riconoscerlo.

Selettori locali, facoltativi:

- `gamepal.dac`: 768 byte, 256 terne RGB da 0 a 63. Ogni canale diventa `Math.floor(v * 255 / 63)`.
- `pareti.idx`: 434176 byte, 106 pagine da 4096. L’indice è `pagina * 4096 + x * 64 + y`. Si sceglie la pagina (0–105) e la si può assegnare a muro, nicchia, porta, pilastro, controllo o segreto.

Se la dimensione o l’intervallo non tornano, lo stato precedente resta e compare l’errore. I byte non vengono salvati né inviati.

Questo contratto da 106 pagine non è il conteggio dei 120 piani da 4096 celle verificato dalla fase 003, e la palette sintetica non è quella incorporata nel programma DOS.

## Mappa

`data/mappa.json`, schema `wolf.piano.v1`. Il browser usa lo stesso oggetto prodotto da `js/mappa.js`, perché `file://` non può leggere il JSON. Il test fallisce se il file e il generatore divergono.

Origine a nord-ovest, `x` a destra, `y` in basso, `tiles[y][x]`, 64 stringhe da 64 caratteri. `#` muro, anche sul perimetro. `.` pavimento. `D` una sola porta a chiave. `S` ingresso segreto. `X` arredo solido. Spawn, chiave, obiettivo, uscita e entità stanno su pavimento e non coincidono. Le entità `ammo`, `health`, `enemy`, `reward`, `decor`, `light` non bloccano la verifica geometrica. Quantità e `costAmmo` sono interi positivi. I rettangoli delle stanze hanno origine inclusa e dimensioni in celle: coprono `[x, x+w) × [y, y+h)`.

`extensions` (ignorabile dalla 005) elenca il raggio della lampada, le celle della parete di controllo, i muri della nicchia e la cella della segnaletica. Il seme 42 è nel contratto; la geometria di questa consegna è scritta nel generatore, non sorteggiata.

La pianta e la vista 3D funzionano senza la fase 005. La 005 dovrà occuparsi di raccolta, porta, costi e passi di gioco. Qui la porta e il segreto sono solidi per la camera, e il test di connessione li tratta come attraversabili solo per controllare che il disegno non sia un labirinto chiuso.

## Prove eseguite

Ambiente registrato in `risultati/prove.json`: Node v22.24.0, linux x64, 2026-12-20T10:22:31Z, campione sintetico. 55 prove, tutte ok. Posa di test `(5.5, 5.5)` verso est, tempo di scena 0 per il confronto luce. Scala del canvas finale: 2 (640×400).

Sul canvas finale, sola luce locale contro la classica:

| Misura | Valore | Atteso |
|---|---:|---|
| Pixel RGB fuori palette | 0 | zero |
| Differenze A/A di ritorno | 0 | zero |
| Differenze A/B nell’area illuminata | 11208 | positivo |
| Differenze sull’HUD | 0 | zero |
| Differenze sul campione di controllo | 0 | zero |
| Differenze sulla chiave | 0 | zero |
| Differenze sulla segnaletica | 0 | zero |

Presenza nel buffer 320×200, prima dell’ingrandimento: nicchia 2284, porta 49, pilastro 676, controllo 367, chiave 267, segnaletica 144, pixel nel raggio della lampada 3647. La porta è lontana e quindi piccola; ci si avvicina con la camera.

Tempi di un fotogramma completo (vista A, vista B con tutti gli effetti, due ingrandimenti), 40 frame di riscaldamento, poi 160:

| | ms |
|---|---:|
| Mediana | 4,755 |
| p95 | 6,015 |
| Min | 4,348 |
| Max | 10,404 |

Il pulsante «Misura mediana e p95» ripete la stessa misura nella pagina, sul motore del browser. Quei numeri non sono stati copiati in questo file: qui vale solo la corsa Node archiviata.

### Leggibilità

Dalla partenza si distinguono il fondo della nicchia, il pilastro, la chiave, la targa e, sul bordo destro, la parete di controllo con il mirino. L’HUD resta piatto quando si accende la sola luce. Il lampo, a tempo 0,55, cambia il mondo e non l’HUD.

### Artefatti

- Luce e ombra sono costanti su tutta la colonna di muro: è il raycasting classico, non una luce per texel.
- Pavimento e soffitto prendono solo distanza e lampo.
- La porta, da lontano, è una striscia stretta.
- Il muro subito a sud del pilastro è nel raggio e, con la sola luce, si schiarisce anche se il pilastro sta in mezzo. L’ombra, interruttore a parte, toglie quel contributo. È voluto: i quattro interruttori sono indipendenti.
- Nessun filtro CSS. I blocchi 2×2 del canvas finale sono uniformi.

### Ambiente e prove mancanti

La corsa è Node sul campione sintetico, non un DAC o un IDX reali e non il renderer del port. Mancano: il binario ECWolf, i file commerciali del committente, una prova fotografica, la logica di gioco della 005. La validazione dei file rifiuta un DAC corto, un byte sopra 63 e un IDX della lunghezza sbagliata, e in quei casi conserva lo stato; non è stata eseguita su un `gamepal.dac` vero.

### Campione sintetico e file reali

I risultati sopra sono sintetici. Se si caricano i file locali, l’indicatore cambia e la prova nella pagina usa quella palette e quelle pagine, ma non aggiorna `risultati/prove.json`. I file restano sulla macchina di chi li sceglie.

## Fattibilità ECWolf

Revisione indicata: `8fbaf4e47c2e0314840bed557287bd505c80d7ce`.

Quel commit è il riferimento Orchestra per caricare in locale MAP01 dell’edizione WL6 Activision. Questo laboratorio non lo compila, non lo avvia e non gli attribuisce mediana, p95, differenze o la palette sintetica. L’integrazione nativa resta da collaudare su una macchina che abbia i dati di gioco legali.

### Funzioni del laboratorio

Solo browser, su una mappa Orchestra originale:

- framebuffer a indici 320×200 e presentazione nearest-neighbor;
- confronto A/B a posa e tempo fissi;
- tabella di rimappatura con identità a intensità neutra;
- distanza, luce locale, ombra da occlusione, lampo, come interruttori indipendenti nell’ordine sopra;
- pianta `wolf.piano.v1`.

### Opzioni del mod da verificare sul port

Dopo una conversione, non inclusa qui, della stanza in una mappa accettata da quel binario:

- verificare se esistono già fading di distanza, un attore luce che il raycaster consulta, un’ombra di occlusione e un flash;
- non assumere che i quattro interruttori esistano come cvar con questi nomi;
- HUD, chiave e segnaletica andrebbero marcati per restare fuori da qualunque shade table, se il port ne ha una.

### Possibili modifiche al renderer

Da leggere sul sorgente di quella revisione, in locale, non da questo browser:

- il punto in cui una colonna campiona la parete e scrive il framebuffer;
- se esiste già una shade table (il Wolf DOS classico è piatto; molti port ne aggiungono una dopo);
- applicare la LUT lì, con la riga neutra identica alla palette caricata dal gioco;
- escludere status bar, sprite della chiave e un flag sui muri di segnaletica;
- l’occlusione è un secondo raggio 2D lampada→hit, una volta per colonna.

### Come confrontare una stanza equivalente

1. Compilare quella revisione e puntarla ai dati WL6 locali. Non metterli in questo progetto.
2. Ricostruire nicchia, pilastro, porta, chiave e parete di controllo in una mappa del port. Il JSON non è ancora un PK3.
3. Stessa cella di spawn, stessa direzione cardinale, FOV il più vicino possibile a 0,85 di semipiano.
4. Catturare il framebuffer software, senza post-process del driver.
5. Confrontare a vista: nicchia, pilastro, porta, chiave, controllo, HUD non scurito.
6. Se si contano pixel, contarli sul framebuffer del port. Non riusare la tabella di questo README.

## File

| Percorso | Ruolo |
|---|---|
| `index.html` | Pagina |
| `css/lab.css` | Impaginazione |
| `js/*.js` | Motore, pianta, prove, interfaccia |
| `data/mappa.json` | Scambio con la 005 |
| `test/run.mjs` | Prova ripetibile |
| `risultati/prove.json` | Esito misurato |
