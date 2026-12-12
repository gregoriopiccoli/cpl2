## Context

```cpp
int rc=-1;
if (helpOpzione) {...}
else if (testOpzione==1){ test_cc_translation(); }   // rc resta -1 -> exit 255, nessun try
else if (nPercorsi!=1) {...}
else { try { ... rc=runModule/benchPcd ... } catch (...) { riga d'errore; rc=1; } }
```

`eseguiELibera` e `benchPcd` restituiscono gia' 0/1 (file non caricabile = 1, con il messaggio
gia' scritto su stderr); `test_cc_translation` li ignora.

## Decisions

- **Codice dalle esecuzioni dei p-code.** `test_cc_translation` diventa `int` e fa l'OR degli
  esiti di `eseguiELibera` e `benchPcd`; `test_cc`/`test_fib_cc`/`bench_*_cc` non hanno un esito
  (nessun confronto), quindi non contano.
- **Un file mancante non ferma la sequenza.** Come il compilatore con un sorgente illeggibile: si
  segnala, si conta e si va avanti; le prove C++ restano utili anche senza i `.pcd`.
- **Un errore runtime la ferma.** Il ramo `-t` si sposta dentro il `try` esistente: stesso
  messaggio (`thePosizioneErrore.prefisso()`), stesso codice 1 dell'esecuzione normale e di `-b`.
  La sequenza si interrompe perche' l'eccezione attraversa nanobench; i moduli caricati li
  libera `releaseSysObjs` come oggi.
- **Ordine dei rami invariato:** `-h` vince su `-t`, `-t` non guarda i percorsi.

## Risks / Trade-offs

- [La verifica completa dura minuti] -> il caso di successo e quello senza `.pcd` (in cui le
  misure C++ girano comunque) si verificano con un'esecuzione manuale ciascuno; l'errore runtime
  e' rapido, perche' la sequenza si ferma al primo `eseguiELibera`.
