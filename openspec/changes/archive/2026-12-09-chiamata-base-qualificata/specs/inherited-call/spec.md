## ADDED Requirements

### Requirement: Chiamata qualificata con una base diretta
In un metodo della classe `C`, `X.m` SHALL dare il metodo `m` della base `X` legato all'istanza corrente,
e `X.m(args)` SHALL chiamarlo, quando `X` è scritto nell'elenco delle basi di `C` (anche con il punto,
`m.A`) e non è un nome locale del metodo. Il metodo SHALL essere la versione visibile in `X` (propria o
ereditata da un suo antenato), cercata solo in `X`, quindi mai ambigua.

#### Scenario: due basi
- **WHEN** viene eseguito `q.cpl` con `ddd(derivata, d2)` il cui `p(int i)` stampa `p in ddd i:` e `i`, poi chiama `derivata.p(i)` e `d2.p(i)`, con `ddd().p(1)`
- **THEN** vengono stampati `p in ddd i:1`, `p in derivata i:1`, `p di base i:2` e `p in d2 i:1`

#### Scenario: func della base con il risultato
- **WHEN** `ddd` ha `func int g()` che ritorna `d2.f() + 1` e `base.f()` ritorna `100`
- **THEN** `? ddd().g()` stampa `101`

#### Scenario: base con il punto
- **WHEN** il modulo `m` definisce `A` con `func int f()` che ritorna `1`, e un programma con `import m` definisce `B(m.A)` con `f()` che ritorna `m.A.f() + 10`
- **THEN** `? B().f()` stampa `11`

#### Scenario: il metodo come valore
- **WHEN** in un metodo di `B(A)` viene eseguito `var any g := A.f` e poi `? g()`
- **THEN** viene stampato il risultato di `A.f` sull'istanza corrente

#### Scenario: la base nascosta da un nome locale
- **WHEN** un metodo di `B(A)` dichiara `var any A := x` (un'istanza di un'altra classe con `f()`) e chiama `A.f()`
- **THEN** viene chiamato `f` di quell'istanza, non la versione della base

### Requirement: Fuori da un metodo derivato X.m resta l'accesso alla classe
`X.m` SHALL compilarsi come oggi (lettura del nome `X`, poi `LOADX m`) nel modulo, nelle func del
modulo, negli inizializzatori degli attributi e nei metodi di una classe che non ha `X` scritto fra le
basi (anche quando `X` è un antenato non diretto). Il p-code di questi casi SHALL restare identico.

#### Scenario: antenato non diretto
- **WHEN** in un metodo di `ddd(derivata, d2)` viene chiamato `base.p(1)`, con `base` base di `derivata`
- **THEN** l'esecuzione fallisce come oggi per un accesso alla classe (`calling unbound method ...`)

#### Scenario: programmi esistenti
- **WHEN** si compilano i fixture esistenti
- **THEN** il p-code è identico a quello prodotto prima della modifica

### Requirement: Errori della chiamata qualificata
Con la base indicata, se la base non definisce il nome SHALL essere l'errore `inherited: <m>.X does not
define q`, se il nome è un attributo `inherited: x is not a method`; gli errori SHALL essere sulla riga
della chiamata.

#### Scenario: la base non lo definisce
- **WHEN** un metodo di `B(A)` chiama `A.q()` e `A` non ha `q`
- **THEN** l'esecuzione fallisce con `inherited: <modulo>.A does not define q`

#### Scenario: attributo
- **WHEN** `A` ha `var int x` e un metodo di `B(A)` legge `A.x`
- **THEN** l'esecuzione fallisce con `inherited: x is not a method`

## MODIFIED Requirements

### Requirement: Errori a runtime
Se nessuna base definisce il nome SHALL essere l'errore `inherited: no base class of <m>.C defines p`;
se due basi lo definiscono con metodi diversi `inherited: p is ambiguous in <m>.C: call A1.p or A2.p`,
con le basi che lo definiscono, ciascuna con il nome semplice se è nello stesso modulo di `C` e come
`<modulo>.<nome>` altrimenti (uno stesso metodo arrivato per due strade non è ambiguo); se il nome della base è un attributo `inherited: x is not a method`. Gli
errori SHALL essere sulla riga di `inherited`.

#### Scenario: nessuna base lo definisce
- **WHEN** `B(A).q()` chiama `inherited()` e `A` non ha `q`
- **THEN** l'esecuzione fallisce con `inherited: no base class of <modulo>.B defines q`

#### Scenario: ambiguo
- **WHEN** `A1` e `A2` definiscono ciascuna `p()`, `C(A1, A2)` ridefinisce `p()` che chiama `inherited()`
- **THEN** l'esecuzione fallisce con `inherited: p is ambiguous in <modulo>.C: call A1.p or A2.p`

#### Scenario: attributo
- **WHEN** `A` ha `var int x` e `B(A).f()` legge `inherited.x`
- **THEN** l'esecuzione fallisce con `inherited: x is not a method`
