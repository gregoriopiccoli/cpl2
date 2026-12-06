# Proposal

## Why

Una proc non può restituire più di un valore né modificare una variabile del chiamante: oggi
servono un contenitore o un'istanza passati apposta. La sintassi dei parametri per referenza esiste
già (`int@ x` nella dichiarazione, `@nome` alla chiamata) ma compila in `PARM_REF`/`LOADREF`, due
pcode non implementati.

## What Changes

- `proc p(int@ x)` dichiara un parametro **per referenza**; alla chiamata si passa `@nome`
  (`p(@byref)`, anche per nome: `p(x:=@byref)`). Ogni lettura di `x` nel corpo legge la variabile
  `byref` del chiamante, ogni scrittura la scrive subito (referenza vera, non copia-in/copia-out).
- `@nome` indica una variabile: locale, del modulo o campo dell'istanza nel metodo. Se `nome` è a
  sua volta un parametro per referenza si passa la stessa variabile originale.
- **Tipi uguali**: il tipo dichiarato della variabile deve essere uguale a quello del parametro
  (sempre, con e senza `--typecheck`); le scritture passano dalla variabile (promozione e check
  come un'assegnazione).
- Un parametro per referenza **non passato** non è un errore: è legato a una variabile privata della
  chiamata (parametro di uscita opzionale), inizializzata col default `T@ x := espr` o `nil`.
- Errori a runtime: parametro per referenza senza `@`, `@` a un parametro normale (o
  a un variadico, a un built-in), tipi diversi, `@` di un nome che non è una variabile, parametro per
  referenza usato come variabile di `for`/`for each`.
- **BREAKING** (solo sintassi mai eseguibile): `@nome` è ammesso solo come argomento di una
  chiamata; `@x := 1`, `@x.Len()`, `var any r := @x` diventano errori di sintassi (prima
  compilavano in un `LOADREF` che falliva a runtime).
- La firma stampa `int@ x` (`int@` senza nomi); nel sottotipo tra firme un parametro per referenza
  corrisponde solo a un parametro per referenza dello stesso tipo.
- Nessun costo per le chiamate e gli accessi che non usano referenze.

## Capabilities

### New Capabilities
- `reference-parameters`: dichiarazione e passaggio per referenza, lettura e scrittura attraverso
  la referenza, regole di tipo, errori, stampa nella firma.

### Modified Capabilities
<!-- nessuna: i parametri per nome, i variadici e le chiamate posizionali non cambiano requisiti -->

## Impact

- `cpl2.gram`: `@nome` passa da `ref` a `par_expr` (con il flag dei parametri per nome); flag "per
  referenza" nello scope per `type AT ID`; regola `type AT ID ASSIGN expr` (default) riattivata.
  Rigenerare `cpl2.c`/`cpl2.h`.
- `parser.c`: flag per referenza nello scope della funzione, `emitAccessoNome` emette i nuovi pcode.
- `pcodes.h`/`pcodes.c`: `LOAD_REF_LOCAL` (129), `STORE_REF_LOCAL` (130), `PARM_REF_DEFAULT` (131),
  `MAX_PCODE` 131.
- `interpreter.cpp`, `pcodeinterp.h`: `PARM_REF`, `LOADREF`, i due pcode nuovi, `refObj`,
  `procParm` (parametri per referenza, nome della proc), `abbinaArgomenti`, ramo lento del
  binding, `firmaType`, controlli in `FOR_TO`/`FOR_DOWNTO`/`FOREACH_VAR`/`FOREACH_KEY`.
- `AGENTS.md`: pcode implementati 108 -> 113 su 131, paragrafo sui parametri per referenza.
- Fixture `test/referenza.cpl`/`.out`, `test/referenza_err.cpl`.
