# Proposal

## Why

Classi generiche e func/proc generiche del modulo girano, ma un metodo con parametri di tipo
(`func [U] U m(U x)` in una classe) compila ancora in un `COMMENT` e si ferma a runtime con `pcode
not implemented`. È l'ultima forma generica che non gira: senza, un metodo che lavora su un tipo
scelto da chi chiama (`converti[U]`, `mappa[U]` su una collezione generica) si scrive solo con `any`.

## What Changes

- **`func [U]` e `proc [U]` in una classe girano**, anche in una classe generica.
  - Alla dichiarazione il metodo è un **template**, membro costante della classe, che si stampa
    `<generic func m.C.m[U]>`. Firma e corpo non girano.
  - `o.m` è il template **legato** all'istanza; `o.m[int]` istanzia (in cache nel template) e lega il
    risultato all'istanza: `<methf int m.C.m[int](int x) -- pcode>`. `C.m[int]` dalla classe è il
    metodo non legato, come `C.m` oggi.
- **`U` è lessicale**: nel corpo e nella firma vale l'argomento dell'istanziazione in corso, anche se
  l'istanza ha un campo con lo stesso nome (aggiunto magari da una derivata).
- **Ricorsione dinamica**: nel corpo `m[U](x)` è `this.m[U](x)` (una derivata può ridefinirlo), come
  ogni metodo. `m(x)` senza argomenti di tipo è l'errore "is generic".
- **`inherited`**:
  - `inherited(x)` in un metodo generico chiama la versione della base istanziata **con gli stessi
    argomenti di tipo**;
  - `inherited.m[U](x)` e la chiamata qualificata `A.m[U](x)` danno il template della base legato.
- **Controlli a `ENDCLASS`:**
  - un metodo generico ridefinito da uno non generico, o il contrario: `class m.B: m is generic in
    m.A but not in m.B` (o `in m.B but not in m.A`);
  - `Init`, `Slice`, `Storeslice`, `get_X`, `set_X` generici: `class m.C: Init cannot be generic`;
  - il template conta come metodo nel controllo dei conflitti fra più basi.
- **Errori a runtime** come per le func generiche, con il nome del metodo qualificato dalla classe
  (`func m.C.m is generic: give its type arguments`, `takes 1 type arguments, got 2`, vincoli).
- **Invariato:** il p-code dei sorgenti senza metodi generici; le chiamate dei metodi normali.
  Rimane un `COMMENT` solo `invariant`.

## Capabilities

### New Capabilities
- `generic-methods`: semantica dei metodi generici: template membro della classe, binding
  all'istanza, istanziazione e cache, parametro di tipo lessicale, ricorsione dinamica, `inherited`,
  ridefinizione, metodi speciali, errori e stampa.

### Modified Capabilities
- `generic-syntax`: il requisito "Le forme generiche compilano ma non girano" si toglie (nessuna
  forma generica emette più un `COMMENT`); i suoi scenari che restano validi passano a un requisito
  nuovo, "Le forme generiche girano".

## Impact

- `parser.c`: `genericoFunzione` emette `GENERIC_FUNC` anche in una classe; nei metodi un parametro
  di tipo del metodo è `LOAD_PARTIPO "U"`. Nessuna regola nuova in `cpl2.gram` (le forme `o.m[int]`,
  `inherited.m[U]`, `A.m[U]`, `m[U]` si analizzano già).
- `interpreter.cpp`:
  - `templateObj` con il genere metodo e il template legato;
  - `instanceObj::loadDirect` lega un template al primo accesso; `GENERIC_INST`/`SLICE` sul template
    legato e su quello della classe;
  - `LOAD_PARTIPO` con un solo nome;
  - `metodoDelleBasi` e `inheritedObj` con i template, `inherited(x)` con gli argomenti correnti;
  - `expandBaseClasses`, `checkMetodiSpeciali`, `checkAccessori`.
- `verify.cpp`: le unità dei metodi generici (oggi ferme sul `COMMENT`).
- Test: nuovi fixture `test/metodi_generici*.cpl`; si aggiornano `test/generici_vincoli.cpl` e
  `test/funzioni_generiche_err.cpl`.
- Documentazione: `AGENTS.md`, `docs/classi in cpl2.md`, `docs/tipi in cpl2.md`.
