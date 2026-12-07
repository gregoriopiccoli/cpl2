# Design: la sessione interattiva

## Context

- Compilatore e interprete sono due eseguibili. `parser.c` e `interpreter.cpp` includono entrambi
  `pcodes.c` ed `emit.c`: metterli nello stesso eseguibile richiederebbe di separare quei file.
  `--jit` lancia gia' il `compiler` accanto all'interprete (`jitCompilatore(argv0)`,
  `std::system`, quotatura per POSIX e cmd.exe in `jit.cpp`).
- `sys::caricaModulo` crea un `moduleObj(nome, prg)`, lo mette in cache, lo blocca ed esegue
  `interp(ctx, prg).run()`. Un `procObj` tiene il `pcodeProgram` in cui e' dichiarato, e
  `guardiaChiamata` lo rimette in `interpreter.prg` a ogni chiamata.
- Il compilatore conosce gia' blocchi e parentesi aperti (`scannerStatus::nBlocchi`, `nPar`): a fine
  file `erroreSintassi` li mostra come note. Il codice di uscita e' il numero di errori. La sua
  tabella `cliOpzione` e' vuota.
- `main` riporta un errore a runtime con `<modulo>:<riga>: <messaggio>` (`thePosizioneErrore`,
  `eccezioneCpl` per gli errori sollevati), poi esce con 1.
- Il compilatore di un sorgente apre uno scope di modulo vuoto: i nomi che non dichiara li emette
  come `LOAD`/`STORE` per nome, che danno sempre il risultato giusto.

## Goals / Non-Goals

**Goals:**
- Una sessione che conserva lo stato fra i pezzi, sia da sola sia nel modulo di un programma.
- Nessun cambiamento al p-code, al linguaggio, all'esecuzione normale e al suo costo.
- Testabile senza terminale (input da file, niente prompt).

**Non-Goals:**
- Eco dei valori, ridefinizione dei nomi, modifica della riga e storico (`rlwrap`).
- Compilatore dentro l'interprete.
- Il blocco dei nomi del modulo (`CLASSUSE`) per nomi dichiarati in pezzi precedenti: una classe
  definita nella sessione blocca solo i nomi del proprio pezzo.

## Decisions

### D1. Un pezzo si compila con il compilatore esterno, a ogni riga

La sessione accumula le righe del pezzo corrente in un file `pezzo.cpl` in una directory temporanea
(`std::filesystem::temp_directory_path()` + un nome unico, rimossa alla fine) e dopo **ogni** riga
esegue `compiler --repl < pezzo.cpl > pezzo.pcd`, con la diagnostica del compilatore che va dritta
sullo stderr dell'interprete. In modalita' standard input le diagnostiche hanno la forma
`<riga>:<colonna>:` senza nome di file, quella voluta dalla spec. Il codice di uscita decide:

| codice | significato | la sessione |
|---|---|---|
| 0 | pezzo completo e corretto | carica `pezzo.pcd`, lo esegue, svuota il pezzo |
| 1 | errori (gia' stampati) | svuota il pezzo |
| 2 | pezzo incompleto | legge un'altra riga (prompt `...> `) |

Alla fine dell'input un pezzo non vuoto si compila **senza** `--repl`, cosi' che l'errore e le note
(`'if' opened here has no matching 'end'`) arrivino su stderr; poi la sessione finisce con 0.
La compilazione sta in `jit.cpp` (`jitCompilaPezzo(compilatore, cpl, pcd)`, che restituisce il codice
di uscita), con la stessa quotatura e la stessa lettura di `std::system` di `jitPrepara`: resta
portabile a Windows. Una riga vuota a pezzo vuoto non lancia il compilatore.

*Alternative scartate:* contare blocchi e parentesi nell'interprete (duplicherebbe lo scanner del
compilatore); compilare solo a una riga vuota (obbliga a una riga in piu' per ogni istruzione).
Il costo di un processo per riga (pochi millisecondi) non si nota in una sessione interattiva.

### D2. `--repl` nel compilatore

`tabOpzioni` di `parser.c` riceve la riga `{"repl",0,NULL,"...",CLI_OPZIONE,&replOpzione}`. In
`erroreSintassi`, prima di stampare: con `replOpzione`, `major==0` (fine dell'input), `st->errors==0`
e `sc->nBlocchi>0 || sc->nPar>0`, si alza `st->incompleto` e si ritorna senza stampare e senza
contare. A fine `main`, con `--repl`: `incompleto ? 2 : (errori ? 1 : 0)`. Il p-code emesso non
cambia (il pezzo incompleto lascia un `.pcd` senza `PCODEEND`, che la sessione non legge).

### D3. Un modulo per la sessione, un `pcodeProgram` per pezzo

- `-i` da solo: `moduleObj("stdin", nullptr)`, bloccato e messo in `theSys.modules["stdin"]`, cosi'
  `unloadModules` lo libera con gli altri. `-i prog.pcd`: `runModule` come oggi (il modulo e' in
  cache prima di eseguirlo, quindi c'e' anche se il programma fallisce), poi il contesto si prende
  dalla cache con `nomeModulo(fn)`.
- Ogni pezzo: `new pcodeProgram`, `loadPcd`, `nome` = nome del modulo, `modulo` = il contesto, poi
  `interp(ctx, prg).run()`. I `pcodeProgram` dei pezzi restano in un vettore fino alla fine della
  sessione: func e classi dichiarate in un pezzo puntano al suo programma. Alla fine si rilasciano
  dopo `unloadModules`.
- Il pezzo si esegue con `eseguiProgramma(ctx, prg)`, la stessa funzione (noinline) che usa
  `caricaModulo`: una seconda chiamata a `interp::run()` aveva fatto smettere gcc di inlinare `run`
  in `procObj::call` (misurato all'apply: +1% `Ir` su `fib(22)`).
- `theSys.currentDir` vale la directory del programma (o `.`) mentre gira un pezzo, per gli `import`.

### D4. Gli errori

Il riporto di `main` (`eccezioneCpl` con il suo modulo e la sua riga, le altre eccezioni con
`thePosizioneErrore`) si estrae in una funzione `riportaErrore(const std::exception&)` usata da `main`
e dalla sessione; dopo il riporto `thePosizioneErrore` si azzera, cosi' l'errore del pezzo successivo
prende la sua posizione. La riga e' quella dentro il pezzo, che parte da 1.

### D5. Prompt

`isatty(0)` (`<unistd.h>`) su POSIX, `_isatty(_fileno(stdin))` (`<io.h>`) su Windows; i prompt vanno
su stdout seguiti da `fflush`. Senza terminale niente prompt: l'output e' solo quello del programma.

### D6. Le opzioni in `main`

`--interactive`/`-i` in `tabOpzioni` dell'interprete (`interattivoOpzione`). Le regole sul numero di
percorsi diventano: con `-i` zero o un percorso; `-i` con `-b` stampa `-i and -b cannot be combined`
e l'uso su stderr, codice 1. Il report di `--gc` si stampa a fine sessione come a fine esecuzione.
Il compilatore si cerca prima di eseguire qualsiasi cosa: mancante, `jit: compiler not found: ...`,
codice 1.

## Risks / Trade-offs

- **La riga `eof`**: `parse()` si ferma a una riga che vale esattamente `eof` o `EOF`; in un pezzo
  questa riga chiude l'input del compilatore. E' un comportamento esistente del compilatore, non lo
  si tocca qui.
- **Posizioni**: i nomi dei pezzi precedenti si leggono per nome (`LOAD`), piu' lenti del percorso
  posizionale ma con lo stesso risultato. Accettabile in una sessione.
- **Uno spawn per riga**: un pezzo di 20 righe lancia 20 compilazioni di testo crescente. Trascurabile
  per un uso interattivo; se servisse, il compilatore potrebbe leggere i pezzi da una pipe in una
  change successiva.
- **Test**: `runtest` non fornisce standard input. La sessione si verifica con uno script a parte,
  `repl_test.sh` (non nel Makefile, come `cli_test.c`), che lancia `./interpreter -i` con input da
  file e confronta stdout, stderr e codice di uscita.
