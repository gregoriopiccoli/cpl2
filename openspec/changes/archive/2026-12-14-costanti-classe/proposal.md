# Proposta: costanti di classe

## Why

`const` nel corpo di una classe è oggi l'errore di compilazione `const is not allowed in a class
body`: la change variabili-const lo ha escluso perché in una classe `const` ha due letture (una
costante della classe, uguale per tutte le istanze, o un campo fissato da `Init` per ogni oggetto)
e la seconda richiede una regola di "una sola scrittura". La prima lettura è la più utile (limiti,
valori di default, parametri di una classe generica) e il meccanismo per farla c'è già: è quello
degli `enum` di classe e dei metodi, valori nello slot della classe e costanti nel suo layout.

## What Changes

- `const <tipo> <nome> := <valore>, ...` nel corpo di una classe, fuori dai metodi, dichiara una
  **costante di classe**: il valore si calcola **una volta**, quando la classe viene costruita,
  e vale per la classe e per tutte le sue istanze (`C.MAX`, `c.MAX`, `MAX` nudo nei metodi).
- Il valore si dà **solo nella dichiarazione**: senza valore resta l'errore `constant 'k' needs a
  value`, e un'assegnazione in `Init` o in un altro metodo è l'errore di compilazione `'k' is a
  constant and cannot be assigned`. Il campo fissato da `Init` (un valore per oggetto) resta
  fuori da questa change.
- L'espressione vede i nomi del modulo, le costanti di classe dichiarate prima e, in una classe
  generica, i parametri di tipo (si calcola per ogni istanziazione); non vede `this` (già un errore
  nel corpo di una classe) e gli attributi `var` lì valgono `nil`.
- Le scritture da fuori (`c.MAX := 1`, `C.MAX := 1`, `this.MAX := 1`) sono l'errore a runtime
  `MAX: a constant cannot be assigned`, come per i metodi.
- La costante si eredita come un attributo, e come un attributo una classe derivata non la può
  ridefinire (`attribute 'MAX' already defined in base class ...`).
- `local` in coda funziona come per `var`; una costante dentro un `with` di classe è l'errore di
  compilazione `a class constant cannot be inside a with`.
- **BREAKING (solo compilatore)**: sparisce l'errore `const is not allowed in a class body`. Un
  sorgente che compilava continua a compilare con lo stesso p-code.

## Capabilities

### New Capabilities

Nessuna.

### Modified Capabilities

- `constant-variables`: il requisito "Niente costanti nel corpo di una classe" diventa "Costanti di
  classe" (dichiarazione nel corpo, valore solo alla dichiarazione, visibilità, scritture rifiutate,
  ereditarietà, `with`).

## Impact

- `parser.c`: `constApri` (niente più errore), `varInitApri` (una `const` di classe non va in
  `campi.init`), il messaggio per una costante dentro un `with`.
- Interprete, `verify`, formato del p-code: nessuna modifica. Il p-code nuovo usa pcode esistenti
  (`VAR_STORE` + `CONST` nel corpo della classe), che un `.pcd` vecchio non contiene in quella
  posizione: nessun cambio di `PCODE_VERSIONE`.
- Fixture: `test/costanti_classe.cpl` (+ `.out`), `test/costanti_classe_err.cpl`;
  `test/costanti_err.cpl` perde il caso dell'errore tolto.
- Documentazione: `AGENTS.md` (paragrafo delle costanti), `classi.cpl` §2, `purelexical.cpl` 16.2.
