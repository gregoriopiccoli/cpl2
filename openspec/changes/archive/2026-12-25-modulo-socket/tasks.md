# Tasks

## 1. Il codice di rete
- [x] 1.1 `rete.h`, `rete.cpp`: apertura, attesa con tempo massimo, lettura con avanzo, scrittura completa (D1, D12, D13, D15); `Makefile` e gli altri comandi di compilazione

## 2. Il modulo
- [x] 2.1 `socket.Socket`, stati, `Addr`, `Port`, `Error`, `TimedOut`, stampa, rilascio (D2-D5, D14)
- [x] 2.2 `Bind`, `Listen`, `Accept`, `Connect`, `Close`, `SetTimeout` (D6-D8, D13)
- [x] 2.3 `Send`, `Recv`, `Write`, `ReadLine`, `Read`, `ReadAll` (D9-D12)
- [x] 2.4 `GetHost`, `GetHostByName`, `GetHostByAddr` (D16); nome del modulo in `parser.c`; `nativi/socket.cpl`

## 3. verify ed elaborate
- [x] 3.1 Firme, stati e obblighi (D17); programmi casuali contro l'interprete, con la controprova su un `verify` guastato
- [x] 3.2 `elaborate` non esegue senza `--run` (D18)

## 4. Test e documenti
- [x] 4.1 `test/socket_mod.cpl`, `test/verifica/`, `socket_test.sh` con due processi; GC a ogni allocazione; callgrind
- [x] 4.2 Manuali `moduli`, `verify`, `elaborazione`, `cpl2 per LLM`; un esempio di server e client; `AGENTS.md`; `todo.md` 84
- [x] 4.3 Tutte le suite
- [ ] 4.4 Prova su Windows (`-lws2_32`)
