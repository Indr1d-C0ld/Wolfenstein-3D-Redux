# Orchestra · 005 · Generatore di piani

Livello originale 64 × 64 preparato prima dell'avvio. Serve Node.js 26. Tutti i moduli sono ESM e usano solo la libreria standard. Dalla cartella `005-generatore/` eseguire

```sh
node genera.mjs --seed 42 --out prova
node valida.mjs prova/mappa.json
node --test
node lotto.mjs
```

La prima istruzione crea la cartella e scrive o sovrascrive `mappa.json` e `anteprima.svg`. Alla 004 basta il JSON UTF-8. Il validatore stampa il certificato JSON su stdout. Per conservarlo si può aggiungere `> prova/certificato.json`. Errori di lettura, parametri non validi, mappe respinte e lotti con fallimenti producono stato diverso da zero. Gli esempi pronti sono in [42](esempi/42/anteprima.svg) e [43](esempi/43/anteprima.svg).

## Parametri

| Campo | Valori interi ammessi | Predefinito |
|---|---|---|
| `--seed` | 0…4294967295 | obbligatorio |
| `config.version` | 1 | fisso |
| `--density` | 0…100 | 35 |
| `--costAmmo` | 1…8 | 3 |
| `attempt` | 1…16 | primo valido |

Esempio con premio più caro e senza oggetti cosmetici

```sh
node genera.mjs --seed 43 --out austero --density 0 --costAmmo 8
```

L'API `generate(seed, options)` accetta i tre campi della configurazione, con valori predefiniti per quelli omessi. Il file prodotto include sempre tutti e tre. La v1 rifiuta parametri di configurazione sconosciuti. Ogni tentativo usa il seme richiesto. Al sedicesimo fallimento la diagnosi riporta il seme e tutte le cause.

## Dal grafo alle celle

1. `plan` assegna i ruoli su una griglia astratta 4 × 4. Ingresso e deposito della chiave stanno su vertici opposti di un anello. Due espansioni su frontiera con archi aggiuntivi variabili collegano i settori. Una sola coppia di guardiole li unisce con D. Il segreto è una foglia prima di D. L'uscita è una foglia collegata solo alla sala dell'obiettivo.
2. `build` sceglie una rotazione e stanze larghe e alte 7, 9 o 11 celle. I corridoi ortogonali larghi una cella attraversano le fasce libere fra le sale. Il punto obiettivo occupa la soglia interna verso l'uscita. I collegamenti dichiarati in `links` sono un'estensione facoltativa per ispezione.
3. Le guardiole hanno due coppie di arredi solidi nei quadranti opposti, uno o due nemici accanto alla copertura e possibili cure. I depositi offrono munizioni, cure e una coppia di arredi. La sala obiettivo ha un nemico, l'uscita una cura. L'ingresso ha 24 colpi adiacenti alla partenza. Ogni stanza offre sei occasioni di inserire luci o decorazioni su celle ancora libere, ciascuna con probabilità `density/100`.
4. La generazione controlla ogni candidato. La CLI rilegge in memoria il JSON canonico e lo ricontrolla prima di disegnare la polilinea.

### Determinismo

Tre istanze di Mulberry32 usano aritmetica a 32 bit. Lo stato iniziale è `seed XOR imul(attempt, 0x9e3779b9) XOR tag`. Il tag 1 governa grafo, forma e coperture, il 2 incontri e risorse, il 3 luci e decorazioni. Le scelte usano array percorsi in ordine esplicito. Ogni stanza riceve prima gli incontri e poi i cosmetici, senza riutilizzare le celle occupate. Variare la densità lascia invariati i due flussi precedenti.

`formato.mjs` condivide esclusivamente controlli di formato e utilità. La serializzazione ordina ricorsivamente le chiavi per unità UTF-16, conserva l'ordine degli array e usa JSON.stringify per stringhe e primitivi. SHA-256 opera sui byte UTF-8 canonici senza il ritorno a capo finale del file. I dati non contengono orari.

## Contratto e certificato

Schema `wolf.piano.v1`, generatore `1.0.0`. Origine nordovest, x verso est, y verso sud, indici 0…63. `tiles[y][x]` usa # per il muro e il bordo, . per il pavimento, X per un solido, D per l'unica porta a chiave e S per l'unico accesso segreto libero. Rettangoli con origine inclusa ed estremi superiori esclusi. Le entità occupano punti distinti sul pavimento. Le quantità e i costi sono interi positivi rappresentabili esattamente entro il limite sicuro di JavaScript.

`valida.mjs` si può usare senza generatore, lotto o SVG. Controlla il profilo specifico della 005, più stretto dello schema di scambio. Richiede anche i sei ruoli, una scorta adiacente, il premio unico dietro S prima di D e tutte le celle calpestabili connesse a missione sbloccata. Ignora `links` e calcola i cammini sulle celle finali, compresi gli arredi.

- Con D chiusa e S disponibile, la partenza deve raggiungere chiave, S e premio, lasciando isolati obiettivo e uscita. Con S chiusa la missione resta possibile ma il premio è isolato. S deve avere un solo vicino sul lato della missione. Rimuovendo l'obiettivo, anche con entrambe le porte libere, l'uscita diventa irraggiungibile.
- `alternative.first` collega ingresso e chiave a D e S chiuse. Si elimina una cella `cut` di un tratto stretto con tre sezioni consecutive fra muri paralleli. `alternative.second` documenta il collegamento superstite. I due percorsi possono condividere tratti.
- `path` è il percorso verde. La BFS usa posizione, chiave permanente e obiettivo, con quattro stati per cella. Passi ortogonali, ordine di visita est, sud, ovest, nord. D richiede la chiave e l'uscita richiede entrambi i flag. Si include una breve andata e ritorno per la scorta se necessario. La lunghezza conta gli spostamenti, senza garanzia di minimo globale.
- **Conserva** segue `path` senza S. **Acquista** inserisce alla prima visita alla chiave `excursion` fino al premio e il ritorno inverso alla chiave, quindi riprende la stessa missione. Il rombo costa `costAmmo` colpi. La linea rosa mostra l'andata. La blu tratteggiata indica il ramo alternativo. Nei tratti comuni i colori possono sovrapporsi.
- `save` e `buy` riportano passi, munizioni raccolte e residue, nemici affrontati, cure raccolte e prezzo pagato. Si parte con zero colpi. Ogni nemico incontrato sulla propria cella costa un colpo al primo passaggio. Ogni simulazione ha un insieme separato di celle già trattate. Un saldo negativo invalida il piano. Le cure si sommano a titolo informativo. Il premio è un trofeo facoltativo senza effetti persistenti.

Questo modello verifica due itinerari concreti. Non cerca ogni possibile strategia di spesa e non simula mira, danni, visibilità, intelligenza artificiale o movimento degli avversari. La garanzia è logica e riguarda le celle.

## Prove e varietà

**Obiettivo atteso** per i semi 0…999 con parametri predefiniti, 1.000 piani validi e riproducibili.

**Risultati eseguiti con Node 26.13.0** in [lotto.json](lotto.json). Due generazioni e due convalide dei JSON riletti per seme, 1.000 successi, zero fallimenti, massimo un tentativo, 1.000 hash distinti e zero divergenze. Il digest aggregato usa gli hash distinti in ordine di prima occorrenza separati da LF. Il seme stesso contribuisce all'hash.

| Percorso | Minimo | Media | Massimo |
|---|---:|---:|---:|
| Conserva | 110 | 135,007 | 183 |
| Acquista | 195 | 241,067 | 366 |

`lotto.mjs` contrae le stanze e trova i corridoi connessi fuori dai rettangoli, ignorando `links`. Ha rilevato 244 insiemi distinti di archi con vertici numerati e 31 profili di grado ordinati. La prima misura può distinguere grafi isomorfi. Gli istogrammi completi sono nel rapporto.

- Cicli indipendenti (archi meno vertici più uno) da 1 a 4, rispettivamente 183, 335, 322 e 160 piani.
- Gradi da 1 a 4, rispettivamente 4.033, 5.703, 5.577 e 687 stanze.
- Da 3 a 6 rami terminali (foglie) e da 3 a 9 biforcazioni o incroci (grado almeno 3) per piano.

`piano.test.mjs` comprende 30 test con casi negativi costruiti sulle celle, ripetizioni delle raccolte, configurazioni limite, indipendenza cosmetica, riproduzione degli esempi e fallimento simulato di tutti i tentativi.

### Cinque semi da provare

| Seme | Cosa verificare | Passi conserva / acquista |
|---:|---|---:|
| 0 | Un ciclo e sei foglie | 114 / 218 |
| 3 | Deviazione lunga al premio | 180 / 354 |
| 6 | Quattro cicli e tre foglie | 117 / 217 |
| 42 | Tre colpi di differenza senza scontri sul tracciato | 147 / 243 |
| 43 | Un nemico aggiuntivo sulla deviazione | 114 / 204 |

## Integrazione successiva

La 004 può leggere `esempi/42/mappa.json` e `esempi/43/mappa.json` e confrontare il disegno con le anteprime. La conversione PK3, l'associazione dei tipi agli oggetti del motore e la prova giocabile su ECWolf restano da realizzare. Il pacchetto è autonomo e non include dati WL6, patch o accessi di rete.
