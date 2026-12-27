# Prova: un programma CRUD da una lista di campi

Accompagna i capitoli «Un caso vero: tre strati» e «Una sola analisi, due posti» di `architetture.cpl`. È un esperimento per
discutere, non una libreria: al posto del database c'è un dict, manca la Lista, e `-!`, `data` e `pattern` non esistono ancora.

| file | che cos'è |
|---|---|
| `genera.cpl` | la lista dei campi; eseguito, stampa il sorgente |
| `modelli.cpl` | i modelli: record, Dao, maschera, controllo, allineamento del database |
| `cliente_mano.cpl` | la parte a mano: la regola di business e una prova |
| `cliente.cpl` | il risultato: **generato**, si rifà con `crea.sh` |
| `controlli.cpl` | la seconda prova: regole scritte una volta, usate dal Dao e dalla maschera (a mano) |

Dalla cartella del progetto:

```sh
docs/crud/crea.sh                                             # genera cliente.cpl e lo esegue
./cpl2-comp docs/crud/controlli.cpl && ./cpl2 -c docs/crud/controlli
```

Da provare: aggiungere un campo in `genera.cpl`, rilanciare `crea.sh` e guardare con `git diff` quanti punti cambiano.

Difetto noto: in `cliente.cpl` gli errori compaiono solo premendo «Salva». È il motivo della seconda prova; i modelli non sono ancora stati
adeguati.
