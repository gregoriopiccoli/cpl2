# Tasks

## 1. Correzione

- [x] 1.1 In `benchPcd()` (`interpreter.cpp`) caricare il file una volta con `pcodeProgram::loadPcd` prima di `Bench().run` e restituire 1 se fallisce (design D1, D2), commento in italiano; verificare con `make` e, in una directory di appoggio, `./interpreter -b manca` (una sola riga `cannot open p-code file: manca.pcd` su stderr, stdout vuoto, exit 1), `./interpreter -b x.cpl` su un sorgente (una sola diagnostica, exit 1), un `.pcd` senza `PCODEEND` (exit 1, nessuna tabella), un `.pcd` valido (tabella, exit 0), un programma con errore a runtime (una riga, exit 1, nessuna tabella) e `-b --jit` su un sorgente modificato (tabella, exit 0)
- [x] 1.2 Verificare che senza `-b` nulla cambi: `make && ./runtest` (70 superati)

## 2. Documentazione

- [x] 2.1 In `AGENTS.md` togliere la nota "Known bug" su `benchPcd()` e allineare la frase su `benchPcd()` che carica il file prima di misurare al comportamento implementato; verificare con `grep -n 'Known bug\|benchPcd' AGENTS.md`

## Workflow follow-up

- Archiviare la change sincronizzando il requisito modificato in `openspec/specs/interpreter-cli/spec.md`.
