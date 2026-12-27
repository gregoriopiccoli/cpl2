# Prova: documenti, fatture, DDT

Accompagna `architetture.cpl`, capitolo «Non ancora: esplorare e decidere». L'esempio è del proprietario del progetto.

| file | che cos'è |
|---|---|
| `salvataggio.cpl` | «testata e righe» in SQLite: due tabelle, uno a molti, chiave in comune. Non sa che cosa c'è nelle righe |
| `tappa1.cpl` | si esplora: `class Documento not liskov`, con `Salva` già promesso (`liskov`); la fattura vuole righe con il prezzo |
| `tappa2.cpl` | si decide: `class [R<Riga>] Documento`, con prezzo, con trasporto, e la fattura accompagnatoria |

```sh
docs/web/crea.sh                                     # una volta: la libreria di SQLite
./cpl2 -c --jit --path docs/web docs/documenti/tappa2      # importa tappa1, e quindi esegue anche quella
```
