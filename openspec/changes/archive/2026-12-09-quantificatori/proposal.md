# Proposta: quantificatori `all` ed `exists`

## Why

I contratti oggi possono parlare di un valore alla volta: `post result.Len = a.Len` sì, "ogni
elemento del risultato è positivo" no, se non con una func scritta apposta. È la forma A decisa in
`purefunctions.cpl` §15.1: `all` ed `exists` sono **predicati**, come `and`/`or`, non cicli. Servono a
scrivere `pre`/`post`/`assert` leggibili sulle collezioni e sugli intervalli di interi. Con la change
`variabile-nella-testa` la loro variabile si dichiara come quella di un `for each` con il tipo.

## What Changes

- Due espressioni nuove, che valgono `true` o `false`:
  ```
  all int v in a : v > 0                         ogni elemento di una collezione
  all int v, int i in a : v >= i                 valore e chiave, come for each v, k
  exists str s in nomi : s = "x"
  all int i := 0 to a.Len - 2 : a[i] <= a[i+1]   intervallo di interi, come il for
  exists int i := 10 downto 0 step -2 : f(i)
  ```
  Collezioni: array, dict, tuple, enum (come `for each`). Intervalli: `to`/`downto` con `step`
  facoltativo, come il `for`.
- La variabile è **sempre dichiarata** dal quantificatore, con il tipo obbligatorio: è una variabile
  di blocco (nome nascosto), visibile solo nel predicato, non nella collezione né negli estremi, e
  non esiste dopo. Con due variabili entrambe hanno il tipo (stesso errore del `for each`: `declare
  both 'v' and 'k' in the loop head, or neither`). Un nome già dichiarato nello stesso corpo è
  `already declared outside this block`. A ogni giro il valore segue le regole di `:=`
  (promozione, `--typecheck`).
- **Semantica:**
  - cortocircuito come `and`/`or`: `all` si ferma al primo predicato falso, `exists` al primo vero;
  - collezione o intervallo vuoti: `all` è `true`, `exists` è `false`;
  - un predicato che non è un bool è l'errore di `if`/`and`: `the condition is not a bool: <v>`;
  - collezione ed estremi si valutano una volta, prima del primo predicato.
- **Precedenza:** il predicato si estende il più possibile a destra (`all ... : a and b` quantifica
  `a and b`), come il secondo operando di `implies`. Per usarlo come operando servono le parentesi:
  `(all int v in a : v > 0) and ok`.
- Ammesso in **ogni espressione**, non solo nei contratti: `pre`, `post` (con `old`), `assert`,
  `assume`, `if`, assegnazioni.
- `all` ed `exists` diventano parole riservate (**BREAKING**: nessun fixture né sorgente le usa come
  nome).
- **Nessun pcode nuovo:** il quantificatore si compila con i pcode del `for each` e del `for`
  (`BLOCK_VAR`, `FOREACH_*`, `FOR_TO`/`FOR_TEST`/`FOR_NEXT`, `IF_FALSE`, `TRUE`/`FALSE`).
- `verify` attraversa il quantificatore come un ciclo: il risultato è un bool approssimato. Non si
  ferma con `unsupported` e non dichiara mai `proved` o `refuted` a torto.

## Capabilities

### New Capabilities

- `quantifiers`: le espressioni `all`/`exists` su collezioni e intervalli di interi, la variabile
  dichiarata nella testa, cortocircuito, collezione vuota, errori, precedenza.

### Modified Capabilities

- `contract-verifier`: i quantificatori nei contratti (risultato approssimato, nessun `unsupported`).

## Impact

- `cpl2.gram`: `lexpr ::= quant_testa lexpr` e le teste (provato con lemon: nessun conflitto),
  riusando `testa_var`/`testa_nome` della change `variabile-nella-testa`; `cpl2.c`/`cpl2.h`
  rigenerati.
- `parser.c`: parole riservate `all`, `exists` (`getTokenCodeFromString`, `testiToken[]`), le azioni
  delle teste e della fine (blocco di testa, riserva e attivazione delle variabili, etichette).
- `verify.cpp`: probabilmente niente (i pcode sono già modellati); da controllare con un caso di prova.
- Test: fixture nuovo `test/quantificatori.cpl` + `.out` (errori runtime in `try`/`catch`),
  `test/quantificatori_err.cpl` compile-only, un caso in `test/verifica/`; `cmp` del p-code dei
  fixture esistenti.
- `AGENTS.md`: paragrafo sui quantificatori; `purefunctions.cpl` §15.1 aggiornato (il tipo ora è
  obbligatorio; il dominio "tipo" resta fuori).
- Fuori: il dominio tipo (`all point z : ...`, non eseguibile, solo per `verify`); i quantificatori
  come formule SMT in `verify` (servono array e contenitori nel modello); i predicati di libreria
  (`Sorted`, `Permutation`..., §15.2); `old` che fotografa il contenuto (§15.3).
