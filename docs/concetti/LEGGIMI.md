# Prova: un concetto e i suoi riflessi

Accompagna `architetture.cpl`, capitolo «I concetti trasversali». «C(20)», «obbligatorio» e «riferimento a un'altra tabella» sono scritti
una volta sola, ognuno con il suo riflesso nello schema, nel controllo e nella pagina. È un esperimento per discutere.

| file | che cos'è |
|---|---|
| `concetti.cpl` | `Concetto`, `Campo`, e la tabella concetti × strati (`Riflessi`) |
| `gestionale.cpl` | i tre concetti e i tre strati |
| `prova.cpl` | un cliente con una città: schema, pagina, controlli, proposte, caselle vuote |
| `fatti.cpl`, `incontri.cpl` | la seconda prova: concetti che si incontrano, senza regole per ogni coppia |

```sh
docs/web/crea.sh                                     # una volta: la libreria di SQLite
./cpl2 -c --jit --path docs/web docs/concetti/prova
./cpl2 -c --jit --path docs/web docs/concetti/incontri
```

La casella «riferimento / cancella» è vuota apposta: la riga 6 lo dice, la riga 7 mostra che cosa succede all'utente.
