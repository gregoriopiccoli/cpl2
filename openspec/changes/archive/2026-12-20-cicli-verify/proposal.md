# Proposta: verify controlla gli errori dei cicli for e for each

## Why

L'interprete ferma un `for` con un passo nullo o del segno sbagliato (`i: the for step with to must
be positive`), con inizio, fine o passo che non sono interi, o con la variabile che il corpo ha reso
non intera; ferma un `for each` su un valore che non e' una collezione (`for each on a non-iterable
value: 5`), con una chiave su una tupla o un enum, o parallelo su collezioni di lunghezza diversa.
`verify` oggi **assume** che il `for` sia giusto e non dice niente sul `for each` (voci 4.1-4.4 di
`verify.cpl`, terza nella priorita' del file): `for int i := 1 to 10 step n` con `n = 0` e `for each
int v in n` con un intero sono silenziosi.

## What Changes

- **`for i`**: un obbligo all'inizio di ogni `for` (e di un quantificatore su un intervallo): inizio,
  fine e passo sono interi e il passo ha il segno del verso (`> 0` con `to`, `< 0` con `downto`). Alla
  fine di ogni giro (`FOR_NEXT`, sulla riga dell'`end`) lo stesso obbligo sulla variabile: e' ancora
  un intero (il corpo puo' averle dato `nil`). Oggi la prima e' un'ipotesi, la seconda un `operand`.
- **`for each`**: un obbligo all'inizio di ogni `for each` (e di una comprensione o di un
  quantificatore su una collezione): la collezione e' un array, un dict, una tupla o un enum (il
  tipo); con la chiave, non una tupla ne' un enum; per il `for each` parallelo (`v:w in A : B`) le
  due collezioni hanno la stessa lunghezza. Deciso quando il genere del valore e' noto (un
  letterale, una variabile o un parametro di un tipo, il risultato di un built-in, un enum del
  modulo); la lunghezza solo per due letterali, altrimenti `not proved`.
- Le regole e i nomi seguono quelli degli altri obblighi: `refuted` con controesempio su un cammino
  esatto, mai `proved` su un valore di genere ignoto.
- Fuori: la variabile non dichiarata nel contesto corrente (`for` senza tipo su un nome di un altro
  livello: e' l'obbligo `name x` per i nomi mai dichiarati, gia' fatto), un parametro per riferimento
  come variabile, i valori degli elementi (la variabile resta un valore qualunque del suo tipo).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: gli obblighi `for <i>` e `for each`.

## Impact

- `verify.cpp`: `FOR_TO`/`FOR_DOWNTO`/`FOR_NEXT` (ipotesi -> obblighi), `FOREACH_INIT`/
  `FOREACH_KEY` (il genere della collezione ricordato per l'iteratore).
- Test: `test/verifica/cicli.cpl` + `.ver`, le confutazioni con ingressi in `controesempi.cpl`; i
  `.ver` esistenti con cicli guadagnano righe `for`/`for each` (con `--all`, `proved` o `not proved`).
- Interprete, compilatore e p-code invariati.
- Manuale `docs/verify in cpl2.md`; `verify.cpl` (4.1-4.4).
