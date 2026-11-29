# Design

## Contesto

- Gli errori a runtime sono eccezioni C++ (`domain_error`, `out_of_range`, ...) sollevate in 41
  punti di `interpreter.cpp`; 10 di questi stampano prima il messaggio su stdout
  (`cout << err`), `pcodeNotImpl` e `pcodeToDo` stampano un testo diverso da quello sollevato.
  Nessuno le cattura: `main` muore in `terminate` (abort, exit 134).
- `interp::run()` esegue `prg[pc]` e incrementa `pc` **dopo** l'esecuzione: mentre
  un'istruzione gira, `interp.pc` è il suo indice (salvo le istruzioni che saltano, che non
  falliscono dopo aver cambiato `pc`). Il compilatore emette `LINE n` per ogni riga del sorgente,
  anche nei corpi delle funzioni, che stanno nello stesso `pcodeProgram` del modulo.
- `run()` è ricorsivo: ogni chiamata di proc/func/metodo, ogni default di parametro e ogni modulo
  importato esegue un `run()` annidato sullo stesso `interp` (o su uno nuovo per il modulo).
  `guardiaChiamata` ripristina `pc`/`prg`/`context` del chiamante quando la chiamata finisce,
  **anche durante la propagazione di un'eccezione**.
- `interp.currentSourceLine` viene aggiornato da `LINE` ma non è ripristinato al ritorno da una
  chiamata: dopo il ritorno vale l'ultima riga eseguita nel chiamato.

## Obiettivi / Non obiettivi

**Obiettivi:** posizione esatta dell'istruzione che fallisce; nessuna istruzione in più senza
errori; un solo punto di stampa.

**Non obiettivi:** traceback, colonna, riscrittura dei messaggi, recupero dagli errori nel
linguaggio (`try`/`catch` non è implementato).

## Decisioni

### D1. La posizione si cattura nel `run()` più interno, al primo passaggio

Il ciclo di `run()` sta in un `try { ... } catch (...) { annotaPosizione(); throw; }`. Il primo
`run()` attraversato dall'eccezione è quello che eseguiva l'istruzione che ha fallito: lì `prg` e
`pc` sono ancora quelli giusti. `annotaPosizione()` registra in una variabile globale
`thePosizioneErrore {const pcodeProgram* prg; int pc; bool presa;}` solo se `presa` è falsa; i
`run()` esterni la trovano già presa e rilanciano senza toccarla. L'eccezione originale si rilancia
invariata (`throw;`), quindi tipo e testo non cambiano.

Casi particolari, tutti coerenti con la regola:
- errore nel corpo di una funzione: lo cattura il `run()` del corpo, `pc` nel corpo;
- errore nel binding dei parametri (`initParms`, `initParmsPerNome`): avviene in `procObj::call`
  prima del `run()` del corpo; la guardia ripristina il `pc` del chiamante mentre l'eccezione
  esce, quindi il `run()` del chiamante registra la `CALL`: la riga della chiamata;
- errore dopo il ritorno da una chiamata: `pc` è già quello del chiamante (ripristinato dalla
  guardia), quindi la riga è quella del chiamante, non l'ultima del chiamato. Per questo non si
  usa `currentSourceLine`;
- errore in un default di parametro: lo cattura il `run()` annidato del default, `pc`
  nell'espressione, cioè la riga della dichiarazione;
- errore in un modulo importato: lo cattura il `run()` del modulo, `prg` del modulo.

Alternativa scartata: salvare e ripristinare `currentSourceLine` nella guardia di ogni chiamata.
Costa istruzioni su ogni chiamata; la ricerca a ritroso costa solo quando c'è un errore.

Alternativa scartata: un tipo d'eccezione nuovo con la posizione, sollevato nei 41 punti. Tocca
tutto il codice e non copre le eccezioni della libreria standard (`at()`, allocazioni).

Il `try` a tabella di C++ non esegue istruzioni sul percorso senza eccezioni; può cambiare le
scelte di ottimizzazione di gcc dentro `run()`, quindi si misura con callgrind (D5).

### D2. Riga e modulo dalla posizione

`pcodeProgram` riceve `string nome` (il nome del modulo): `sys::loadModule` lo imposta con il nome
con cui carica il modulo (`prova`, `a.x`); `loadPcd` mette come valore di partenza il nome del
file senza percorso né `.pcd`, per i percorsi che non passano da `loadModule` (`runPCode`).
La riga si trova cercando a ritroso da `pc` il primo `LINE` nel `prg`; nessun `LINE` -> riga
sconosciuta.

### D3. Un solo punto di stampa

`main` racchiude l'esecuzione (`runModule` e `benchPcd`) in `try/catch (const std::exception&)`:
stampa su stderr `<modulo>:<riga>: <what()>` (o `<modulo>: <what()>`) dalla posizione
registrata, poi prosegue come oggi verso `releaseSysObjs` e il rapporto `--gc`, con `rc=1`. Un
`catch (...)` per eccezioni non standard stampa `unknown error` con lo stesso prefisso.

I 10 `cout << err` prima di un `throw` si tolgono. `pcodeNotImpl` e `pcodeToDo` sollevano il testo
che oggi stampano, mantenendo le parole cercate dalle spec (`pcode not implemented: <PCODE>
<valore>`, `program not implemented: <valore>`).

### D4. Stato dopo un errore

L'errore termina il programma: non si riprende l'esecuzione. Le guardie hanno già restituito i
frame alle loro pile; lo stack dei valori sparisce con l'`interp`; i moduli restano bloccati e
`releaseSysObjs` li libera come oggi. Non si chiama `assert(sp==-1)` dopo un errore (sta dopo
`run()`, che non ritorna). Si verifica che `--gc` dopo un errore stampi il rapporto senza
crash.

### D5. Verifica delle prestazioni

Base callgrind (`Ir`) su `fib(22)` e sul benchmark di chiamate di metodi prima della modifica,
stesso p-code dopo: i conteggi non devono crescere. Se crescono, si guarda per funzione (come per
`slotDichiarato`); se il `try` peggiora `run()`, si sposta il `try` in una funzione esterna che
chiama il ciclo (`runCiclo()` inline-proibito) così il ciclo resta compilato come oggi.

## Rischi / Compromessi

- [`pc` già modificato da un'istruzione che poi fallisce] → Le istruzioni di salto non sollevano
  dopo aver cambiato `pc`; `procObj::call` cambia `pc` solo dopo il binding. Se capita, la riga è
  quella della destinazione: si corregge nell'istruzione.
- [Chi leggeva gli errori su stdout] → Le spec esistenti parlano di "stampa un errore" ed "exit
  diverso da 0" senza stream, tranne `class-blocked-names`, modificata qui. I test di runtest non
  cambiano: gli errori stanno in test di sola compilazione.
- [Errori fuori da `run()`] → Un errore al caricamento resta quello di oggi (`has errors!`, già su
  stderr con exit 1). Un'eccezione sollevata fuori da ogni `run()` (non dovrebbe accadere)
  si stampa senza posizione: `<file>: <messaggio>`.
