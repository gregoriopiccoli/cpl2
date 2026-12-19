# Design

## Context

In un'espressione `r[x]` emette `SLICE` (`ref ::= ref LSQ expr RSQ`), che su un template istanzia
(`templateObj::slice`) e su un contenitore o un'istanza indicizza (`obj::slice`, `instanceObj::slice`
che chiama `Slice`). Con la virgola, `ref ::= ref LSQ expr COMMA targ_list RSQ` e `ref LSQ kwt COMMA
targ_list RSQ` emettono `GENERIC_INST n`: dopo la virgola sono ammessi solo `targ` (un tipo o un
letterale). Un nome e' sia un tipo sia una variabile (`LOAD`), quindi il compilatore non distingue
`m[i, j]` da `pila[T, n]`. L'assegnazione ha solo `aexpr ::= ref LSQ expr RSQ ASSIGN expr`
(`STORESLICE`). Decisioni del proprietario (2026-12-19): nomi `Multislice`/`Multistoreslice`; gli
indici come argomenti, il valore per primo in `Multistoreslice`; sui built-in la catena; un'istanza
senza il metodo e' un errore.

## Goals / Non-Goals

**Goals:**
- `a[e1, ..., en]` e `a[e1, ..., en] := v` con espressioni qualunque, n >= 2.
- I generici si istanziano come oggi, con lo stesso risultato e gli stessi messaggi.
- Classi con `Multislice`/`Multistoreslice`; catena sui built-in.
- Nessun costo su `SLICE`/`STORESLICE` e sulle chiamate.

**Non-Goals:**
- Intervalli (`a[1:3]`), indici negativi, `a[i, ..]`: niente slicing per sottoarray.
- Unioni, `!`, `with` e firme scritti direttamente come argomenti di tipo in un'espressione: restano
  "usa un alias `type`" (oggi passavano dopo la virgola: vedi D1).
- `@a[i, j]` (riferimento a un elemento).

## Decisions

### D1. Una sola lista di indici in un'espressione
Le due regole con la virgola diventano `ref ::= ref LSQ indice COMMA indice_list(N) RSQ`, con
`indice ::= expr | kwt` (`kwt`: i tipi che iniziano con una parola riservata, come oggi in prima
posizione) e l'azione `emit_i(P_MULTISLICE, N+1)`. Restano: `ref LSQ expr RSQ` (`SLICE`), `ref LSQ kwt
RSQ` (`GENERIC_INST 1`), e tutta la grammatica dei **tipi** (`btype`/`nomtipo ::= ... LSQ targ_list
RSQ`, `GENERIC_INST`), dove `targ` non cambia: `var vector[int, int|str] x` funziona come oggi.
Prezzo: in un'espressione, dopo la virgola, un tipo che non inizia con una parola riservata e non e'
un nome (`int|str`, `T!`, `(int: int)`) non si scrive piu' direttamente: serve un alias, come gia' in
prima posizione. Nessuna fixture lo usa. I letterali (`10`, `-1`, `"a"`, `#2026-01-01#`, `true`)
sono espressioni: stesso p-code di prima (`INT_CONST`, ...; `-1` diventa `INT_CONST 1` `UMINUS` invece
di `INT_CONST -1`: stesso valore). Da verificare con lemon: zero conflitti, se no si restringe
`indice` dopo la virgola.
Assegnazione: `aexpr ::= ref LSQ indice COMMA indice_list(N) RSQ ASSIGN expr` con
`emit_i(P_MULTISTORESLICE, N+1)`: il valore e' compilato per ultimo, quindi sullo stack c'e'
`[contenitore, i1..in, v]` come per `STORESLICE`.

### D2. `MULTISLICE n` decide sul valore
`pcodeMultiSlice::exec`: stack `[r, i1..in]`. Se `r` e' un template (`templateObj`, `templateLegato`)
fa esattamente cio' che fa `pcodeGenericInst` con n (si riusa la sua funzione, nessun messaggio
nuovo); altrimenti `r->multislice(n, interp)`. Il controllo "e' un template" usa una virtuale gia'
presente o una nuova in `obj` (`istanziabile()`, false di default): niente `dynamic_cast`.
`MULTISTORESLICE n`: stack `[r, i1..in, v]`, `r->multistoreslice(n, interp)`, lascia `v` (come
`STORESLICE`). Entrambi fuori da `pcodejump[]`. Come per `pcodeSlice`/`pcodeEq`, contenitore e
indici **restano sullo stack** finche' il metodo gira (il GC li vede, `sp` coerente), poi si tolgono.

### D3. La catena sui built-in
Default in `obj`: `multislice` = `slice` ripetuto (`x = r; for k: x = x->slice(ik)`), ogni passo con i
suoi errori (`array: index 5 out of range`, `slicing an array with a non integer index`, chiave di
dict assente, `nil` intermedio: l'errore di `slice` di nil); `multistoreslice` = `slice` per i primi
n-1, `storeslice(in, v)` sull'ultimo, quindi promozione, `--typecheck` e `const` sono quelli
dell'ultimo contenitore. Un elemento intermedio che e' un'istanza usa il suo `Slice`: la catena
passa da `obj::slice` virtuale.

### D4. I metodi speciali
`checkMetodiSpeciali()`: `posMultislice` (func, qualunque numero di parametri >= 1? -> si chiede solo
che sia una `func`, `Multislice must be a func`) e `posMultistoreslice` (proc con almeno due parametri,
`Multistoreslice must be a proc with at least two parameters`), non generici, membri ereditati
compresi. `instanceObj::multislice`: senza metodo `class m.C: Multislice not defined`; con il metodo,
come `instanceObj::slice`: il metodo legato sullo stack, gli n indici copiati sopra, `call(n, in)`,
risultato. `multistoreslice`: metodo, `v`, gli n indici, `call(n+1, in)`. Il numero di indici e i tipi
sono controllati dalla chiamata (`too many parameters calling Multislice`, `-c`). Come `Slice`, la
chiamata implicita non e' controllata in un contesto puro.

### D5. p-code e versioni
Solo pcode nuovi: nessun `PCODE_VERSIONE`. Un `.pcd` vecchio contiene `GENERIC_INST` nelle espressioni
e gira come prima. Il p-code delle fixture dei generici cambia (`MULTISLICE` al posto di
`GENERIC_INST` nelle espressioni con la virgola), l'output no. Le fixture di `test/pcd_vecchi/`
(compilate prima) restano come sono e provano che `GENERIC_INST` continua a funzionare.

### D6. verify
`passo()` per `P_MULTISLICE`: se il valore indicizzato porta `generica` o `modello` (un generico del
modulo) si comporta come `GENERIC_INST` (le istanziazioni `f[int](x)` risolte, i parametri valore di
`vector[int,10]()`), altrimenti come `SLICE` (opaco: effetti e valore arbitrario, ricevente di tag 3).
`P_MULTISTORESLICE`: come `STORESLICE`, con n+1 operandi. I `.ver` esistenti devono restare uguali.

## Risks / Trade-offs

- **Conflitti di lemon** fra `expr` e `kwt` nella lista (D1): `kwt` e' gia' accanto a `expr` in
  prima posizione senza conflitti; da controllare.
- **Tipi scritti dopo la virgola** in un'espressione (D1): una restrizione nuova, documentata.
- **Un valore che e' insieme template e contenitore** non esiste: nessuna ambiguita' a runtime.

## Open Questions

(nessuna)
