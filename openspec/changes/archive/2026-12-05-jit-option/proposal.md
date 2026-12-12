# Proposal

## Why

Oggi, dopo aver modificato un `.cpl`, bisogna ricordarsi di ricompilarlo (e di ricompilare i
moduli che importa) prima di eseguirlo: altrimenti l'interprete esegue silenziosamente un `.pcd`
vecchio. Un'opzione che ricompila da sola i sorgenti più recenti del loro p-code toglie questo
passo durante lo sviluppo.

## What Changes

- Nuova opzione dell'interprete `--jit`, solo nella forma lunga (`-j` resta un'opzione
  sconosciuta). Senza l'opzione nulla cambia.
- Con `--jit`, per ogni p-code caricato (programma principale e ogni modulo importato) il sorgente
  è lo stesso percorso con estensione `.cpl`. Se il sorgente esiste e il `.pcd` manca, oppure il
  sorgente è strettamente più recente del `.pcd`, l'interprete lancia il compilatore su quel
  sorgente e poi carica il `.pcd` appena scritto. Altrimenti carica il `.pcd` com'è.
- Con `--jit` il programma principale si può indicare anche come `fib.cpl`: equivale a `fib.pcd`.
  `fib` e `fib.pcd` restano come oggi. Un'altra estensione (`fib.txt`) non ha sorgente e si
  carica com'è.
- Se mancano sia il `.pcd` sia il `.cpl`: `cannot open p-code file: fib.pcd (ne' fib.cpl)`,
  exit 1.
- Il compilatore è l'eseguibile `compiler` (`compiler.exe` su Windows) nella stessa directory
  dell'interprete; se manca: `jit: compilatore non trovato: <percorso>`, exit 1.
- Se la compilazione fallisce, dopo la diagnostica del compilatore l'interprete scrive
  `jit: compilazione di fib.cpl fallita` ed esce con 1 senza eseguire niente; per un modulo
  importato fallisce l'`import`.
- Una compilazione riuscita non stampa niente. Ogni percorso si verifica una volta per processo:
  con `-b --jit` il programma principale si verifica prima della misura e i moduli una volta sola.
- Il codice di `--jit` è portabile fra Linux e Windows (MinGW-w64, ricompilato e verificato
  dall'utente su Windows): libreria standard C++ dove possibile (`std::filesystem` per file, date
  e percorsi, `argv[0]` per trovare il compilatore, `std::system` per lanciarlo), un ramo `_WIN32`
  solo per il nome `compiler.exe`, la quotatura del comando e il codice d'uscita.
- Fuori perimetro: rendere portabile su Windows il resto dell'interprete, la scrittura atomica
  del `.pcd` (due interpreti che compilano lo stesso file insieme), un sorgente che cambia mentre
  il programma gira (un modulo si verifica solo al primo caricamento).

## Capabilities

### New Capabilities

- `jit-compilation`: l'opzione `--jit`, la regola di freschezza, i nomi accettati, la ricerca e
  l'esito del compilatore, la verifica una volta per percorso.

### Modified Capabilities

(nessuna: senza `--jit` il comportamento e le spec esistenti non cambiano)

## Impact

- Nuovo `jit.cpp`, incluso da `interpreter.cpp` come `cli.c`, senza dipendenze dall'interprete
  (verificabile da solo con `jit_test.cpp`).
- `interpreter.cpp`: la riga `--jit` nella tabella delle opzioni, il controllo in
  `sys::caricaModulo`, la derivazione di `fib.cpl` in `main`, la verifica prima della misura.
- Nuovo `jit_test.cpp` standalone (come `cli_test.c`).
- `AGENTS.md`: opzione `--jit`, `jit.cpp`, `jit_test.cpp`.
- Compilatore, grammatica, formato `.pcd` e `runtest` non cambiano.
