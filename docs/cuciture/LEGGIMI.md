# Prova: descrivere una cucitura

Accompagna il capitolo «Le cuciture» di `architetture.cpl`. Due "framework" finti che non si conoscono, e quello che serve per tenerli
insieme, scritto con il cpl2 di oggi. È un esperimento per discutere, non una libreria.

| file | che cos'è |
|---|---|
| `schermo.cpl` | un finto framework di interfaccia: controlli con `required` e `maxlength` |
| `archivio.cpl` | un finto framework di persistenza: colonne con `nullable` e `length`, versione del record |
| `ruoli.cpl` | le parole comuni: un `Lato` sa dire dei fatti; `differenze` li confronta |
| `adattatori.cpl` | come ogni framework riempie il suo ruolo |
| `cucitura.cpl` | la cucitura: una classe che tiene i due lati, li controlla e li collega |
| `prova.cpl` | qualcuno tocca un lato solo, arriva un conflitto, qualcuno va diretto |

```sh
./cpl2 -c --jit docs/cuciture/prova
```

Senza `-c` i contratti non si controllano, e la cucitura non avvisa.
