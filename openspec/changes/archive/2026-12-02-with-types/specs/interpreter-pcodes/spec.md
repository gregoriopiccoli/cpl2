# Spec Delta

## ADDED Requirements

### Requirement: Esecuzione del p-code WITH_TYPE

L'interprete SHALL eseguire il p-code `WITH_TYPE`, che riceve il tipo base in cima allo stack di
esecuzione. SHALL costruire un oggetto tipo con `with` che tiene il tipo base e l'intervallo di
p-code del predicato, lo SHALL lasciare al posto del tipo base, e SHALL saltare il predicato
portando il program counter oltre l'`ENDWITH` corrispondente. L'inizio dell'intervallo SHALL
essere l'istruzione subito dopo `WITH_TYPE`.

#### Scenario: Costruzione del tipo con with

- **WHEN** viene eseguito `INT_TYPE` seguito da `WITH_TYPE` e dal predicato `LOAD this`, `INT_CONST 0`, `GT`, `ENDWITH` quando lo stack contiene il tipo `int`
- **THEN** in cima allo stack resta un unico oggetto tipo con `with`, con tipo base `int`, e il predicato non viene eseguito

#### Scenario: Salto del predicato

- **WHEN** viene eseguito `WITH_TYPE` con un predicato che stampa e le istruzioni successive all'`ENDWITH` continuano il programma
- **THEN** il predicato non stampa niente e l'esecuzione riprende dall'istruzione dopo `ENDWITH`

### Requirement: WITH_TYPE trova l'ENDWITH anche annidato

La ricerca dell'`ENDWITH` da parte di `WITH_TYPE` SHALL tenere conto dei `WITH_TYPE` annidati
dentro il predicato, fermandosi solo all'`ENDWITH` che chiude il `WITH_TYPE` corrente. Se
l'`ENDWITH` non esiste, l'esecuzione SHALL fermarsi con un errore a runtime.

#### Scenario: WITH_TYPE annidato

- **WHEN** il predicato contiene a sua volta un `WITH_TYPE` ... `ENDWITH`
- **THEN** il primo `WITH_TYPE` si ferma al proprio `ENDWITH`, non a quello annidato

#### Scenario: ENDWITH mancante

- **WHEN** viene eseguito un `WITH_TYPE` senza un `ENDWITH` corrispondente nel programma
- **THEN** l'esecuzione fallisce con un errore a runtime che nomina `WITH_TYPE` e `ENDWITH`

### Requirement: Esecuzione del p-code ENDWITH

L'interprete SHALL eseguire il p-code `ENDWITH` fermando la valutazione in corso, senza toccare lo
stack di esecuzione: il valore del predicato resta in cima. `ENDWITH` viene raggiunto solo
durante la valutazione di un predicato; durante l'esecuzione normale il `WITH_TYPE` lo salta.

#### Scenario: Fine del predicato

- **WHEN** la valutazione di un predicato raggiunge `ENDWITH`
- **THEN** l'esecuzione si ferma, lo stack non cambia e il valore del predicato resta in cima

### Requirement: WITH_TYPE e ENDWITH nella rappresentazione leggibile

`asm` SHALL riconoscere i p-code `WITH_TYPE` e `ENDWITH` e SHALL stamparli con quei nomi nella
rappresentazione leggibile del p-code; la conversione inversa SHALL li ritradurre negli stessi
codici.

#### Scenario: Elenco leggibile

- **WHEN** un programma contiene un tipo con `with` compilato e lo si passa ad `asm`
- **THEN** l'elenco mostra `WITH_TYPE` e `ENDWITH` sui rispettivi p-code
