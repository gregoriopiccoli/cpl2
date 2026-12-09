# Design: chiamata qualificata con la base

## Context

- Change `chiamata-ereditata`:
  - `inherited` emette `LOAD_INHERITED "<C> <metodo>"`;
  - a runtime `pcodeLoadInherited` spinge un `inheritedObj{istanza, classe, metodo}`;
  - `call` cerca il metodo omonimo nelle basi (`classObj::metodoDelleBasi`), `load` (`LOADX`) il
    metodo nominato;
  - lo scope di classe ha `nome` e `haBasi`, quello di funzione `nome` e `inizializzatore`.
- Oggi `A.p()` in un metodo di `B(A)` si compila `LOAD A` (via `emitAccessoNome`, che mette `A` fra i
  nomi usati della classe → `CLASSUSE A`), `LOADX p`, `CALL 0`. A runtime `classObj::load` dà un
  `unboundMethObj`, e la chiamata fallisce con `calling unbound method ...`.
- La grammatica: `ref ::= ID` (`emitAccessoNome`), `ref ::= ref DOT ID` (`LOADX`). Le basi della
  classe sono `classinherit ::= LPAR nomtipo_list RPAR`, con `nomtipo ::= dottedid` (`dottedid ::= ID`
  → `emitLoadNome`, `dottedid DOT ID` → `LOADX`).

## Goals / Non-Goals

**Goals:** `X.m` / `X.m(args)` con `X` base diretta scritta nella classe, deciso dal compilatore;
nessun costo né cambio di p-code altrove; il messaggio di ambiguità che indica la soluzione.

**Non-Goals:**
- gli antenati non diretti (il compilatore non li conosce: la base può stare in un altro modulo);
- la scrittura `X.m := v` (`assegna_x`) e `X.Dict`, che restano l'accesso alla classe;
- `inherited{X}`: non serve.

## Decisions

### D1. I nomi delle basi nello scope di classe

`dottedid` non ha valore: il testo dei nomi scritti si ricostruisce mentre si riduce. `parserState`
tiene il **testo della catena di nomi** in corso (`catenaTesto`): `dottedid ::= ID` lo azzera e ci
scrive `ID`, `dottedid DOT ID` aggiunge `.ID`. In `classinherit` serve un punto in cui registrare ogni
base: `nomtipo ::= dottedid` ha già la catena completa, ma `nomtipo` è usato anche altrove. Quindi la
lista delle basi ha non terminali propri, `classinherit ::= LPAR base_list RPAR` con `base_list` /
`base_nome ::= nomtipo`; l'azione di `base_nome` aggiunge `catenaTesto` a `scope::basi` della classe in
cima. Provato con lemon su una copia della grammatica: nessun conflitto. Con un nome generico
(`A[int]`) la base resta registrata, perché è già un `COMMENT` non eseguibile.

### D2. La catena di `ref` e la riscrittura

Per `ref` la stessa idea, con l'intervallo emesso:
- `ref ::= ID`: `refCatena = {testo: ID, inizio: emit_pos() prima, fine: emit_pos() dopo, locale:
  il nome è locale nel metodo, nu: numero dei nomi usati della classe prima}`.
- `ref ::= ref DOT ID(v)`: se la catena è **continua** (`refCatena.fine == emit_pos()`, cioè niente è
  stato emesso dopo il suo ultimo pezzo) e non locale, e se `scopeInMetodo` è vero (non in un
  inizializzatore), e se `refCatena.testo` è la base `k` della classe:
  - `emit_tronca(refCatena.inizio)` toglie `LOAD X` (o `LOAD m`, `LOADX A`);
  - si riportano i nomi usati della classe a `nu`, quindi niente `CLASSUSE X` né `CLASSUSE m`;
  - si emette `LOAD_INHERITED "<C> <metodo> <k>"` e poi `LOADX v`.

  Altrimenti `LOADX v` come oggi. Poi la catena si estende (`.v`, nuova `fine`) o si invalida.
- Ogni altra regola di `ref` invalida la catena (`fine = -1`).

È "continua" perché fra `ref ::= ID` e la riduzione di `ref DOT ID` lemon non riduce altro: i due pezzi
arrivano uno dopo l'altro. Il confronto delle posizioni rende la regola sicura anche se una catena
vecchia restasse in memoria. `emit_tronca` esiste già (usato per `INT_MIN`).

Il nome locale si decide con le regole di `emitAccessoNome`: posizione nello scope di funzione (frame,
blocchi, parametri, riferimenti). Un nome del modulo non conta, perché è proprio il caso della classe.

### D3. Runtime: il terzo campo

`LOAD_INHERITED "<C> <metodo> <k>"`: `pcodeLoadInherited` legge `k` (-1 se assente) e lo passa
all'`inheritedObj`. `metodoDelleBasi(intern, istanza, k)`: con `k >= 0` guarda solo
`baseClasses[k]`; manca il nome → `inherited: <m>.X does not define q`, attributo → `x is not a
method`. Con `k = -1` è quella di oggi, con il messaggio di ambiguità esteso (D4). `k` fuori range
(p-code scritto a mano) → `inherited: invalid base`.

Il metodo corrente nell'operando serve solo a `call` (`inherited(args)`). La forma qualificata usa
sempre `LOADX`, ma l'operando resta uniforme.

### D4. Il messaggio di ambiguità

`inherited: p is ambiguous in q.ddd: call derivata.p or d2.p`: le basi che definiscono il nome (con
metodi diversi), nell'ordine dell'elenco; nome semplice se la base ha lo stesso modulo (`superlevel`)
della classe, altrimenti `getName()` (`m.A`). Con più di due basi: `call A1.p, A2.p or A3.p`.

### D5. Classi e accesso statico

`classi.cpl` vieta l'accesso alla classe dall'esterno (`Punto.x`) e lascia solo `inherited`. Questa
forma è un'eccezione equivalente: lo stesso significato di `inherited` ristretto a una base, solo nei
metodi della derivata. Va annotata lì.

## Risks / Trade-offs

- [Lo stesso testo `X.m` ha due significati a seconda del contesto] → regola lessicale e documentata;
  l'alternativa `inherited{X}` è rimasta nel ragionamento ma non serve.
- [Un nome locale con il nome di una base la nasconde] → è la regola di ogni nome locale; c'è uno
  scenario.
- [`X.m` è sempre opaco per `verify`] → come `inherited`.

## Migration Plan

Nessuna: il p-code cambia solo per `Base.m` dentro i metodi delle derivate, che oggi fallisce sempre.
Il `.pcd` vecchio con `LOAD_INHERITED` a due campi resta valido.
