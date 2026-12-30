# Scrivere una mod per Officina

[English version](MODDING.md)

Una mod è una cartella. Dentro ci sono immagini, suoni, palette, mappe, regole e dialoghi che coprono quelle del gioco, senza toccarne i file. Non serve compilare niente e non si scrive codice: bastano un programma di disegno e un editor di testo.

![La pagina delle mod](images/059-mod.png)

## In due minuti

1. Dal titolo apri **Mod** e premi `N`: il gioco crea `mia-mod-1`, con tutto ciò che serve già al suo posto.
2. Premi `C`, scegli un gruppo di materiali e premi `Invio`: il gioco ne copia i file, col nome giusto.
3. Premi `O` per aprire la cartella, ritocca ciò che vuoi e mettilo nella tua mod.
4. Torna alla pagina, premi `R` per rileggere, accendi la mod con `Invio` ed esci con `Esc`.

Le mod stanno in `~/.local/share/Officina/stanza042/mod` su Linux e in `%APPDATA%\Officina\stanza042\mod` su Windows. Per installare quella di un altro si copia lì la sua cartella.

| Tasto | Che cosa fa |
|---|---|
| `Su` `Giù` | scelgono la mod |
| `Invio` | accende o spegne |
| `Pag su` `Pag giù` | cambiano l’ordine: se due mod toccano la stessa cosa vale **quella più in basso** |
| `N` | crea una mod da cui partire |
| `C` | mostra i materiali del gioco e li copia |
| `O` | apre la cartella |
| `R` | rilegge le cartelle dopo una modifica |
| `Esc` | torna al titolo e applica le scelte |

## Com’è fatta la cartella

~~~text
mia-mod-1/
  mod.txt              nome, autore, versione, descrizione
  regole.txt           le misure di armi, nemici, ambiente, fisica e vita del complesso
  voci.txt             ciò che i soldati si dicono
  immagini/            PNG, più ancore.txt
  suoni/               WAV
  palette/             .pal o .gpl
  mappe/               le mappe dell’editor
~~~

Serve solo ciò che si cambia: una mod può avere anche una sola immagine.

### mod.txt

~~~text
nome Edera
autore Officina
versione 1.0
gioco 0.59.0
richiede un-altra-cartella
descrizione I muri di mattoni sono stati lasciati a se stessi.
~~~

`gioco` è la versione minima di Officina: con una più vecchia la mod non si accende. `richiede` è il nome della cartella di un’altra mod, che deve essere accesa e stare più in alto. Le righe che cominciano con `;` non contano.

### Immagini

PNG normali, a colori pieni o con tavolozza, non interlacciati. **Il nome del file è quello dell’immagine da coprire**: `mattone.png`, `arma.fucile.ferma.png`, `n.guardia.fermo.0.png`.

- **Superfici, icone ed effetti** tengono le misure dell’originale. Muri, pavimenti e soffitti sono 128 × 128.
- **Armi in mano, oggetti e nemici** possono cambiare misura, fino a 1024 × 1024.
- **I colori diventano quelli della palette del quartiere**: ogni punto prende il più vicino. Oltre 250 colori per immagine i più simili si fondono.
- **La trasparenza** è sì o no: sotto la metà il punto è vuoto. Nelle superfici un punto vuoto diventa nero.
- **`ancore.txt`** dice il punto in cui l’immagine si appoggia, in punti dall’angolo in alto a sinistra: `arma.fucile.ferma 92 229`. Con `luce` in fondo la figura brilla al buio. Se manca vale l’ancora dell’originale, in proporzione.

![I materiali del gioco, con l’anteprima e il nome di ogni immagine](images/059-materiali.png)

### Suoni

WAV a 16 bit, a una o due voci, di qualunque frequenza: `sparo_fucile.wav`, `porta.wav`. Il gioco li porta a una voce e a 32.000 Hz.

Uno sparo ha più riprese (`sparo~1.wav`, `sparo~2.wav`) e a volte una versione da lontano (`sparo_fucile.lontano.wav`). Chi copre `sparo.wav` le copre tutte: si sente sempre il tuo file. Si può anche coprire una ripresa sola. `sparo_nemico.wav` vale per tutti i nemici; `nemico_pistola`, `nemico_mitra` e `nemico_fucile` per chi porta quell’arma. Lo stesso per le ricariche: `ricarica.wav` copre l’intero gesto di ogni arma, i `mec_*.wav` (sgancio, innesto, cartuccia, otturatore) un momento solo.

### Palette

Una per quartiere: `castello`, `bunker`, `officine`, `cisterne`, `scalo`, `fonderia`, `quartieri`. Va bene un `.gpl` di GIMP o un `.pal` di 768 byte.

Le immagini cercano nella palette il colore più vicino al loro. Tingere tutto di azzurro quindi cambia poco: ciò che conta è **quali colori ci sono**. Togliendo i rossi, i mattoni diventano bruni; lasciando solo i grigi si ottiene il bianco e nero.

![La stessa sala con la mod Cinegiornale](images/059-cinegiornale.png)

### Mappe

I file `.map` dell’editor, che il gioco salva in `mappe/`. Quelli di una mod accesa compaiono in **Un livello solo**, alla voce Luogo.

Sono file di testo e si possono scrivere anche a mano. Il gioco li controlla prima di usarli, e rifiuta quelli che non rispettano questi limiti:

| Che cosa | Limite |
|---|---|
| pianta | da 3 a 128 celle per lato, righe tutte uguali, nessuna riga vuota |
| `partenza` | obbligatoria |
| partenza, oggetti, nemici, ronde e viste | dentro la pianta |
| quote (`f` `c` `s0` `s1` `rialzo` `scarto`, e la terza coordinata) | da -100 a 100 |
| `presidio` | da 0 a 2000 |
| `chi`, il grado | da 0 a 20 |
| raggio di una luce | da 0 a 64 |
| oggetti, nemici | al massimo 10000 e 2000 |

Con la riga `quieta`, da sola, in quella mappa nessuno lascia il suo posto per mangiare, dormire o parlare.

I decimali si scrivono col punto. I fine riga di Windows vanno bene.

### regole.txt

~~~text
arma fucile
  nome Il lungo
  danno 130
nemico guardia
  vita 45
~~~

Il file di una mod nuova elenca già tutto, con i valori del gioco e un `;` davanti: si toglie il `;` da ciò che si vuole cambiare. I decimali si scrivono col punto, i tempi sono in settantesimi di secondo, le distanze in caselle.

Armi: `pistola` `mitra` `fucile` `rotante` `doppietta` `balestra` `segnalatore` `lanciafiamme`.

| Voce | Che cos’è | Da, a |
|---|---|---|
| `nome` | come si chiama nel gioco | 20 caratteri |
| `prezzo` | quanto vale in bottega | 100, 99999 |
| `danno` | per colpo, o per pallino | 1, 500 |
| `sorte` | quanto il danno può crescere a caso | 1, 200 |
| `testa` | danno alla testa | 1, 999 |
| `cadenza` | tempo fra due colpi | 2, 300 |
| `caricatore` | colpi | 1, 200 |
| `ricarica` | tempo per ricaricare | 20, 600 |
| `avvio` | tempo prima del primo colpo | 0, 120 |
| `cono` `moto` `apre` | dispersione da fermo, in movimento, a raffica | 0, 0.3 |
| `calcio` | quanto l’arma si alza | 0, 8 |
| `rumore` | a quante caselle si sente | 0, 60 |
| `peso` | andatura con l’arma in mano: 1 è normale | 0.4, 1.4 |
| `cala` | quanto perde con la distanza | 0, 0.3 |
| `gittata` | fin dove arriva il lanciafiamme, e oltre cui la doppietta perde forza; le altre non la usano | 2, 80 |
| `pallini` | quanti per colpo | 1, 24 |
| `automatica` `trapassa` | sì o no | |

Sezioni delle armi: si scrive `foggia`, poi arma, sezione e variante, per esempio `foggia mitra.canna.3`. Le sezioni sono `canna` (varianti 1-3), `castello` (1-3), `presa` (1-2), `mira` (1-3) e `alimentazione` (1-2). I valori sono **percentuali in più o in meno** sulle misure dell’arma, da -60 a 100; ciò che non si nomina resta com’è. Accanto a ogni foggia il file di una mod nuova scrive il nome che ha nel gioco.

| Voce | Che cosa cambia |
|---|---|
| `danno` `portata` `colpi` `passo` | danno, tenuta sulla distanza, colpi nel caricatore, andatura: di più è meglio |
| `ricarica` `cono` `moto` `rinculo` `rumore` | tempo di ricarica, dispersione da fermo e in corsa, rinculo, rumore: di meno è meglio |

~~~text
foggia mitra.canna.3
  rinculo -30
  rumore 20
~~~

Anche i disegni si coprono: `sz.mitra.2.ferma.png` è la variante 3 della canna del mitra, da ferma (le tredici sezioni si contano da 0, nell’ordine di sopra). Vernici, usura e tacche ricolorano soltanto i colori dei materiali originali: un’arma ridisegnata con colori suoi resta com’è.

Nemici: `guardia` `ss` `ufficiale` `mutante` `cane` `castellano` `primario` `fonditore` `palombaro` `capostazione`.

| Voce | Che cos’è | Da, a |
|---|---|---|
| `vita` | punti vita | 1, 5000 |
| `svelto` | velocità: 1 è normale | 0.3, 2.5 |
| `mira` | tempo in più, o in meno, prima di sparare | -20, 60 |
| `raffica` | colpi di fila | 0, 12 |
| `danno` | per colpo | 0, 90 |
| `piega` | quanto facilmente un colpo lo ferma, su cento | 0, 100 |
| `saldo` | quanto il morale lo guida: 0 non arretra mai | 0, 3 |

Ambiente: si scrive `ambiente` da solo, senza un nome accanto. I valori sono in percento: 100 è il gioco com’è.

| Voce | Che cos’è | Da, a |
|---|---|---|
| `muri` | quanto reggono muri, colonne e casse: 50 è la metà, 0 vuol dire che non cedono mai | 0, 1000 |
| `porte` | quanto reggono le porte; 0, non si divelgono | 0, 1000 |
| `arredi` | quanto reggono gli arredi; 0, non si rompono | 0, 1000 |
| `scoppi` | quanto pesano le esplosioni su muri, colonne, casse e porte | 0, 1000 |

~~~text
ambiente
  muri 50
  scoppi 200
~~~

Fisica: si scrive `fisica` da solo. Anche qui i valori sono in percento.

| Voce | Che cos’è | Da, a |
|---|---|---|
| `gravita` | quanto in fretta cadono mobili e macerie; chi cammina non cambia | 10, 300 |
| `spinte` | quanto spostano colpi, scoppi e passi; 0, resta tutto dov’è | 0, 1000 |
| `urti` | quanto male fa, e quanto rompe, ciò che cade o rotola | 0, 1000 |

~~~text
fisica
  gravita 40
  spinte 200
~~~

Vita del complesso: si scrive `vita` da solo. Con un numero accanto, sotto un nemico, `vita` sono invece i suoi punti vita.

| Voce | Che cos’è | Da, a |
|---|---|---|
| `pause` | quanti, su cento, possono fare altro nello stesso momento; 0, nessuno lascia il suo posto. Di serie 45 | 0, 90 |
| `parole` | quanto hanno voglia di parlare, in percento | 0, 400 |
| `sonno` | quanto hanno sonno, in percento | 0, 400 |

~~~text
vita
  pause 70
  sonno 200
~~~

### voci.txt

I dialoghi. Quelli del gioco si copiano dalla pagina dei materiali, gruppo `voci`: il file spiega in testa come si scrive.

~~~text
[ozio caffe]
A: Questo caffè è di ghiande.
B: Le ghiande sono finite a marzo.

[chiave tasca]
A: Chi ha la chiave {colore}?
B* {chi}, {dove}. E ci dorme sopra.
~~~

- Fra parentesi quadre l’**argomento** e una sigla tua. Con una sigla del gioco il tuo dialogo prende il posto di quello.
- `A` comincia, `B` risponde. Una riga sola è uno che parla da sé.
- L’asterisco segna la riga che rivela la notizia. Serve negli argomenti `chiave` `cassa` `segreto` `leva` `lavoro` `comando`; gli altri sono `fama` `caduti` `buio` `sveglia` `ispezione` `cambio` `ozio`.
- `{chi}` `{colore}` `{dove}` `{capo}` `{quale}` `{ora}` diventano ciò che è vero in quel momento.

I dialoghi non toccano la carriera. Quelli ascoltati restano nella pagina «Voci» finché la mod è accesa.

## Quando qualcosa non va

Un file sbagliato si salta, il resto della mod funziona. La pagina dice quale file e perché, e l’elenco intero è in `mod/avvisi.txt`:

~~~text
immagini/cemento.png: deve essere 128 x 128
regole.txt, riga 2: «mille» non è un numero (i decimali si scrivono col punto)
mappe/torre.map: riga 41: il nemico è fuori dalla mappa, che è 40 per 32
~~~

Se un livello non parte per colpa di una mod, il gioco le spegne tutte e lo dice.

Se invece il gioco si chiude di colpo mentre carica le mod, all’avvio seguente se ne accorge da un file, `avvio.txt`, che di solito sparisce appena compare il titolo. Spegne quella che stava leggendo, oppure tutte quelle accese se le aveva già lette, e nel titolo dice quali. Corretta la mod, si riaccende dalla sua pagina.

Da terminale `officina --senza-mod` parte con le mod spente.

## Mod e carriera

Immagini, suoni, palette, mappe e dialoghi non toccano la carriera. Con le **regole** cambiate si gioca invece su una copia: esperienza, obiettivi e notte in corso vanno in `profilo-mod.txt` e `notte-mod.txt`, e i tuoi restano dov’erano. Spente le regole, li ritrovi. Il riepilogo della notte nomina le mod accese.

## Le tre mod d’esempio

Sono nella cartella `data/mod` del gioco, spente. Si possono copiare e cambiare.

- **Edera**: sei immagini, i muri di mattoni coperti d’edera.
- **Cinegiornale**: sette palette, tutto in bianco e nero.
- **Colpo secco**: solo regole, armi più letali da tutte e due le parti.

Edera e Cinegiornale nascono da [`strumenti/mod059.py`](../strumenti/mod059.py), che mostra come generare immagini e palette con Python.

## Pubblicare una mod

Comprimi la cartella e distribuiscila così com’è. Usa solo materiale tuo o con una licenza che lo permette. Le immagini copiate dal gioco seguono la licenza del repository.
