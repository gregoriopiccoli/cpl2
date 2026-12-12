# Spec Delta

## MODIFIED Requirements

### Requirement: Il variadico posizionale raccoglie i valori in più
Una proc, func o metodo con un parametro `T nome ...` SHALL assegnare i valori posizionali ai
parametri regolari a partire dal primo e SHALL raccogliere quelli che avanzano, nell'ordine della
chiamata, in un array marcato `array[T]` legato a `nome`. Senza valori in più `nome` SHALL essere
un array vuoto marcato `array[T]`, mai `nil`. I parametri regolari non passati prendono il default
o `nil` come prima.

#### Scenario: valori in più
- **WHEN** il programma dichiara `proc pa(int a ...)` che stampa `a` e chiama `pa(1,2,3)`
- **THEN** stampa `[1,2,3]`

#### Scenario: nessun valore in più
- **WHEN** il programma dichiara `proc pb(int x, int a ...)` che stampa `x`, `a.Len` e `is(a, array[int])`, e chiama `pb(5)`
- **THEN** stampa `5`, `0` e `true`

#### Scenario: regolari con default
- **WHEN** il programma dichiara `proc pc(int x, int y:=7, int a ...)` che stampa `x`, `y`, `a.Len`, e chiama `pc(1)` e poi `pc(1,2,3,4)`
- **THEN** la prima chiamata stampa `1`, `7`, `0` e la seconda `1`, `2`, `2`

### Requirement: Il variadico nominato raccoglie i nomi non dichiarati
Una proc, func o metodo con un parametro `T nome*` SHALL assegnare ogni parametro per nome che
corrisponde a un parametro regolare a quel parametro, e SHALL raccogliere ogni altro parametro per
nome in un dict marcato `dict[T]` legato a `nome`, con il nome come chiave (`str`) e il valore
passato come valore. Senza nomi non dichiarati `nome` SHALL essere un dict vuoto marcato
`dict[T]`, mai `nil`.

#### Scenario: nomi raccolti
- **WHEN** il programma dichiara `proc pd(int d*)` che stampa `d.Keys()` e `d["b"]`, e chiama `pd(a:=1, b:=2, c:=3)`
- **THEN** stampa `[a,b,c]` e `2`

#### Scenario: nomi regolari e nomi raccolti
- **WHEN** il programma dichiara `proc pe(int x, any d*)` che stampa `x` e `d.Keys()`, e chiama `pe(1, k:="v")` e poi `pe(k:="v", x:=2)`
- **THEN** la prima chiamata stampa `1` e `[k]`, la seconda `2` e `[k]`

#### Scenario: chiamata senza nomi
- **WHEN** il programma chiama `pe(3)`
- **THEN** stampa `3` e `[]`

#### Scenario: tutti i tipi di parametro insieme
- **WHEN** il programma dichiara `proc pf(int i, str s, any a ..., any d*)` che stampa `i`, `s`, `a.Len` e `d.Keys()`, e chiama `pf(1, "x", 2, 3, z:=4)`
- **THEN** stampa `1`, `x`, `2` e `[z]`
