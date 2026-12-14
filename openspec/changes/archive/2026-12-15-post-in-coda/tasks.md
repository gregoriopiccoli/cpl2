## 1. Compilatore

- [x] 1.1 `parserState`: stato della coda (`coda`, `codaProf`, posizione del primo `post`)
- [x] 1.2 `testaCorpo`: riceve lo scanner; un `post` a testa chiusa apre la coda se la cima della
  pila dei blocchi è `func`/`proc`/`begin`, altrimenti errore; con la coda aperta ammessi solo
  `post` e l'`end` alla stessa profondità
- [x] 1.3 messaggio `'post' must be at the start or at the end of a func, proc, method or begin block`

## 2. Fixture

- [x] 2.1 `test/post_coda.cpl` + `.out`: coda di func, proc, metodo, `begin`; testa e coda insieme;
  `old`, nomi del modulo, attributi e variabili del corpo; errori a runtime nei `try`
- [x] 2.2 `test/post_coda_err.cpl`: `post` a metà corpo, dentro un `if`, `pre` in coda (commenti)
- [x] 2.3 `test/verifica/post_coda.cpl` + `.ver`
- [x] 2.4 commenti di `test/contratti_err.cpl` e `test/blocco_begin_err.cpl` con il messaggio nuovo
- [x] 2.5 `./runtest` verde; tutte le fixture esistenti danno lo stesso `.pcd`

## 3. Documentazione

- [x] 3.1 `AGENTS.md`: paragrafi dei contratti e di `begin`
