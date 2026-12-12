# Tasks

## 1. Correzione

- [x] 1.1 In `pcodeProgram::loadPcd` (`interpreter.cpp`) usare `release()` al posto di `prg.clear()` all'inizio e nel ramo "has errors", e controllare che `prg` non sia vuoto prima di leggere l'ultimo pcode (design D1, D2), commenti in italiano; verificare con `make` e, in una directory di appoggio: un `.pcd` troncato con costanti intere e stringa (`has errors!` su stderr, stdout vuoto, exit 1), un `.pcd` con la sola intestazione con e senza a capo finale (`has errors!`, exit 1, niente segfault), gli stessi due file come moduli importati (`import failed`, stdout senza report, exit 1), e `-b` sul `.pcd` troncato (exit 1, stdout vuoto)
- [x] 1.2 Verificare che i `.pcd` validi non cambino: `make && ./runtest` (70 superati) e `./interpreter -g` su un programma valido con costanti (il report richiesto non segnala oggetti bloccati)

## Workflow follow-up

- Archiviare la change sincronizzando i requisiti modificati in `openspec/specs/interpreter-cli/spec.md` e `openspec/specs/interpreter-modules/spec.md`.
