# Proposta: vincoli dei generici

## Why

La grammatica accetta i parametri di tipo (`func [T1,T2] int f()`, `proc [T] p()`, `class [T] C`),
ma non permette di dire che cosa si chiede a `T`. Inoltre non si può nominare un generico
istanziato dove si nomina una classe: nella conformità (`<compare[int]>`, il caso aperto di
`sort.cpl`) e nell'ereditarietà (`class mia(aaa[int])`). Prima di decidere la semantica dei generici
serve fissare la sintassi, così che i sorgenti possano già scriverla e il compilatore controllarla.

## What Changes

- Un parametro di tipo può avere un **vincolo**, cioè una lista di tipi da cui deve derivare:
  `func [T1<sortable>, T2] int fff()`, `proc [T<aa[base], bb>] p()`. Il vincolo usa la stessa
  notazione `<...>` della conformità.
- Dove oggi si scrive il nome di una classe da cui derivare o a cui essere conformi, si può scrivere
  un **tipo nominale con argomenti**: `dottedid[tipo, ...]`. Questo vale nei vincoli, nella
  conformità (`class mia <aaa[int]>`, `func int rev(int a, int b) <compare[int]>`) e
  nell'ereditarietà (`class mia(aaa[int])`). Gli argomenti sono tipi completi (`aa[int|str]`,
  `aa[bb[int]]`, `aa[int with this>0]`); un nome di parametro dopo l'argomento (`aa[int x]`) è un
  errore di sintassi.
- Un generico istanziato è anche un **tipo** ovunque se ne scrive uno: `var aa[int] x`,
  `proc p(aa[int] a)`, `array[aa[int]]`, `aa[int]|str`, `is(e, aa[int])`, `type aa[int] alias`. Così
  un generico si può annidare dentro un argomento in qualunque posizione (`aa[bb[int]|str]`).
- **Solo grammatica.** Un sorgente con vincoli o con tipi nominali con argomenti compila (codice
  d'uscita 0), ma non gira: il p-code contiene un `COMMENT`, come oggi `class [T]`, e l'esecuzione
  si ferma con `pcode not implemented` prima di `FUNC`/`PROC`/`CLASS`, `INHERIT`, `IMPLEMENTS` o della
  dichiarazione della variabile. I nomi citati si leggono prima del `COMMENT`: uno che non esiste
  dà `name not found`.
- Il p-code dei sorgenti senza queste forme resta **identico byte per byte**: ereditarietà e
  conformità con nomi semplici continuano a girare come prima.
- Fuori da questa change: la semantica (controllo dei vincoli, istanziazione, parametri di tipo nel
  corpo), un generico come espressione (`Pila[int]()`, che si scontra con l'indicizzazione
  `a[i]`), i vincoli che non siano nomi (`T<int|float>`), il generico sugli `event`.

## Capabilities

### New Capabilities

- `generic-syntax`: la sintassi dei generici. Comprende i parametri di tipo di func, proc e class,
  i loro vincoli, i tipi nominali con argomenti nei vincoli, nella conformità e
  nell'ereditarietà, e il generico istanziato come tipo. Comprende anche ciò che il compilatore
  emette per queste forme finché la semantica non c'è.

### Modified Capabilities

Nessuna: l'ereditarietà e la conformità con nomi semplici non cambiano comportamento.

## Impact

- `cpl2.gram`: nuove regole `generic_par`, `nomtipo_list`, `nomtipo`, `targ_list` e
  `btype ::= dottedid LSQ targ_list RSQ`; `impl` e `classinherit` usano `nomtipo_list`; sparisce `dottedid_list`, che non avrebbe più usi.
- `cpl2.c`, `cpl2.h` rigenerati con lemon; nessun token nuovo, quindi `testiToken[]` non cambia.
- Le liste "expected" dei messaggi di errore di sintassi dopo il nome di un parametro di tipo
  contengono `'<'`.
- `test/`: una fixture compile-only con le forme nuove.
- `AGENTS.md`: l'elenco dei costrutti che compilano ma emettono `COMMENT` include le forme nuove.
- Nessun impatto su interprete, `asm`, formato del `.pcd`.
