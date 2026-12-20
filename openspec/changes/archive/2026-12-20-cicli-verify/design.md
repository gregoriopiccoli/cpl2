# Design: verify controlla gli errori dei cicli for e for each

## Context

`FOR_TO`/`FOR_DOWNTO` in `passo()` tolgono inizio, fine e passo, **assumono** che siano interi e
che il passo abbia il segno giusto, scrivono la variabile e lasciano fine e passo sulla pila.
`FOR_TEST` assume che la variabile sia un intero. `FOREACH_INIT` toglie la collezione e mette un
iteratore opaco (il cammino diventa approssimato: gli elementi non sono modellati); `FOREACH_VAR`/
`FOREACH_KEY` registrano i nomi in `foreachNomi`. L'interprete (`forInit`, `pcodeForTest`,
`nuovoIter`, `zipIter::next`, `pcodeForeachKey`) da' gli errori elencati in `proposal.md`.

## Goals / Non-Goals

**Goals:** ogni errore dei cicli sopra diventa un obbligo con la condizione dell'interprete; i
quantificatori e le comprensioni lo hanno gratis (stessi pcode).

**Non-Goals:** la variabile dichiarata altrove (`the for variable must be declared in the current
context`: con la testa tipata il compilatore la dichiara; senza tipo e' raro e l'obbligo `name x`
copre il nome mai dichiarato), i parametri per riferimento come variabile, i valori degli elementi.

## Decisions

### 1. `for i`

A `FOR_TO`/`FOR_DOWNTO` l'obbligo `for <i>` (`nomeVisibile`) con `ok` = i tre tag 1 e `passo > 0`
(`< 0`), `negato` vero (una condizione su valori modellati), poi assunto come oggi. Un passo letterale
`0` e' un errore certo (la verifica prosegue: `erroreCerto`). A `FOR_NEXT` (l'interprete controlla
li', prima di `FOR_TEST`: `i: the for variable must be int` sulla riga dell'`end`) lo stesso nome con
`ok` = tag 1 della variabile, prima della somma, che da' ancora `overflow` (e un `operand` ormai
sempre vero, non elencato). `FOR_TEST` resta un'ipotesi: dopo `FOR_NEXT` la variabile e' un intero.
Un nome unico per le condizioni: il messaggio dell'interprete dice gia' quale.

### 2. `for each`

A `FOREACH_INIT` l'obbligo `for each` per ogni collezione: `ok` = tag 3 e un genere iterabile:
`#array`, `#dict`, `#tuple` o un enum del modulo letto come tipo (`di` `#e:...` e `tipo`); falso per
nil, un int, un bool, un altro genere noto, un'istanza di una classe; un booleano nuovo (e
`approx`) per un valore opaco di genere ignoto. `negato` vero con `approx` quando il genere e'
ignoto: mai `refuted` per un valore che potrebbe essere una collezione. Il genere (o "ignoto") si
ricorda per l'iteratore, accanto a `foreachNomi`.

A `FOREACH_KEY` (dopo l'init) l'obbligo `for each` con `ok` = la collezione non e' una tupla ne' un
enum (falso se lo e', vero se e' un array o un dict, nuovo se ignoto). Per l'iteratore parallelo
(`FOREACH_INIT 2`) la chiave e' l'elemento della seconda collezione: nessun obbligo di chiave.

Parallelo: oltre alle due collezioni, `ok` = stessa lunghezza: decisa se entrambe hanno `elementi`
(letterali appena costruiti), altrimenti un booleano nuovo con `cattivo` falso (`not proved`). Una
tupla e un array possono andare insieme; un dict ha come lunghezza il numero di chiavi.

### 3. L'ipotesi dopo l'obbligo

Come gli altri: dopo l'obbligo il cammino assume `ok` (un errore certo non chiude il cammino). Per
il `for` cio' mantiene l'informazione di oggi sul passo (che `FOR_TEST` usa per il verso).

## Risks / Trade-offs

- [Nuove righe in molti `.ver`] -> quasi tutte `proved` (inizio/fine/passo costanti o interi) e
  nascoste senza `--all`; si controllano una per una.
- [I `for each` su un valore di genere ignoto danno `not proved`] -> come per i built-in: un
  parametro dichiarato `array[...]` o un `assert (x is array[int])` lo rende dimostrabile.
