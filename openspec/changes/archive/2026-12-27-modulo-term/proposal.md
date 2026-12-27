## Why
cpl2 non sa leggere la tastiera ne' scrivere in un punto dello schermo. Con gli eventi si puo' scrivere in cpl2 una libreria di finestre a caratteri (`tui`), ma le serve questo strato, che in cpl2 non si puo' scrivere.

## What Changes
- Modulo nativo `term`: `Open`, `Close`, `Opened`, `Error`, `Key`, `Width`, `Height`, `Draw`, `Style`, `TextWidth`, `Fit`, `MouseRow`, `MouseCol`.
- Il terminale torna com'era in ogni caso: fine del programma, errore, Ctrl-C, segnale, caduta dell'interprete.
- Mentre il terminale e' aperto quello che il programma stampa con `?` non sporca lo schermo: si vede dopo `Close`.
- `term` non e' una parola riservata: chi non lo importa puo' chiamare cosi' una variabile, una proc o una classe. Cambia solo `import term`, che prende il modulo interno e non un file `term.cpl` accanto al programma, come per `os` e `zip` (confermato dal proprietario, 2026-12-27). `import x.term` resta il file.

## Impact
- Spec: `term-module` (nuova), `builtin-descriptions`, `contract-verifier`, `elaborate-tool`, `pure-functions`.
- Nessun pcode nuovo e nessuna versione nuova: i `.pcd` di prima girano come prima, salvo quelli che importano un loro `term`.
- Codice: `terminale.cpp`/`terminale.h` (nuovi, come `sistema.cpp`), `Makefile`, `interpreter.cpp`, `parser.c` (`moduliInterni[]`), `verify.cpp`, `elaborate.cpp`, `nativi/term.cpl`, `nativi_test.sh`, `verify_test.sh`, `term_test.sh` (nuovo), manuali.
- Nessuna dipendenza nuova.
- Fuori da qui, in due change a parte: la cartella `lib/` accanto all'interprete, cercata per ultima da `import`, e la libreria `tui`.
