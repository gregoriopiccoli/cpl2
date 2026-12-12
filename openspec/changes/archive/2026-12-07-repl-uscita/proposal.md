# Proposta: uscire dalla sessione interattiva

## Why

Dalla sessione interattiva (`./interpreter -i`) oggi si esce solo chiudendo l'input (Ctrl-D), e
nessuno lo dice. Ctrl-C uccide il processo e lascia nella directory temporanea la directory
`cpl2-repl-*` della sessione (verificato), e al prompt non serve a scartare un pezzo scritto male.

## What Changes

- Comando della sessione `:quit`, riconosciuto dall'interprete solo al prompt `cpl2> ` (pezzo vuoto):
  chiude la sessione con codice 0. Ogni altra riga che inizia con `:` a pezzo vuoto e' un comando
  sconosciuto: `unknown session command: <riga>` su stderr, la sessione continua. Le righe che
  continuano un pezzo vanno sempre al compilatore.
- Ctrl-C (POSIX): al prompt o durante la compilazione di un pezzo scarta il pezzo e torna a
  `cpl2> `; mentre un pezzo e' in esecuzione rimuove la directory temporanea e termina con codice 130.
  Su Windows Ctrl-C rimuove la directory temporanea e termina con 130 in ogni caso.
- Su un terminale, all'avvio della sessione, una riga su stderr:
  `cpl2 interactive session: type :quit or Ctrl-D to exit` (`Ctrl-Z` su Windows).
- Senza terminale nulla cambia: niente benvenuto, niente prompt.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interactive-session`: la fine della sessione con `:quit`, i comandi della sessione, Ctrl-C, il
  messaggio di benvenuto.

## Impact

- `interpreter.cpp`: `sessione()` (comandi, gestione di SIGINT, benvenuto, pulizia), il caso del
  compilatore interrotto in `jitCompilaPezzo`/`sessione`.
- `jit.cpp`: distinguere un compilatore terminato da un segnale.
- `repl_test.sh`: `:quit`, comando sconosciuto, `:` dentro un pezzo, Ctrl-C (con `timeout -s INT`
  e la directory temporanea rimossa).
- `AGENTS.md`: il paragrafo della sessione.
