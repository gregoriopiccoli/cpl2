# Proposal

## Why

Una matrice o un tensore si indicizzano oggi con una catena (`a[1][2][1]`) o, per una classe, con una
tupla come indice (`m[|i, j|]`, metodo `Slice`). La forma naturale `a[1,2,1] := b[1,1,0]` non c'e':
anzi, `a[i, j]` in un'espressione e' gia' sintassi valida, ma vuol dire **istanziare un generico**
(`vector[int, 10]`, `f[T, n]`), e su un array si ferma a runtime. Il `todo` e `AGENTS.md` tengono da
tempo `Multislice` fra le cose da fare. Serve l'indicizzazione con piu' indici, in lettura e in
scrittura, per i contenitori built-in e per le classi, senza rompere l'istanziazione dei generici.

## What Changes

- **Grammatica:** in un'espressione `r[e1, e2, ..., en]` (n >= 2) accetta espressioni qualunque in ogni
  posizione (oggi dopo la virgola solo tipi e letterali), piu' i tipi che iniziano con una parola
  riservata (`int`, `array[int]`, ...) come oggi. Nuova forma di assegnazione `r[e1, ..., en] := v`.
- **Due pcode nuovi:** `MULTISLICE n` (160) e `MULTISTORESLICE n` (161). Le forme con la virgola in
  un'espressione emettono `MULTISLICE n` al posto di `GENERIC_INST n`: e' il **valore indicizzato a
  decidere** a runtime, come gia' fa `SLICE` (`mia[punto]`): un template (classe, func o metodo
  generico) si istanzia con gli n argomenti esattamente come con `GENERIC_INST n`; ogni altro valore
  si indicizza con piu' indici.
- **Contenitori built-in:** `a[i, j, k]` e' la **catena** `a[i][j][k]` (array, dict, tuple, anche misti),
  `a[i, j, k] := v` e' `a[i][j][k] := v` (con i controlli di indice, tipo e `const` dell'ultimo
  contenitore).
- **Metodi speciali `Multislice` e `Multistoreslice`** delle classi: `c[i, j]` chiama
  `c.Multislice(i, j)`, `c[i, j] := v` chiama `c.Multistoreslice(v, i, j)` (il valore per primo, cosi'
  gli indici possono essere variadici: `proc Multistoreslice(float v, int idx ...)`). Si chiamano con
  le regole normali delle chiamate (numero di indici, default, variadici). Alla chiusura della classe:
  `Multislice` deve essere una `func` e `Multistoreslice` una `proc` con almeno due parametri, non
  generici. Senza il metodo: `class m.C: Multislice not defined` / `Multistoreslice not defined`.
- Nessun cambio di formato del p-code (solo pcode nuovi): un `.pcd` vecchio ha `GENERIC_INST` e gira
  come prima; un `.pcd` nuovo non gira su un interprete vecchio.
- `verify`: `MULTISLICE` su un generico del modulo vale come `GENERIC_INST` (istanziazioni risolte,
  parametri valore), altrimenti e' opaco come `SLICE`; `MULTISTORESLICE` opaco come `STORESLICE`.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `indexed-access`: piu' indici in lettura e scrittura sui contenitori built-in.
- `class-special-methods`: `Multislice` e `Multistoreslice`.
- `generic-syntax`: l'istanziazione con piu' argomenti in un'espressione passa da `MULTISLICE`.
- `contract-verifier`: i due pcode nuovi.

## Impact

- `cpl2.gram` (regole di `ref` e `aexpr`, nuovo `indice_list`), `cpl2.c`/`cpl2.h` rigenerati;
  `parser.c` (`testiToken` invariati: nessun token nuovo).
- `pcodes.h`/`pcodes.c` (160, 161, `MAX_PCODE`), `interpreter.cpp`/`pcodeinterp.h` (pcode, `obj::multislice`
  /`multistoreslice`, `instanceObj`, `classObj::checkMetodiSpeciali`), `verify.cpp`.
- Fixture: `test/indici_multipli.cpl` (+ `.out`), `test/indici_multipli_err.cpl`; tutte quelle dei
  generici devono restare uguali nell'output (il loro p-code cambia: `MULTISLICE` al posto di
  `GENERIC_INST` nelle espressioni).
- Manuali: `docs/tipi in cpl2.md` (contenitori), `docs/classi in cpl2.md` (metodi speciali),
  `docs/generici in cpl2.md` (istanziazione in un'espressione); `AGENTS.md`, `todo.md`.
