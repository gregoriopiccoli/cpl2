## 1. Grammatica

- [x] 1.1 `cpl2.gram`: `import ::= FROM importid IMPORT fromid_list(N)` con `fromid_list ::= ID | fromid_list COMMA ID` (`emit_s(P_IMPORTID,...)` + `scopeDichiara`); commenti in italiano
- [x] 1.2 Rigenerare `cpl2.c`/`cpl2.h` con lemon (nessun conflitto), `make`; il p-code di una lista semplice resta identico

## 2. Interprete

- [x] 2.1 `pcodeFrom` (dichiarazione in `pcodeinterp.h`, `exec` in `interpreter.cpp`) e `case P_FROM` in `makePCode`
- [x] 2.2 `exec`: verifica delle N+1 stringhe, `theSys.loadModule` (fallimento: `import failed: <modulo>`), per ogni nome `posizioneDi`/`slot`/`tipoSlot` sul contesto del modulo (assente o `theUninit`: `from <modulo>: name '<nome>' not found`), `context->add(nome, tipo, valore)`, pop degli N+1 elementi

## 3. Fixture

- [x] 3.1 `test/from_mod.cpl` (con `.out` vuoto): `var int x`, func, classe, enum, tipo
- [x] 3.2 `test/from_uso.cpl` + `.out`: import di tutti, uso, copia (assegnazioni da entrambe le parti con un `import from_mod`), `from time import Date`, modulo puntato se fattibile in `runtest`
- [x] 3.3 `test/from_err.cpl` (sola compilazione) con nome assente, built-in, nome gia' presente, modulo mancante, tipo copiato con `-c`; verifica a mano riga per riga
- [x] 3.4 Verifica a mano: `from a import b.c` e' un errore di sintassi (codice 1)
- [x] 3.5 `make && ./runtest`: tutti i test passano

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: paragrafo su `from` accanto a `import`; togliere `from`/`FROM` dall'elenco dei costrutti non implementati
