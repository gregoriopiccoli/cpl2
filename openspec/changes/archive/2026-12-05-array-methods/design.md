# Design

## Context

- `arrayObj` (`interpreter.cpp`) tiene un `vector<obj*>` e ha già `append`, `insert`, `remove`,
  `len`, usati dalle comprensioni ma senza controllo dei limiti. Non sa il proprio tipo
  dichiarato: `array[int]` vive nel tipo del nome, e `a[i] := x` non controlla gli elementi.
- Il registro dei metodi built-in (`NATIVE_METHODS`, `metodoLegato`, `cercaMetodo`) esiste per
  `str`; un tipo nuovo richiede `BI_SELF_<tipo>` e gli override di `load`/`store`.
- Le macro dei built-in conoscono solo parametri `int`/`str`/`bool` (anche `not`) e ritorni
  `int`/`str`/`bool`/`date`.
- Il tipo `any` (`?`) a runtime è `theNil` (`ANY_TYPE` lo spinge), quindi ogni stampa di tipo che
  chiama `print()` sul tipo scrive `nil`. `dictType::print` scrive `array[`.
- `a[i]` fuori dai limiti non è controllato (segmentation fault): fuori ambito.

## Goals / Non-Goals

**Goals:**
- I quattro metodi, con limiti controllati e messaggi propri.
- `any` leggibile in ogni stampa di tipo composto o di firma.

**Non-Goals:**
- Controllare gli elementi rispetto al tipo dichiarato dell'array (l'array non lo conosce).
- Correggere l'accesso per indice fuori dai limiti.
- Distinguere `any` da `nil` per un alias nudo: `type any a` e `? a` stampa ancora `nil`, perché
  il valore del nome è `theNil` stesso; solo dentro firme e tipi composti si sa che è un tipo.

## Decisions

**D1 — Metodi in `NATIVE_METHODS(array)`, ricevente `arrayObj*`.** `BI_SELF_array` dà
`static_cast<arrayObj*>(o)` (non `const`: i metodi modificano). `arrayObj::load` e `store`
ricalcano quelli di `strObj` (`array: method '<nome>' not found`, `array: i metodi non si
assegnano`), con la tabella cercata una volta. I corpi usano `append`/`insert`/`remove`/`len`
esistenti dopo il controllo dei limiti: `Insert` ammette `0..len()`, `Remove` `0..len()-1`;
altrimenti `<metodo>: index fuori dai limiti`.

**D2 — `P_ANY` e `BI_RIT_any`.** Un genere di parametro `bi_any`: tipo cpl2 `theNil` (cioè
`any`), tipo C++ `obj*`, valore così com'è; accetta anche `nil`. `BI_RIT_any` è `theNil`.
`Append` e `Insert` si scrivono con `BUILTIN_PROC`, `Remove` con `BUILTIN_FUNC(any, ...)`.

**D3 — Una sola funzione per stampare un tipo.** `stampaTipo(const obj* t)` restituisce `any`
quando `t` è `theNil`, altrimenti `t->print()`. La usano tutti i punti che stampano un tipo
come componente: `arrayType`, `dictType` (che diventa `dict[...]`), `tupleType`, l'unione,
`notType`, i tipi func/proc, `withType` (la base), le firme di `procParm`/func pcode (parametri e
ritorno) e `cppFunc` (parametri e ritorno). `theNil->print()` non cambia, così i valori `nil`
restano `nil`.
- *Alternativa scartata:* un oggetto tipo `any` distinto da `theNil`. Toccherebbe
  `tipoCompatibile`, `tipoIs`, `adattaTipo` e ogni confronto con `theNil` usato come tipo, per
  un beneficio di sola stampa.

**D4 — Letterale array come ricevente.** `ref ::= array_const DOT ID` emette `LOADX` dopo il
p-code del letterale (`ARRAY n`). Provata su una copia di `cpl2.gram`: lemon esce con 0, nessun
conflitto. Come per le stringhe il letterale da solo non diventa un `ref` (`[1,2][0]` resta come
oggi).

## Risks / Trade-offs

- [Output esistenti che stampano `nil` come tipo] → nessuna fixture `.out` lo contiene oggi; la
  verifica con `./runtest` lo conferma.
- [`Append` dentro un `for each` sullo stesso array] → l'array si visita dal vivo per posizione
  (spec `foreach-statement`): un `Append` nel corpo allunga il ciclo. Comportamento coerente con
  `a[i] :=`, documentato in `AGENTS.md`.
