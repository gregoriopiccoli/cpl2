# Prova: un concetto e i suoi riflessi

Accompagna `architetture.cpl`, capitolo «I concetti trasversali». «C(20)», «obbligatorio» e «riferimento a un'altra tabella» sono scritti
una volta sola, ognuno con il suo riflesso nello schema, nel controllo e nella pagina. È un esperimento per discutere.

| file | che cos'è |
|---|---|
| `concetti.cpl` | `Concetto`, `Campo`, e la tabella concetti × strati (`Riflessi`) |
| `gestionale.cpl` | i tre concetti e i tre strati |
| `prova.cpl` | un cliente con una città: schema, pagina, controlli, proposte, caselle vuote |
| `fatti.cpl`, `incontri.cpl` | la seconda prova: concetti che si incontrano, senza regole per ogni coppia |
| `progressivo.cpl` | il progressivo fiscale di `t.cpl` come func pure: salti, doppioni, serie, date, e quando si prende il numero |
| `transazione.cpl` | il concetto «transazione» su Master, MasterDetail e Detail, con SQLite: salvataggi interrotti, transazioni annidate, due persone sullo stesso listino. `./cpl2 -c --jit --path docs/web docs/concetti/transazione` (prima `docs/web/crea.sh`) |
| `occorrenze.cpl` | `occurrence` legata a tabelle e classi vere: che cosa si vede dallo schema, Detail strong e weak dichiarati e controllati (stessa riga di comando di `transazione.cpl`) |
| `composizione.cpl` | operazioni che ne includono altre (cancellare il padre e i figli) e transazioni una dentro l'altra, con i savepoint di SQLite; i nomi delle classi dal pattern (stessa riga di comando) |
| `privacy.cpl` | Master strong e Master weak: rubata una tabella sola, di chi si sa la malattia; la regola sui campi; le frasi SQL che riuniscono i dati (stessa riga di comando) |

```sh
docs/web/crea.sh                                     # una volta: la libreria di SQLite
./cpl2 -c --jit --path docs/web docs/concetti/prova
./cpl2 -c --jit --path docs/web docs/concetti/incontri
```

La casella «riferimento / cancella» è vuota apposta: la riga 6 lo dice, la riga 7 mostra che cosa succede all'utente.
