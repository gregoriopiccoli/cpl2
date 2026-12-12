# Tasks

## 1. Correzione

- [x] 1.1 In `arrayObj::slice`/`storeslice` e `tupleObj::slice`/`storeslice` (`interpreter.cpp`) controllare `0 <= i < size` prima di usare l'elemento e lanciare `domain_error("array: index <i> fuori dai limiti")` (o `tuple:`) altrimenti, commento in italiano; verificare con `make` e a mano ogni scenario di `indexed-access` (lettura e scrittura, negativo, vuoto, oltre la fine, tuple, riga dell'errore) con exit 1 e nessun crash
- [x] 1.2 Verificare che gli indici validi non cambino: `make && ./runtest` (75 superati)

## 2. Fixture e documentazione

- [x] 2.1 Creare `test/index_bounds.cpl` + `.out` (letture e scritture valide su array e tuple, primo e ultimo elemento) e `test/index_bounds_err.cpl` compile-only con gli errori in commento; verificare con `./runtest` e lanciando a mano ogni riga d'errore
- [x] 2.2 In `AGENTS.md` sostituire la nota "`a[i]` itself still has no bounds check" con la regola dei limiti; verificare con `grep -n 'fuori dai limiti\|bounds' AGENTS.md`

## Workflow follow-up

- Archiviare la change creando la spec `indexed-access`.
