# Proposal

## Why

Con `-b`/`--bench` un file che non si carica (inesistente, non p-code, senza `PCODEEND`) non
ferma la misura: `benchPcd()` lancia nanobench senza controllare il caricamento, quindi la
diagnostica compare su stderr a ogni iterazione, su stdout esce una tabella di misura del nulla e
il codice di uscita è 0. La spec `interpreter-cli` (requisito "Esito del caricamento in modalita'
bench") chiede già il contrario: nessuna misura e codice 1. Il codice va allineato alla spec.

## What Changes

- `-b` carica il programma principale una volta prima della misura: se il caricamento fallisce
  la diagnostica compare **una volta sola** su stderr, nessuna tabella di nanobench e codice di
  uscita 1.
- Un file caricabile si misura come oggi e termina con codice 0; un errore a runtime durante la
  misura resta come oggi (una riga su stderr, codice 1, nessuna tabella).
- `AGENTS.md`: si toglie la nota "Known bug" (che descrive un `return r?1:0` che nel codice non
  c'è più: oggi `benchPcd()` restituisce sempre 0) e si corregge la frase che dava per già fatto
  il caricamento preventivo.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-cli`: il requisito "Esito del caricamento in modalita' bench" precisa che la
  diagnostica di un file non caricabile compare una volta sola.

## Impact

- `interpreter.cpp`: `benchPcd()` (anche le chiamate di `test_cc_translation()` ne beneficiano).
- `AGENTS.md`: sezione "Running a program".
- Nessun cambiamento senza `-b`; nessun cambiamento al p-code né al compilatore.
