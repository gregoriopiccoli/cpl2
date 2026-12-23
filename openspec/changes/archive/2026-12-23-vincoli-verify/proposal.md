# Proposta: verify controlla i vincoli delle generiche

## Why

Un'istanziazione di una generica controlla, a ogni chiamata, che ogni argomento di tipo soddisfi i
vincoli del suo parametro. In `pf.cpl` la proc `proc [T<a_any>] q(T x)` (con `type array[any] a_any`)
è chiamata alla riga 37 con `q({})`: l'inferenza deduce `T = dict[any]` dal dict letterale e
l'interprete si ferma con `pf:37: proc pf.q: dict[any] does not satisfy the constraint array[any] of
T`. `verify` non dice niente: una generica con vincoli non si risolve mai, e una chiamata del template
senza argomenti di tipo è opaca. Lo stesso vale per le istanziazioni scritte (`q[dict[any]]({})`) e per
le classi generiche (`pila[int]` con `class [T<ordinabile>] pila`). Sono errori che `verify` può
decidere dai tipi che già conosce.

## What Changes

- **Nuovo obbligo `constraint T of f`** (`f` una func, proc o classe generica del modulo, `T` un suo
  parametro di tipo) a ogni istanziazione: il tipo dato o dedotto per `T` sta in ogni vincolo di `T`.
  Come `type of x`: `proved`, `refuted` o `not proved`.
  - **Istanziazione scritta** (`f[int]`, `q[dict[any]]`, `pila[int]`, anche con un argomento solo o
    più argomenti): deciso senza solver dagli argomenti scritti; un `refuted` stampa `  error:` con il
    messaggio dell'interprete.
  - **Chiamata inferita** di una func o proc generica del modulo (`q({})`): il tipo dedotto da ogni
    argomento il cui parametro è scritto `T` o `T!`, come fa l'interprete (il tipo del valore: un
    letterale aperto è `array[any]`/`dict[any]`, un contenitore marcato il suo tipo, un'istanza la sua
    classe). Quando il tipo dipende dal valore (un parametro `int|str`) decide il solver, con il
    controesempio; quando `verify` ne conosce solo un limite superiore (un parametro `array[int]`, che
    contiene un array marcato con un sottotipo) basta il limite per `proved`.
- **Nuovo obbligo `type arguments of f`** per un'istanziazione scritta: il numero degli argomenti di
  tipo (`takes 1 type arguments, got 2`) e un argomento che non è un tipo (`5 is not a type`); certo,
  con `error:`.
- **Chiamate risolte** (modifica del requisito "Le istanziazioni di una generica senza vincoli sono
  risolte"): una func o proc generica del modulo **con vincoli** si risolve come quelle senza (`pre of
  f`, i `post`, `type of` sugli argomenti) quando i vincoli sono certamente soddisfatti; una chiamata
  **inferita** si risolve quando ogni parametro di tipo è dedotto con esattezza dagli argomenti, con
  gli stessi tipi che dedurrebbe l'interprete.

**Fuori:** le generiche con parametri valore (restano come oggi, con `infer n of p`); i metodi generici
(`templateLegato`); i vincoli nei tipi dei parametri di una funzione (`proc r(pila[dict[any]] p)`,
controllati dall'interprete alla dichiarazione di `r`); l'errore `cannot infer T` (deduzioni in
conflitto, nessun argomento da cui dedurre); la deduzione attraverso `array[T]`, `dict[T]`, tuple e
classi generiche nei parametri (`pila[T] p`).

## Capabilities

### New Capabilities

### Modified Capabilities
- `contract-verifier`: due obblighi nuovi (`constraint T of f`, `type arguments of f`) e la modifica
  del requisito sulle istanziazioni risolte (anche con vincoli, anche inferite).

## Impact

- `verify.cpp`: una tabella dei template del modulo (parametri, vincoli come tipi completi, parametri
  valore) letta dal p-code prima di `GENERIC_FUNC`/`GENERIC_CLASS`; il controllo in `GENERIC_INST`,
  `MULTISLICE` e `SLICE` su un template, e in `chiamata()` per un template chiamato; la deduzione del
  tipo di un valore; il "certamente non sottotipo".
- Le `.ver` con generiche vincolate cambiano (`funzioni_generiche`, `classi_generiche`, forse
  `inferenza_funzioni`, `metodi_generici`): nuove righe `constraint ...`, chiamate risolte.
- Test: `test/verifica/vincoli.cpl` + `.ver`, i casi confutati in `controesempi.cpl`, una directory
  `test/verifica/vincoli/` con un caso per messaggio certo confrontato con l'interprete da
  `verify_test.sh`.
- Manuali: `docs/verify in cpl2.md` (sezioni 3, 5.4, 8), `docs/generici in cpl2.md` se dice che
  `verify` non controlla i vincoli; `verify.cpl` (voce 5.7), `AGENTS.md`.
- Nessun cambiamento all'interprete, al compilatore, al p-code.
