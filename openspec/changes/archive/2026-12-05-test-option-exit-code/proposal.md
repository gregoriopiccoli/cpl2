## Why

`./interpreter -t` esce con codice 255 anche quando tutto va bene: in `main` `rc` parte da `-1` e
il ramo di `-t` non lo assegna mai. In piu' il ramo e' fuori dal `try` che riporta gli errori
runtime, quindi un'eccezione in un programma di prova esce da `main` (`std::terminate`, abort)
invece di dare la riga `<modulo>:<riga>: <messaggio>` e codice 1; e un `.pcd` mancante o non
caricabile (`cnt10000000.pcd`, `fib.pcd`) e' segnalato su stderr ma non cambia l'esito.

## What Changes

- `test_cc_translation()` restituisce un codice: 0 se ogni esecuzione e ogni misura di p-code
  e' riuscita, 1 se almeno una non ha potuto caricare il suo file. La sequenza continua dopo un
  file non caricabile (i test C++ non dipendono dai file).
- `main` assegna quel codice a `rc`, e il ramo di `-t` entra nello stesso `try` dell'esecuzione
  normale: un errore runtime e' riportato una volta su stderr come al solito, la sequenza si
  ferma e il codice e' 1.
- Il report del GC con `-t` resta com'e'.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-cli`: nuovo requisito sul codice d'uscita di `--test`/`-t`.

## Impact

- `interpreter.cpp`: `test_cc_translation`, `main`.
- Nessun cambiamento per l'esecuzione normale, `-b`, `-h`, `runtest`.
