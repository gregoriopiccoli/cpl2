# Tasks

## 1. Riferimento del p-code attuale

- [x] 1.1 Prima di toccare la grammatica, `make` e compilare ogni `test/*.cpl` con il compilatore attuale in una directory temporanea (non in `test/`), conservando i `.pcd` come riferimento; verifica: un `.pcd` per ogni sorgente che compila

## 2. Grammatica

- [x] 2.1 `cpl2.gram`: `generic_list` diventa una lista di `generic_par` (`ID`, `ID LT nomtipo_list GT`); nuove regole `nomtipo_list` (`%type int`), `nomtipo` (`dottedid`, `dottedid LSQ targ_list RSQ` con il `COMMENT` "da fare generics ..."), `targ_list` (`type`, `targ_list COMMA type`) come da design D1-D3; verifica: la grammatica contiene le regole e nessuna azione esistente cambia
- [x] 2.2 `impl` e `classinherit` usano `nomtipo_list(N)` con la stessa azione; togliere `dottedid_list` e il suo `%type`; verifica: `grep dottedid_list cpl2.gram` non trova niente
- [x] 2.3 Rigenerare `cpl2.c`/`cpl2.h` con `lemon cpl2.gram` e ricompilare con `make`; verifica: lemon esce con 0, `cpl2.out` non contiene `conflict`, `cpl2.h` ha gli stessi `TOK_*` di prima (nessun token nuovo, `testiToken[]` invariato)
- [x] 2.4 `cpl2.gram`: `btype ::= dottedid LSQ targ_list RSQ` (design D5, emerso durante l'implementazione: senza, `<aa[bb[int]]>` era un errore di sintassi); rigenerare; verifica: lemon 0 conflitti, `cpl2.h` invariato, fixture esistenti con p-code identico

## 3. Verifica del comportamento

- [x] 3.1 Ricompilare ogni `test/*.cpl` in una directory temporanea e confrontare con `cmp` ogni `.pcd` con il riferimento di 1.1; verifica: tutti identici (spec "Il p-code senza generici non cambia")
- [x] 3.2 `test/generici_vincoli.cpl`, compile-only (senza `.out`), con le forme accettate della spec (generico come tipo compreso: `var`, parametri, `array[aa[int]]|str`, `is`, `type`, firme, annidato in un'unione): `[T1, T2]`, `[T1<sortable>, T2]`, `[K<m.ord, stampabile>, V]`, `[T<aa[base], bb>]`, `[T<aa[bb[int], int with this>0]>]`, `class mia <aaa[int]>`, `func int rev(int a, int b) <compare[int]>`, `class mia(aaa[int], m.bbb[str, any]) <ccc[int]>`, un metodo vincolato in una classe; in un commento in testa i casi di errore della spec con il messaggio atteso, verificati a mano: `proc [] p()`, `[T<>]`, `[T<int|float>]`, `<aaa[int x]>`, `<aaa[]>`, `proc [T int] p()` (la lista attesa contiene `'<'`, `','`, `']'`); verifica: `./runtest` la conta tra le passate, ed ogni caso di errore dà errore di sintassi con codice d'uscita diverso da 0
- [x] 3.3 A mano: compilare ed eseguire, con i nomi dichiarati prima, `class mia <aaa[int]>`, `class mia(aaa[int])`, `func [T<sortable>] int f()` e `var aa[int] x`; verifica: exit 1 e su stderr `pcode not implemented:` con `da fare generics`; senza dichiarare `aaa`: `aaa name not found`
- [x] 3.4 `./asm` sul `.pcd` di una classe con un metodo vincolato (`func [T<x>] int m()` in `class c ... end` che non dichiara `x` come membro, con `x` nome di modulo); verifica: nessun `CLASSUSE x` (rischio del design), oppure annotare nel design ciò che si osserva
- [x] 3.5 `make && ./runtest` completo; verifica: exit 0

## 4. Documentazione

- [x] 4.1 `AGENTS.md`, sezione "Don't assume a construct runs": accanto a `class [T] ...` citare i vincoli (`[T<a>]`) e i tipi nominali con argomenti nella conformità e nell'ereditarietà (`<a[int]>`, `(a[int])`), che compilano a `COMMENT`; verifica: il paragrafo li nomina e il conteggio dei pcode implementati resta invariato

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare la change dopo la revisione (`openspec archive vincoli-generici`).
