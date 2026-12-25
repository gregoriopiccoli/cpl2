# Tasks

## 1. La rete
- [x] 1.1 `rete`: attesa su piu' connessioni, letture e scritture che non bloccano, messaggi con la lunghezza (D9, D10)
- [x] 1.2 Il registro dei server: cartella privata, file, blocco, pulizia (D8)

## 2. Il modulo
- [x] 2.1 `Register` con il gruppo, `Server`, `Servers` (D1-D3)
- [x] 2.2 `Object`, `Proxy`, chiamata, copie, classi solo di moduli caricati (D3, D4)
- [x] 2.3 `Serve`, chiamate dentro altre chiamate, esecuzione, errori (D5, D6, D11)
- [x] 2.4 Fine del programma e `-b` (D7); nome del modulo in `parser.c`; `nativi/ipc.cpl`

## 3. verify ed elaborate
- [x] 3.1 Firme, generi, effetti (D12); programmi casuali contro l'interprete, con la controprova su un `verify` guastato
- [x] 3.2 `elaborate` non esegue senza `--run`

## 4. Test e documenti
- [x] 4.1 `test/ipc_mod.cpl` (un programma che chiama se stesso); `runtest` con una cartella `CPL2_IPC_DIR` sua
- [x] 4.2 `ipc_test.sh`: piu' processi, chiamate a vicenda, server uccisi, nome conteso da due `Register` contemporanee, chiave sbagliata, cliente fermo, molti dati nei due sensi
- [x] 4.3 GC a ogni allocazione con sanitizer; callgrind; misura di una chiamata
- [x] 4.4 Manuali `moduli` (con un esempio a gruppi), `verify`, `elaborazione`, `cpl2 per LLM`; `AGENTS.md`; `todo.md`; `parllelism.cpl` 12
- [x] 4.5 Tutte le suite
- [ ] 4.6 Prova su Windows
