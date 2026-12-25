# Tasks

## 1. La parola e l'istruzione
- [x] 1.1 `state` contestuale: sguardo avanti di una parola; tutti gli usi di `state` come nome fra i test (D1, D2)
- [x] 1.2 Grammatica e pcode `STATE`, messaggi, purezza (D3-D7)

## 2. switch state
- [x] 2.1 Grammatica e pcode `CASE_STATE`, `case nil`, errori (D8-D10)

## 3. Stati di file.File
- [x] 3.1 Accessori `get_Opened`, `get_Closed`, `get_Readable`, `get_Writable`; descrizioni in `nativi/file.cpl` (D11, D12, D14)
- [x] 3.2 I tipi `file.File.Opened`... e `file.MemFile.Opened`..., sottotipi (D13)

## 4. Lo stato del risultato
- [x] 4.1 Il tipo di `result` si verifica alla fine della func con `-c`; costo con callgrind (D15)
- [x] 4.2 `verify`: obbligo alla fine e ipotesi dopo la chiamata (D16, D17)

## 5. verify, traduzione, elaborate
- [x] 5.1 `state` e `switch state` (D18, D19)
- [x] 5.2 Il modo dei `File` e gli obblighi dei metodi (D20, D21)
- [x] 5.3 Programmi casuali contro l'interprete, con la controprova su un `verify` guastato
- [x] 5.4 `native auto`, impronte, `elaborate` (D22)

## 6. Test e documenti
- [x] 6.1 Fixture ed errori; `test/verifica/`; `repl_test.sh`, `native_test.sh`; callgrind
- [x] 6.2 Manuali `stati nelle classi`, `classi`, `moduli`, `contratti`, `verify`, `cpl2 per LLM`; `stati.cpl` (8.g, 8.h); `AGENTS.md`
- [x] 6.3 Tutte le suite
