# Proposta: chiamata del metodo ereditato (`inherited`)

## Why

`inherited` è nel linguaggio da sempre (`ref ::= INHERITED`), ma il pcode `LOAD_INHERITED` non è
implementato: `q.cpl` compila e poi si ferma con `pcode not implemented: LOAD_INHERITED`. Senza di esso
un metodo ridefinito non può estendere la versione della base (il `super` di altri linguaggi) e un
`Init` non può chiamare quello della base. `purelexical.cpl` §13.6 ha già deciso il punto delicato:
`inherited` indica la base della classe **in cui il metodo è scritto**, non quella della classe
dinamica dell'istanza, altrimenti `A ← B ← D` con `B.area` che chiama `inherited.area()` ricorre
all'infinito su un `D`.

## What Changes

- Due forme, già accettate dalla grammatica:
  ```
  inherited(i + 1)          la versione della base dello stesso metodo (come in Delphi)
  inherited.area()          un metodo qualsiasi della base
  ```
  Entrambe girano sull'istanza corrente (`this`), con argomenti posizionali, per nome, `@v` e `x!`
  come ogni chiamata; il valore di una func è il risultato.
- **Risoluzione lessicale**: il compilatore emette `LOAD_INHERITED "<Classe> <metodo>"`, la classe e il
  metodo in cui `inherited` è scritto. A runtime il nome si cerca nelle **basi** di quella classe; lo
  slot di una base contiene già la versione giusta (propria o ereditata dal nonno, copiata da
  `expandBaseClasses`).
- **Errori di compilazione** (contati): `inherited` fuori da un metodo (modulo, func del modulo, corpo
  di classe, inizializzatori di attributo), `inherited outside a method`; in una classe senza basi,
  `inherited in a class without base classes`.
- **Errori a runtime**: nessuna base definisce il nome, `inherited: no base class of <m>.C defines p`;
  due basi lo definiscono con metodi diversi, `inherited: p is ambiguous in <m>.C`; il nome è un
  attributo, `inherited: x is not a method`.
- Il p-code cambia solo dove compare `inherited` (che oggi non gira); nessun costo per le altre
  chiamate: niente campi nuovi nel frame, `procObj::call` invariato.
- `verify` tratta `LOAD_INHERITED` come una chiamata opaca.

## Capabilities

### New Capabilities

- `inherited-call`: le due forme di `inherited`, la risoluzione lessicale, gli errori.

### Modified Capabilities

- `contract-verifier`: `LOAD_INHERITED` non ferma più l'unità.

## Impact

- `parser.c`: nome della classe corrente e presenza di basi nello scope di classe; nome del metodo
  nello scope di funzione; `emitInherited()` con gli errori; `cpl2.gram`: l'azione di `ref ::=
  INHERITED` (nessuna regola nuova, `cpl2.c` rigenerato).
- `interpreter.cpp`/`pcodeinterp.h`: `pcodeLoadInherited` (operando stringa) in `makePCode`, la classe
  `inheritedObj` (istanza, classe, metodo; `call`, `callPerNome`, `load`); 134 pcode implementati su 144.
- `verify.cpp`: una riga in `effetto()`.
- Test: `test/inherited.cpl` + `.out` (con `q.cpl` come caso base), un modulo con una base importata,
  `test/inherited_err.cpl`; `cmp` del p-code dei fixture esistenti.
- `AGENTS.md`: paragrafo su `inherited`, lista dei pcode non implementati.
- Fuori: scegliere la base con l'ereditarietà multipla (`inherited(B1).p()`), `inherited.x` sugli
  accessori della base, le restrizioni `local` fra moduli (§17 di `purelexical.cpl`).
