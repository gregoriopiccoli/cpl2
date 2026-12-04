# Proposal

## Why

Il check di tipo introdotto dalla change `type-checking` gira sempre: ogni assegnazione
(`STORE`, `STOREX`, `VAR_STORE`, inizializzazione dei parametri) passa da `contextObj::checkTipo()`
(`interpreter.cpp`), il che costa tempo a ogni esecuzione e ogni misura nanobench, e fa
terminare il programma alla prima assegnazione incompatibile. Il controllore di quest'ultima
proprieta' (i rami del runtime che devono RIFIUTARE) non e' praticabile automaticamente: il
 `.out` di una sola esecuzione non riesce a confrontare un programma interrotto, per cui quei
rami si verificano a mano col compilato in mano. In quel collaudo manuale il check va acceso
solo quando serve, e spento il resto del tempo.

Il cliente lo chiede a riga di comando: `--typecheck`, accorciato in `-c`, sull'interprete.

## What Changes

- **BREAKING** L'interprete esegue i programmi **senza** check di tipo a meno che l'opzione
  non sia presente: senza flag le assegnazioni incompatibili non stampano nessun messaggio,
  non terminano niente e assegnano il valore come farebbe una variabile senza tipo dichiarato.
- L'interprete riconosce la nuova opzione `--typecheck` con la grafia corta `-c`: un semplice
  interruttore `CLI_OPZIONE`, senza valore, riconosciuto in qualunque posizione della riga e
  dopo il percorso, combinabile con `-b`/`--bench` (misurare un file col check acceso) e
  terminabile da `--`. Fuori perimetro le grafie sbagliate: `-typecheck` resta opzione
  sconosciuta, come `-bench` per la misura.
- Con l'opzione presente il comportamento runtime e' quello di oggi: `checkTipo()` stampa il
  messaggio su stdout (`nome: il valore X non e' compatibile con il tipo T`) e l'eccezione
  `domain_error` termina il programma. Non cambia la forma del messaggio ne' l'esito.
- Nuova riga nella tabella `tabOpzioni[]` di `interpreter.cpp` (`N_OPT` passa da 4 a 5) con la
  variabile `typecheckOpzione`, e reset esplicito a 0 in `main()` come per le altre: le
  istruzioni d'uso la elencano da sole, generate dalla tabella via `cliOpzioni()` (D8).
  `cli.c` non tocca nulla: la shape dell'opzione e' gia' quella che gestisce.
- Fuori perimetro: check di tipo statico nel compilatore (nessuno esiste, e non serve per
  quest'opus), messaggi o codici di uscita nuovi per i rifiuti, e ogni forma con valore
  (`--typecheck=on`, `-c=on`: `cli.c` le segnala gia' come opzione senza valore richiesta male).
  L'opzione per spegnere il check da acceso e la citazione del check nel sorgente arrivano con
  la change successiva `builtin-functions` (built-in `typecheck`).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-cli`: nuovo requisito per l'opzione di tipo-check, sullo stesso piano dei
  requisiti di help e di misura: le due grafie, il check come effetto, la combinabilita'
  con la misura e con `--`, e le istruzioni d'uso generate che la elencano.
- `type-checking`: i quattro requisiti smettono di valere incondizionatamente: il check di
  tipo, le regole di compatibilita' (union, `not`, nil) e gli errori di assegnazione
  SHALL valere quando l'opzione e' presente e SHALL NOT quando e' assente, che e' il
  comportamento nuovo di default.

## Impact

- `interpreter.cpp` soltanto: la variabile, la riga di tabella, il reset in `main()` e l'uso
  del flag dentro `checkTipo()` (il punto unico: `contextObj::add()` per `VAR_STORE` e legatura
  dei parametri e `contextObj::store()` per `STORE`/`STOREX` passano entrambi da li'). Nessun
 'altra classe toccata, nessun p-code nuovo, niente in `pcodejump[]`.
- `AGENTS.md`: la sezione "Running a program" e la parte di "Wiring" sull'interprete
  elencano `--bench`/`-b` e `--help`/`-h`; il flag nuovo va aggiunto alla lista, con la
  conseguenza che le prove dei rami di rifiuto di `test/type_check.cpl` e `type_check_err.cpl`
  (a mano, come da commenti nei fixture) da oggi richiedono `-c` nella riga.
- `todo.md`: la voce FATTO 11 ("check di tipo nelle assegnazioni") resta vera solo col flag;
  va aggiornata perche' il default e' cambiato.
- Formato del `.pcd`, testata `#cpl20.0.1`, `parser.c`, `emit.c`, `pcodes.c`, `asm.c`, la
  grammatica e `cli.c`/`cli_test.c` non sono toccati: nessuna rigenerazione di `cpl2.c`/`cpl2.h`.
- I fixture `test/` seguono il comportamento nuovo di default: `type_check.cpl` resta un test
  intero (tutte le sue assegnazioni sono compatibili, passano anche senza check);
  `type_check_err.cpl` resta di sola compilazione e non gira mai, quindi il suo contenuto
  runtime non dipende dal flag: nessun `.out` da rifare, un eventuale test nuovo della
  modalita' spenta invece si.
