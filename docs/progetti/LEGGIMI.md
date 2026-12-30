# Progetti: l'albero delle attività e il Gantt

```sh
./cpl2 --jit docs/progetti/esempio               # scrive sito.prog, un progetto d'esempio
./cpl2 --jit docs/progetti/progetti sito.prog
```

A sinistra la Work Breakdown Structure, a destra, più largo, il diagramma di Gantt. Le righe sono le stesse: la scelta e lo scorrimento sono in comune.

## Le attività

| | |
|---|---|
| giorni | lavorativi, da lunedì a venerdì; `0` è una milestone (`◆`) |
| fatto | per cento: la parte piena della barra |
| dopo | quali devono essere finite prima, con il loro codice: `1.2, 2.1`. Nel Gantt è una linea |
| inizio | non prima di questa data; vuoto: appena si può |

- Un'attività che ne contiene altre non ha giorni suoi: date e percentuale si calcolano da quello che contiene. Il suo `dopo` e il suo `inizio` valgono per tutte quelle dentro.
- Se cambia un'attività si spostano quelle che la aspettano. Un giro in cerchio viene rifiutato.

## I tasti

| tasto | cosa fa |
|---|---|
| frecce su e giù, `pageup`, `pagedown`, `home`, `end` | scelgono l'attività |
| `tab` | passa dall'albero al Gantt |
| `n`, `d` | aggiunge sotto quella scelta, o dentro |
| `enter`, `delete` | la scheda, cancella |
| `>`, `<` | dentro quella sopra, fuori di un livello |
| `ctrl-up`, `ctrl-down` | sposta fra quelle dello stesso livello |
| `+`, `-` | un giorno in più, uno in meno |
| `shift-left`, `shift-right` | comincia un giorno prima, un giorno dopo |
| spazio | apre e chiude un ramo; nell'albero anche le frecce a sinistra e a destra |
| frecce a sinistra e a destra, nel Gantt | scorrono il tempo |
| `1`, `2`, `3`, `o` | giorni larghi, giorni, settimane; vai a oggi |
| `c`, `a` | chiude, apre tutti i rami |
| `p` | nome e inizio del progetto |
| `ctrl-u`, `ctrl-y` | annulla, ripeti |
| `ctrl-s`, `f2`, `ctrl-o`, `ctrl-n`, `ctrl-q` | salva, salva con nome, apri, nuovo, esci |

Con il mouse: nel Gantt si trascina una barra per spostarla, e la sua ultima colonna per allungarla. Un click su un'attività già scelta apre la scheda; sul triangolino apre e chiude il ramo.

## Com'è fatto

È MVC con due View sullo stesso documento, e la scheda è MVP. `progetti.arch` lo descrive, e si controlla sul codice:

```sh
./cpl2 -c --jit docs/architettura/verifica docs/progetti/progetti.arch docs/progetti
```

| file | |
|---|---|
| `modello.cpl` | il progetto: date, cerchi, annulla, file |
| `controller.cpl` | tutte le operazioni; avvisa le View |
| `viste.cpl` | l'albero, il Gantt, e il `Quadro` che hanno in comune |
| `scheda.cpl` | la scheda di un'attività: lo schermo visto dal presenter, e il presenter |
| `finestre.cpl` | le finestre di `tui` e il menu |
| `prova.cpl` | prove senza terminale; quelle con il terminale sono in `tui_test.py` |

## Cosa non c'è

Le feste oltre a sabato e domenica, le persone e i costi, il percorso critico, legami diversi da «comincia quando l'altra è finita», la stampa.
