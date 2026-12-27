# Tasks

## 1. Decisioni
- [x] 1.1 Rivedere con il proprietario D2, D5 e D9 (confermati il 2026-12-27)

## 2. La ricerca
- [x] 2.1 `cli.c`: opzione ripetibile (`CLI_LISTA`), casi in `cli_test.c` (D3)
- [x] 2.2 `ricerca.cpp`: la cartella dell'eseguibile, i programmi accanto, dal nome al file (D1, D2, D6)

## 3. L'interprete
- [x] 3.1 `--path`/`-p`, `import` e `from`, nome completo, messaggio con le cartelle provate (D1, D3, D4)
- [x] 3.2 Un file un modulo, errore per due file con lo stesso nome (D5)
- [x] 3.3 `Retrieve`; `module local` per cartella; librerie native in `lib/` (D7, D8)
- [x] 3.4 `--jit` e `-i` dal `PATH` e da un collegamento (D6)

## 4. Gli altri programmi
- [x] 4.1 `verify`: opzione, ricerca, obbligo `import` (D7)
- [x] 4.2 `elaborate`: opzione, moduli pericolosi nella libreria (D7)

## 5. Prove
- [x] 5.1 `lib_test.sh`: ordine, nomi, conflitti, `PATH` e collegamenti, `os.Cd`, `-b`, `-i`, `Retrieve`, `verify`, `elaborate`; interprete e `verify` d'accordo su ogni caso
- [x] 5.2 Callgrind, tutte le suite
- [ ] 5.3 Prova su Windows

## 6. Documentazione
- [x] 6.1 `docs/moduli in cpl2.md` 7, `docs/verify in cpl2.md`, `docs/elaborazione in cpl2.md`, `cpl2 per LLM`, `AGENTS.md`
