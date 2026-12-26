# Tasks

## 1. Il sistema
- [x] 1.1 `sistema.h`, `sistema.cpp`: file, cartelle, filtri, nomi, date, informazioni (D1, D8, D9, D10, D11)
- [x] 1.2 Lancio, canali senza blocchi, raccolta dei processi, `SIGPIPE` (D2, D3, D4, D6)
- [x] 1.3 I file di cpl2 non passano ai programmi lanciati (D7); `Makefile` e gli altri comandi che compilano l'interprete

## 2. I moduli
- [x] 2.1 `os`: funzioni, costanti, `Error`; nome del modulo in `parser.c`; `nativi/os.cpl`
- [x] 2.2 `file.Pipe`: tipo, metodi, stati, stampa, rilascio (D3)
- [x] 2.3 `os.Exec` con `Pipe`, `File` e catene; `os.Wait` (D2, D5, D6)
- [x] 2.4 `file`: le nove funzioni nuove; `nativi/file.cpl` (D8, D10)
- [x] 2.5 `Cd` e i percorsi dell'interprete (D9)

## 3. verify ed elaborate
- [x] 3.1 Firme, genere `#pipe`, effetto di `Exec`; liste dei moduli nativi (D12)
- [x] 3.2 `elaborate` non esegue senza `--run`

## 4. Prove
- [x] 4.1 `test/os_mod.cpl`, `test/verifica/`
- [x] 4.2 `os_test.sh`: programmi veri, 100 MB nei due versi insieme, catene, programma che finisce prima, file ereditati, `Cd` con import e `--jit`, disco pieno, permessi
- [ ] 4.3 Tempi di lancio e di lettura; confronto con il vecchio cpl
- [x] 4.4 Controlli di memoria, GC a ogni allocazione, callgrind, tutte le suite
- [ ] 4.5 Prova su Windows

## 5. Documentazione
- [x] 5.1 `docs/os in cpl2.md`, `docs/moduli in cpl2.md`, `docs/verify in cpl2.md`, `docs/elaborazione in cpl2.md`, `cpl2 per LLM`, `AGENTS.md`
