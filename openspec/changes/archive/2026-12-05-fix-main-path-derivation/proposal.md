# Proposal

## Why

`main` calcola bene il percorso del programma con `pcodePathFor`, ma poi `runModule` lo riduce a
un nome di modulo togliendo **sempre** le ultime 4 lettere (`extractModName`), e
`sys::loadModule` riaggiunge `.pcd` cercando nella directory. L'estensione scritta viene quindi
ignorata, contro la spec `interpreter-cli` e `AGENTS.md`:

- `./interpreter x.cpl` esegue `x.pcd` invece di dire che `x.cpl` non è p-code;
- `./interpreter y.txt` cerca `y.pcd` invece di `y.txt`;
- `./interpreter x.pc` cerca `.pcd` (il nome di base perde 4 caratteri su 4);
- `./interpreter time.pcd` carica il modulo nativo `time` invece del file: non stampa niente ed
  esce con 0.

Va corretto prima della change `--jit`, che con quell'opzione deve accettare `fib.cpl` come
comportamento voluto, distinguibile da quello normale.

## What Changes

- **BREAKING** (correzione) Il programma principale si carica dal percorso derivato, così com'è:
  `./interpreter x.cpl` e `./interpreter y.txt` tornano errori ("non è un p-code" o "cannot open"
  sul percorso scritto), `./interpreter x.pc` cerca `x.pc`.
- Il programma principale non passa più dalla risoluzione per nome dei moduli: un file con il
  nome di un modulo nativo (`time.pcd`) si esegue come file.
- Il nome di modulo del programma principale, usato nei messaggi d'errore (`prog:2: ...`), da
  `thismodule` (`<module prog>`) e come chiave della cache dei moduli, è il nome di base senza
  l'estensione (dall'ultimo punto), non senza le ultime 4 lettere.
- La misura (`-b`) usa lo stesso caricamento. Fuori perimetro: la tabella di nanobench stampata
  anche per un file che non si carica e il codice d'uscita invertito di `-b` (change separata).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-cli`: il requisito "Derivazione del percorso da caricare" guadagna gli scenari che
  oggi falliscono (`y.txt`, `x.pc`, `time.pcd`); nuovo requisito sul nome di modulo del
  programma principale.

## Impact

- `interpreter.cpp`: `runModule`, `extractModName`, `sys::execModule`/`loadModule` (un
  caricamento da percorso esplicito per il programma principale).
- Test: un fixture per il nome del programma principale; i casi d'errore della command line
  verificati a mano (`runtest` esegue solo `.pcd` che compila lui).
- `AGENTS.md`: già corretto sulla derivazione; da aggiornare solo dove descrive `runModule`, se
  lo fa.
