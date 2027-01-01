# Guida: controllare un'architettura

Come si eseguono tutti i controlli, in che ordine, e che cosa fare quando uno non passa.
Come si scrive un file `.arch` è nella `Guida architetture.md`; i concetti sono nella `Guida concetti.md`.

1. [In breve](#1-in-breve)
2. [Che cosa serve](#2-che-cosa-serve)
3. [I controlli uno per uno](#3-i-controlli-uno-per-uno)
4. [Tutti insieme: `controlla.sh`](#4-tutti-insieme-controllash)
5. [Quando qualcosa non passa](#5-quando-qualcosa-non-passa)
6. [Oltre l'architettura: i contratti](#6-oltre-larchitettura-i-contratti)

Tutti i comandi si danno dalla cartella principale di cpl2. L'esempio è lo studio medico, in `docs/architettura/studio/`.

## 1. In breve

```sh
docs/architettura/controlla.sh docs/architettura/studio/studio.arch docs/architettura/studio
```

Gli argomenti sono il file `.arch`, la cartella dei sorgenti e, se c'è, il database SQLite. Compila, fa i controlli uno dopo l'altro e chiude con `tutto a posto`, o con l'elenco di quelli da correggere.

## 2. Che cosa serve

| | per | come |
|---|---|---|
| i programmi di cpl2 | tutto | `make` |
| la libreria `sqlite` | solo `schema` | `make` la costruisce se trova SQLite con i suoi file di sviluppo; altrimenti lo dice e va avanti |
| almeno un'`occurrence` nel `.arch` | `schema` e `verifica` | dice quali classi e tabelle fanno ogni ruolo. Senza, non c'è niente da confrontare |
| `z3` | solo il capitolo 6 | |

I ruoli vanno legati ai nomi veri:

```arch
occurrence Pazienti of Archiviato
  role Scheda class pazienti.Paziente             -- modulo, punto, classe: il modulo è il nome del file
  role Archivio class pazienti.Pazienti
  field key := id
end
```

Un modulo in una **sottocartella** si scrive con il punto, come in un `import`: `geo/base.cpl` è il modulo `geo.base`, e la sua classe `Punto` è `geo.base.Punto`. Il nome parte sempre dalla cartella che si dà a `verifica`, anche se nel codice un modulo
vicino lo importa solo come `base`.

## 3. I controlli uno per uno

L'ordine conta: ognuno si fida di quello prima.

| | comando | legge | risponde a |
|---|---|---|---|
| 1 | `leggi` | il `.arch` | è scritto bene, e non si contraddice? |
| 2 | `schema` | il `.arch` e il database | le tabelle sono come dice? |
| 3 | `cpl2-comp` | i sorgenti | |
| 4 | `verifica` | il `.arch` e i `.pcd` | le classi rispettano le regole? |

Tutti e tre i controlli **escono con 1** se c'è qualcosa da correggere, con 0 altrimenti.

### 3.1 `leggi`

```sh
./cpl2 -c --jit docs/architettura/leggi docs/architettura/studio/studio.arch
```

```
1 pattern, 5 concetti, 2 occorrenze
nessun errore
```

Trova nomi che non esistono, ruoli vuoti, caselle dei concetti che nessuno ha riempito, concetti che non possono stare insieme. Un **forse** è un avviso, e non fa uscire con 1: di solito è un campo che sembra un concetto, o un verbo
che nessuno controlla.

Con il nome di un'occorrenza in fondo mostra tutto quello che ne segue, e con `concetti` l'albero dei concetti. Servono per leggere, non per controllare.

### 3.2 `schema`

Si salta se non c'è un database. Lo apre in sola lettura, e guarda com'è fatto, non i dati.

```sh
./cpl2 -c --jit docs/architettura/studio/crea studio.db                     # un database di prova, con qualche sbaglio
./cpl2 -c --jit docs/architettura/schema docs/architettura/studio/studio.arch studio.db
```

```
Pazienti
   in PAZIENTI manca casa.cap
   manca un indice unico su PAZIENTI (CF): e' "chiave"
Visite
   in VISITE manca cf
VISITE
   forse CODFIS e' "codice fiscale", e nessuno l'ha detto
2 tabelle, 0 senza occorrenza. 3 da guardare, 1 forse
```

### 3.3 La compilazione

```sh
find docs/architettura/studio -name '*.cpl' -exec ./cpl2-comp {} +
```

**È il passo che si dimentica.** `verifica` legge i `.pcd`, non i sorgenti: senza ricompilare giudica il codice di prima, e non se ne accorge. Il `--jit` nei comandi riguarda i nostri strumenti, non il programma da controllare.

### 3.4 `verifica`

```sh
./cpl2 -c --jit docs/architettura/verifica docs/architettura/studio/studio.arch docs/architettura/studio
```

```
Pazienti of Archiviato
   ok   Scheda not knows Archivio
   ok   Archivio defines Aggiungi
Visite of Archiviato
   ok   Scheda not knows Archivio
   ok   Archivio defines Aggiungi
```

| | vuol dire | esce con |
|---|---|---|
| `ok` | vale | 0 |
| `NO` | non vale: segue chi la viola, dove si può con la riga, e il motivo della regola | 1 |
| `?` | non può decidere | 0 |

**I `?` vanno guardati**, anche se il comando esce con 0: un'architettura tutta di `?` non è stata controllata.

Con `tutti` in fondo legge ogni modulo della cartella e delle sottocartelle, anche quelli che l'architettura non nomina. Conviene farlo quando ci sono regole `only` ("solo BO conosce DB"): chi le scavalca di solito non si è dichiarato. In cambio segnala anche
i programmi di prova, che nominano tutto.

## 4. Tutti insieme: `controlla.sh`

```sh
docs/architettura/controlla.sh docs/architettura/studio/studio.arch docs/architettura/studio studio.db
```

```
== compilazione
== leggi: l'architettura da sola
1 pattern, 5 concetti, 2 occorrenze
nessun errore
== schema: le tabelle
...
2 tabelle, 0 senza occorrenza. 3 da guardare, 1 forse
schema:400: 3 da guardare
== verifica: le regole sul codice
...
== in tutto
da correggere: schema
```

- Non si ferma al primo errore: fa tutti i controlli e alla fine dice quali non passano.
- Ricompila tutti i `.cpl` della cartella e delle sottocartelle. I `.pcd` restano accanto ai sorgenti.
- Conta i `?` di `verifica` e lo dice: `verifica non ha potuto decidere 27 regole (?)`.
- Esce con 0 se non c'è niente da correggere, con 1 se un controllo non passa, con 2 se gli argomenti sono sbagliati. Si può quindi mettere in un altro script.
- Si può lanciare da qualunque cartella, perché trova cpl2 da solo.

È uno script per la shell: su Windows si danno a mano i comandi del capitolo 3.

## 5. Quando qualcosa non passa

| si legge | di solito | che cosa fare |
|---|---|---|
| `nessuno ha detto che cosa fare` | un concetto non dice niente di un ruolo | scrivere la casella, o `not role X : "motivo"` |
| `lo dicono in due ...: quale vale?` | due genitori si contraddicono. Spesso è un **fa da** scritto come **è un** | `Guida concetti.md`, capitolo 3 |
| `forse X.cf e' "codice fiscale"` | un campo che nessuno ha descritto | `field cf "codice fiscale"`, o `not field cf "codice fiscale" : "motivo"` |
| `manca un indice unico su ...` | la tabella non mantiene una chiave | aggiungere l'indice alla tabella |
| `in PAZIENTI manca casa.cap` | la colonna non c'è, o ha un altro nome | aggiungerla, o dire il nome vero: `field casa.cap := CAP_CASA` |
| `? ...: non trovo modulo.Classe` | `.pcd` che manca, cartella sbagliata, nome sbagliato nel `role` | compilare, e controllare il nome. In una sottocartella: `geo.base.Punto` |
| `? ...` senza altro | una regola su un campo o una tabella, o un verbo che non si controlla | resta un promemoria. `references` lo controlla `schema` |
| `? ...: non si capisce se ...` | un valore passa da un `any` | dichiarare il tipo della variabile, nel punto indicato |
| `NO ... -- motivo` | il codice viola la regola | leggere il motivo, e correggere il codice. Se è la regola a essere sbagliata, cambiarla insieme al motivo |
| `NO` che resta dopo la correzione | il `.pcd` è di prima | ricompilare |

`design.arch` esce sempre con 1: contiene apposta gli esempi sbagliati delle guide.

## 6. Oltre l'architettura: i contratti

I controlli visti fin qui guardano la **forma**: chi conosce chi, quali colonne ci sono. Non dicono se il codice fa la cosa giusta. Per quello si scrivono contratti nelle classi, e si usano altri due comandi:

```sh
./cpl2-verify docs/architettura/studio/pazienti      # un modulo alla volta: cerca valori che rompono una promessa
./cpl2 -c --jit docs/architettura/studio/prova       # esegue le prove, controllando tipi e contratti
```

`cpl2-verify` esce con 1 solo se c'è un `refuted`; i `not proved` sono da guardare. `cpl2 -c` esce con 1 se un controllo ferma il programma, o se un `test` fallisce. `controlla.sh` non li lancia: quali moduli e quali prove contano lo sa solo chi
ha scritto il programma. Come leggerli è nella `Guida concetti.md`, capitoli 6-8.

| quando | che cosa |
|---|---|
| si cambia il `.arch` | `leggi` |
| si cambiano le tabelle | `schema` |
| si cambia il codice | `controlla.sh`, poi le prove con `cpl2 -c` |
| prima di consegnare | `controlla.sh` con il database, `verifica ... tutti`, `cpl2-verify` sui moduli con i contratti |
