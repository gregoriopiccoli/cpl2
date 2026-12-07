# Tasks

## 1. Interprete

- [x] 1.1 `interpreter.cpp`: `instanceObj::print()` restituisce `"<instance of "+theClass->getName()+">"`; aggiornare il commento se cita la lista

## 2. Test

- [x] 2.1 `test/istanza_print.cpl`: commento di testa sulla forma breve; `? p` prima e dopo `p.nome := "b"` resta (forma breve), piu' `? p.x, p.nome, p.z`; rigenerare `.out`
- [x] 2.2 `test/istanza_layout.cpl`: commento di testa; sostituire `? d`, `? c1`, `? c2` con letture esplicite dei campi (propri ed ereditati); rigenerare `.out` e controllarlo a mano
- [x] 2.3 `test/attributi_init.cpl`: righe 48 e 64 stampano i campi inizializzati invece dell'istanza; rigenerare `.out`
- [x] 2.4 `test/metodi_speciali.cpl`: commento della riga 61 (`? c`); `.out` con `<instance of metodi_speciali.C>`
- [x] 2.5 `test/this_kw.out`, `test/class_types.out`: forma breve; commento di `test/class_types_err.cpl` riga 7
- [x] 2.6 `make && ./runtest` tutto verde; `grep -rn "<instance of .*> (" test/` vuoto

## 3. Documentazione

- [x] 3.1 `AGENTS.md` (Wiring): "Container and instance `print()` list declared names" -> solo container; togliere "an instance prints its materialized members in class order", "so `? c` does not list `Init`", "a new instance prints its initialized attributes at once"; dire che un'istanza stampa `<instance of m.C>`
- [x] 3.2 `todo.md`: nota sulle istanze come chiavi di dict (tutte stampano uguale)
