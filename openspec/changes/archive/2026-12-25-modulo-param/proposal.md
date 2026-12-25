## Why
Un programma cpl2 non puo' ricevere argomenti dalla riga di comando: `./interpreter conta dati.txt` stampa le istruzioni d'uso e si ferma. Nel vecchio cpl gli argomenti si leggevano con il modulo `param`; senza, ogni programma da terminale ha i nomi dei file scritti dentro il sorgente.

## What Changes
- Modulo nativo `param`, con le funzioni del vecchio cpl: `Count`, `Param`, `Opt`, `Val`, `RunningProgram`, `WorkingPath`.
- In piu' `param.Args()`: un `array[str]` con i soli argomenti del programma.
- **BREAKING** `./interpreter [opzioni] programma [argomenti]`: tutto quello che segue il nome del programma e' suo. Le opzioni dell'interprete si scrivono prima: `./interpreter -c prog`, non piu' `./interpreter prog -c`.
- Una nota su stderr quando ci sono argomenti e il programma non ha importato `param`.
- **BREAKING** un modulo dell'utente chiamato `param` non si puo' piu' importare, come per `socket` e `ipc`.

## Impact
- Spec: `param-module` (nuova), `interpreter-cli`, `jit-compilation`, `contract-verifier`, `builtin-descriptions`.
- Nessun pcode nuovo e nessuna versione nuova: i `.pcd` di prima girano come prima.
- Codice: `cli.c`, `interpreter.cpp`, `parser.c` (`moduliInterni[]`), `verify.cpp`, `nativi/param.cpl`, `verify_test.sh`, `nativi_test.sh`, manuali.
- Script dell'utente che scrivono un'opzione dopo il programma vanno cambiati.
