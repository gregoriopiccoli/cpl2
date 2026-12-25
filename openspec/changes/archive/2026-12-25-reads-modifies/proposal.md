## Why

Dopo una chiamata `verify` considera cambiate tutte le variabili del modulo, e nessuno puo' dire (ne' leggere) quali una funzione tocca davvero. Serve
sapere che cosa ogni funzione legge e modifica, anche come base per le operazioni parallele (`parllelism.cpl` 10.4, 10.5).

## What Changes

- Clausole `reads <nomi>` e `modifies <nomi>` nella firma di func, proc e metodi, con `local`: variabili del modulo o moduli importati, `nil` per
  nessuna, `?` per farle scrivere a `elaborate`. `reads` e `modifies` diventano parole riservate.
- Il compilatore controlla i nomi delle liste; nessun controllo e nessun costo a runtime.
- `verify` calcola gli effetti di ogni funzione, comprese le chiamate, e dimostra o confuta le liste. Dopo una chiamata risolta diventano sconosciute
  solo le variabili che il chiamato puo' modificare, anche senza clausole.
- `verify --effects` stampa le liste; `elaborate` (e `elaborate --effects`) riempie i `?`.

## Capabilities

### New Capabilities
- `function-effects`: le clausole `reads` e `modifies`

### Modified Capabilities
- `contract-verifier`: obblighi `reads of f` e `modifies of f`, effetti di una chiamata, `--effects`
- `elaborate-tool`: riempire le liste
- `elaborate-skill`: la skill le lascia al comando

## Impact

`cpl2.gram`, `parser.c`, `pcodes.*`, `pcodeinterp.h`, `domande.c`, `verify.cpp`, `elaborate.cpp`, manuali, prove. Un pcode nuovo (`EFFECTS` 170), nessun
cambio di versione del p-code. Un sorgente che usa `reads` o `modifies` come nome non si compila piu'.
