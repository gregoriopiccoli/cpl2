# Design: messaggi di nil negli operatori

## Context

- Gli operatori binari chiamano il metodo dell'operando sinistro (`obj::plus`, `obj::ge`, ...).
  `nilObj` definiva solo `eq`, quindi tutto il resto cadeva sui default di `obj`
  (`cplobject.h`), che lanciano `<metodo> not implemented`.
- Con un operando sinistro di un tipo base, il destro è controllato da `check_int`/`to_float`
  (int), `check_num` (float), `check_str` (str) e `confronta` (date, datetime, clocktime), che
  lanciano il messaggio ricevuto. I messaggi hanno tutti la forma `<tipo> [op ]<op> with a non
  <tipo>`.
- `=` e `<>` con un `nil` a destra non arrivano mai al valore (`pcodeEq`/`pcodeNe`, change
  uguaglianza-nil), e un `nil` a sinistra è `nilObj::eq`.

## Goals / Non-Goals

**Goals:**
- Un messaggio che dica che l'operando è `nil`, e quale (sinistro, destro, unario).
- Nessun costo sul percorso normale delle operazioni.

**Non-Goals:**
- Cambiare il significato di un'operazione: con `nil` restano errori.
- Rivedere i messaggi con operandi non `nil` di tipo sbagliato, o quelli di `and`/`or`/`not` e
  delle condizioni (`the condition is not a bool: nil` è già chiaro).
- Gli operatori su valori composti (array, dict, istanze), che restano `<metodo> not implemented`.

## Decisions

### D1. nil a sinistra: metodi di nilObj

`nilObj` ridefinisce `plus minus mult div idiv mod lt le ge gt` e `uminus`; ciascuno chiama
`erroreNilSinistra(op)` (`noinline`/`cold`), che lancia `the left operand of <op> is nil` con
l'operatore come si scrive in cpl2 (`div` per `idiv`, `mod`). `uminus` lancia `the operand of
unary - is nil`. Le catene `a<b<c` usano `lt`/`le`, quindi hanno gli stessi messaggi.

### D2. nil a destra: un solo punto d'errore

I rami d'errore di `check_int`, `to_float`, `check_num`, `check_str` e dei tre `confronta` chiamano
`erroreOperando(msg, o)` (`basetypes.cpp`, `noinline`/`cold`) invece di `throw domain_error(msg)`.
Per un `o` che non è `nil` lancia `msg` come prima; per `nil` prende l'operatore dal messaggio, la
parola prima di ` with a non`, e lancia `the right operand of <op> is nil`. Un messaggio d'altra
forma resta com'è.

*Alternativa scartata:* passare l'operatore separato a ogni chiamata. Sono una quarantina di
punti, e i messaggi hanno già l'operatore nella forma fissa. Per questo `integer idiv`/`integer %`
diventano `integer div`/`integer mod`: sono l'unico punto in cui il messaggio non scriveva
l'operatore del linguaggio.

### D3. Nessun costo

Si toccano solo i rami d'errore, già fuori dal percorso normale. Callgrind su `fib(22)`:
55.300.557 → 55.243.216 `Ir` (allineamento, non un guadagno della change).

## Risks / Trade-offs

- [Un messaggio futuro di forma diversa da `... <op> with a non ...`] → Con un `nil` a destra
  resta il messaggio originale: nessun errore perso, solo meno preciso.
- [Programmi che confrontano il testo di `plus not implemented` & co. in un `catch`] → Il testo
  cambia; nessuna fixture lo faceva, a parte i tre `.out` aggiornati.
