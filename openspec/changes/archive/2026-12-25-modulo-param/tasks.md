# Tasks

## 1. Riga di comando
- [x] 1.1 `cli.c`: la scansione si ferma al primo percorso, solo per l'interprete; `cli_test.c`
- [x] 1.2 `main`: argomenti del programma, istruzioni d'uso, nota (D1, D2)

## 2. Il modulo
- [x] 2.1 `Args`, `Count`, `Param`, `Opt`, `Val` (D3-D5)
- [x] 2.2 `RunningProgram`, `WorkingPath` (D6); argomenti su Windows (D9)
- [x] 2.3 Nome del modulo in `parser.c`; `nativi/param.cpl`

## 3. verify
- [x] 3.1 Firme e risultati; liste dei moduli nativi in `verify.cpp`, `verify_test.sh`, `nativi_test.sh`

## 4. Prove
- [x] 4.1 `param_test.sh`: argomenti, opzioni prima e dopo, `--`, spazi e accenti, argomenti vuoti, `-i`, `-b`, `-l`, `--jit`, nota
- [x] 4.2 `test/param_mod.cpl` senza argomenti; `test/verifica/`
- [x] 4.3 Opzioni dopo il programma negli script e nei manuali; callgrind; tutte le suite
- [ ] 4.4 Prova su Windows

## 5. Documentazione
- [x] 5.1 `docs/moduli in cpl2.md` con un programma di esempio, `cpl2 per LLM`, `leggi`, `AGENTS.md`
