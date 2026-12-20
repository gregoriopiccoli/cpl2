# Design: verify controlla gli errori di dominio dei built-in

## Context

Vedi `proposal.md`. `chiamataBuiltin` (change argomenti-builtin-verify) ha gli argomenti come
`Val`; per un argomento `int`/`int!` dopo l'obbligo `argument` il cammino assume che sia un int, e
`.i` e' il suo termine SMT. Gli obblighi con `ok`/`cattivo` (`Esec::obbligo`, `negato=false`)
gia' esprimono "errore certo" (`cattivo`) distinto da "non dimostrato": con `ok` sconosciuto e
`cattivo` soddisfacibile su un cammino esatto l'esito e' `refuted`, altrimenti `not proved`.

## Goals / Non-Goals

**Goals:** ogni `throw` di dominio dei built-in elencati diventa un obbligo con la stessa
condizione dell'interprete; esatto sugli interi; mai `proved` quando la condizione dipende da un
valore non modellato; `refuted` solo quando l'errore e' certo.

**Non-Goals:** la validita' UTF-8 (`invalid UTF-8 string`: ogni metodo di `str` darebbe `not
proved`; le stringhe del programma la rispettano, il rischio viene da `File.Read`); i contenitori
congelati (`verify` non modella il `const` profondo: voce a parte in `verify.cpl`); il modulo `file`
e `File` (errori dell'ambiente, non del programma); le stringhe calcolate (concatenazioni,
risultati), le date e i float come valori (restano opachi: le loro condizioni sono `not proved`).

## Decisions

### 1. Le condizioni in C++, una per built-in

Una funzione `condizioniBI(f, arg)` restituisce zero o piu' obblighi `{nome, ok, cattivo,
approx}`, scritta a mano accanto a `testiFirme` (una tabella di espressioni in un mini-linguaggio e'
piu' lavoro e meno leggibile dei pochi casi). Ogni condizione cita il `throw` dell'interprete in un
commento. Gli argomenti non passati prendono il default della firma (`occurrence:=1`); un argomento
che non e' un int (un float per `math`, la lunghezza ignota) rende `ok` un booleano nuovo e
`approx` vero.

### 2. Gli interi

- `Chr(code)`: `0 <= code <= 1114111` e non in `55296..57343`.
- `str.Left`/`str.Right(count)`: `count >= 0`; `str.Substr(start, count)`: `start >= 0`, e
  `count >= 0` se `count` non e' nil; `At`/`RAt` (anche di `str`): `occurrence >= 1`.
- `MakeDate(y, m, d)`: `0 <= y <= 9999`, `1 <= m <= 12`, `1 <= d <= giorni(y, m)` con il bisestile
  gregoriano (`y mod 4`, `mod 100`, `mod 400`) come `dateValidaYmd`; `MakeDateTime` piu' l'ora;
  `MakeClockTime`: `0..23`, `0..59`, `0..59`, `0..999`.
- `math`, argomenti interi (promossi a float dall'interprete, il segno non cambia): `Sqrt`, `Log2`,
  `Ln` (`x >= 0`; `Ln(0)` e' `-inf`, non un errore), `Log(x, base)` (nan solo per `x < 0`, `base <
  0`, `x = base = 1`, `x = base = 0`; con il default `log10`: `x >= 0`), `Arcsin`/`Arccos` (`-1 <= x
  <= 1`), `Clamp` (`low <= high` se tutti interi); `overflow` per `Abs` (`x <> INT_MIN`), `Sqr`
  (`x*x` nel range), `Gcd` (2^63 solo con `INT_MIN` e `0` o `INT_MIN`), `Lcm` e `Pow` con esponente
  intero `>= 2` (non lineari: lasciati al risolutore come la moltiplicazione, `Pow` solo per
  esponente costante, altrimenti `not proved`).
- Le funzioni di `math` che con argomenti interi non falliscono (`Exp`, `Sin`..., `Floor`...) non
  danno obblighi.

### 3. I valori non modellati

- `array.Insert(index, v)`: `0 <= index <= Len`; `array.Remove(index)`: `0 <= index < Len`. `Len`
  e' la lunghezza degli `elementi` di un letterale, altrimenti un int nuovo `>= 0`: `cattivo` e'
  `index < 0` (certo), `ok` approssimato.
- `dict.Remove(key)`: `ok` sconosciuto, `cattivo` falso: sempre `not proved` (salvo un dict
  letterale con chiavi costanti: fuori, per ora).
- `date`/`datetime` `AddDays`/`AddMonths`/`AddYears`/`AddHours`/`AddMinutes`/`AddSeconds`/
  `AddMilliseconds(n)`: `cattivo` = `|n|` oltre il limite dell'interprete (`LIM_GIORNI` = 3.700.000
  giorni, `LIM_MESI`, `LIM_ANNI`, e i limiti in ore/minuti/secondi/ms), `ok` approssimato (il
  risultato puo' uscire da 0000-9999 anche entro il limite). `clocktime.Add*` non falliscono.
- Le stringhe: `At`/`RAt` (`find` non vuoto), `Asc` (`text` non vuoto), `Format` (`[` chiuso nel
  pattern): decise sul testo di una costante (`Val::testo`, messo da `STR_CONST` e conservato dalle
  copie del valore), altrimenti `not proved`, `cattivo` falso.
- `math` con un argomento float: `ok` approssimato, `cattivo` falso (`not proved`). Lo stesso per
  `Floor`/`Ceil`/`Round`/`Trunc`/`Sign` di un float (nan, inf, fuori da int64).

### 4. I nomi degli obblighi

`pre of <f>` con `<f>` come in `argument p of f` (`Chr`, `str.Left`, `math.Sqrt`), uno per
condizione distinta del messaggio dell'interprete (per `Substr` due: `start` e `count`, entrambi
`pre of str.Substr`); `overflow` per i traboccamenti, come per gli operatori.

### 5. Test

`test/verifica/domini_builtin.cpl`: per ogni built-in un caso dimostrato, uno confutato (con
ingressi, in `controesempi.cpl`) e, per i valori non modellati, uno `not proved` e uno confutato
certo. I `.ver` esistenti si rigenerano dopo aver controllato ogni riga nuova; i fixture di `test/`
sono controllati con il vecchio e il nuovo `verify`: ogni `refuted` nuovo deve essere un errore vero.

## Risks / Trade-offs

- [Le condizioni duplicate divergono dall'interprete] -> un commento presso ogni `throw` di dominio
  dei built-in; i casi confutati di `controesempi.cpl` controllano il messaggio dell'interprete.
- [Rumore: molti `not proved` nuovi] -> scelto dal proprietario: l'obbligo dice che il controllo
  esiste e non e' dimostrato; un `pre` scritto dal programmatore o un `assert` prima della chiamata lo
  rende dimostrabile.
- [`Val::testo` di una stringa modificata] -> le stringhe sono immutabili: il testo resta vero per
  ogni copia; un risultato di un'operazione non lo ha.
