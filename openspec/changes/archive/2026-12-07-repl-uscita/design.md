# Design: uscire dalla sessione interattiva

## Context

- `sessione()` in `interpreter.cpp` legge con `std::getline(std::cin, riga)`, compila ogni pezzo con
  `jitCompilaPezzo` (`std::system`) e lo esegue con `eseguiProgramma`. La directory temporanea
  (`cpl2-repl-<n>` con `pezzo.cpl`, `pezzo.pcd`) si rimuove solo all'uscita normale.
- Nessun gestore di SIGINT: Ctrl-C termina il processo e la directory resta.
- Su POSIX `std::system` ignora SIGINT nel processo chiamante mentre aspetta il figlio: Ctrl-C
  durante una compilazione arriva al compilatore, che muore; `jitCompilaPezzo` oggi restituisce -1.

## Goals / Non-Goals

**Goals:** `:quit`; Ctrl-C che non lascia file e, al prompt, scarta solo il pezzo; un benvenuto che
dica come uscire.

**Non-Goals:** interrompere un pezzo in esecuzione tornando al prompt (serve un controllo nel ciclo
dell'interprete, da misurare: change futura); altri comandi della sessione (`:help`, ...).

## Decisions

### D1. I comandi si riconoscono nella sessione, a pezzo vuoto

Prima di accodare la riga al pezzo: se il pezzo e' vuoto e la riga, tolti spazi e tabulazioni ai
lati, inizia con `:`, e' un comando. `:quit` esce dal ciclo (stessa uscita della fine dell'input,
ma senza compilare nulla: il pezzo e' vuoto); altro -> `unknown session command: <comando>`. A
pezzo non vuoto la riga va al compilatore: dentro una parentesi aperta una riga puo' iniziare con
`:` (un dict su piu' righe).

### D2. Ctrl-C su POSIX: un flag e una fase

Un gestore installato con `sigaction` **senza** `SA_RESTART`, cosi' una lettura bloccata torna con
`EINTR`. Il gestore legge una variabile `volatile sig_atomic_t` con la fase della sessione:

| fase | il gestore | la sessione |
|---|---|---|
| lettura | alza `theInterrotto` | `getline` fallisce: `cin.clear()`, `clearerr(stdin)`, scarta il pezzo, a capo, prompt |
| compilazione | (SIGINT ignorato da `std::system`) | il compilatore muore per il segnale: `jitCompilaPezzo` restituisce -2, si scarta il pezzo come sopra |
| esecuzione | rimuove i file e la directory, `_exit(130)` | - |

Nel gestore si usano solo funzioni sicure in un gestore di segnale (`unlink`, `rmdir`, `_exit`,
`write`), con i percorsi gia' preparati come stringhe C all'avvio della sessione. Il gestore si
installa all'inizio di `sessione()` e si toglie alla fine (si ripristina quello di prima), cosi'
l'esecuzione senza `-i` non cambia.

### D3. Ctrl-C su Windows

Il gestore di `signal(SIGINT)` gira in un altro thread e non interrompe la lettura: in ogni fase
rimuove la directory (`std::filesystem::remove_all`) e termina con `_exit(130)`.

### D4. `jitCompilaPezzo` distingue il segnale

Su POSIX `WIFSIGNALED(r)` -> -2; su Windows nessun cambiamento. `jitLancia` e `jitPrepara` non
cambiano.

### D5. Il benvenuto

Su stderr, una volta, prima del primo prompt, solo se `staTerminale()`. Stderr e non stdout: lo
standard output resta quello del programma.

## Risks / Trade-offs

- **`getline` e `EINTR`**: dipende dalla libreria C++ come la lettura interrotta si propaga a
  `std::cin` (failbit o eof). Si azzerano entrambi gli stati dopo un'interruzione; un vero fine input
  si distingue perche' `theInterrotto` non e' alzato.
- **Lo stato si perde con Ctrl-C su un ciclo infinito**: voluto per ora (Non-Goals).
- **Test di Ctrl-C al prompt**: serve un terminale. Si prova con `script` e il carattere `\x03`
  nell'input (la disciplina di linea del pseudo-terminale lo trasforma in SIGINT); se non e'
  affidabile, si verifica a mano.
