# Design: --build

## Context

- `main` in `parser.c` chiama `raccordoNativo(sorgente, pcd)` dopo una compilazione senza errori: scrive `x_native.h` e
  `x_native.cpp`, e conosce la tabella delle func `native` (`theNative`, con `automatica` per quelle di `native auto`).
- Gli header (`cpl2_native.h`, `cpl2_auto.h`, `cpl2_contenitori.h`, `ankler/`) stanno nella cartella di `compiler`.
- `jit.cpp` lancia gia' un programma con `std::system` e sa proteggere gli argomenti per `sh` e per `cmd.exe`, ma e'
  C++: `parser.c` e' C.

Prove fatte su questa macchina (g++, Linux ARM64):

| prova | esito |
|---|---|
| tempo per `numeri.so` e `contenitori.so` | 0,5 s e 1,9 s; il compilatore cpl2 impiega un millisecondo |
| corpo C++ mancante, senza `-Wl,-z,defs` | la libreria si crea lo stesso, l'errore arriva al caricamento |
| corpo C++ mancante, con `-Wl,-z,defs` | errore del linker, `undefined reference to 'man::uno()'` |
| `mv` di una `.so` nuova sopra quella in uso | il programma in corso finisce regolarmente |
| riscrittura della `.so` in uso | il programma in corso cade (errore di bus) |

## Goals / Non-Goals

**Goals:** da un sorgente con `native auto` alla libreria con un comando; lo stesso per un modulo con un solo file C++
scritto a mano.

**Non-Goals:**
- sostituire un `Makefile`: piu' file C++, opzioni diverse per file, controllo delle date;
- compilare da `--jit`: vorrebbe dire lanciare un compilatore C++ mentre si esegue un programma, e' una scelta a parte;
- compilare per un altro sistema.

## Decisions

### D1. Un'opzione nuova, non un cambio di `--native`

`--native` funziona senza compilatore C++, e la prima volta che si scrive una func a mano il `.cpp` non esiste ancora.
`--build` comprende `--native`; insieme valgono come `--build`. Ha solo la forma lunga, come le altre opzioni del
compilatore. Con lo standard input o con `--repl` e' un errore: `--build needs a source file`.

### D2. Che cosa si compila

`x_native.cpp` sempre. `x.cpp` solo se almeno una func del modulo e' `native` o `native ...`, cioe' ha il corpo scritto a
mano. Se sono tutte `native auto`, un `x.cpp` accanto non puo' servire al raccordo e potrebbe essere tutt'altro: si
ignora. Se serve e non si apre, l'errore e' `cannot open x.cpp: the C++ body of 'f' goes there`, con la prima func scritta a mano.
I file `x_native.h` e `x_native.cpp` a quel punto sono gia' scritti: servono proprio per scrivere `x.cpp`.
*Alternativa scartata:* compilare tutti i `.cpp` della cartella.

### D3. Il comando

```
$CXX -std=c++17 -O2 -shared -fPIC [-Wl,-z,defs] -I <cpl2> [x.cpp] x_native.cpp $CPL2_CXXFLAGS -o <temporaneo>
```

- `CXX` vuota o assente: `c++`, su Windows `g++`. Su Windows niente `-fPIC` e in piu' `-static`, come nella guida.
- `-Wl,-z,defs` solo su Linux: senza, una func dichiarata e non scritta si scopre al caricamento (tabella sopra).
- `CPL2_CXXFLAGS` sta in fondo, cosi' `-lz` segue i sorgenti e `-O0` prevale su `-O2`. `CXX` e `CPL2_CXXFLAGS` entrano nel
  comando senza protezione, come in un `Makefile`: possono contenere piu' parole. I percorsi sono protetti, e quelli
  che iniziano con `-` ricevono `./` davanti.
- Una opzione che cambia i risultati dei float, `-ffast-math`, resta un errore: lo da' gia' `cpl2_auto.h`.
- *Alternativa scartata:* leggere anche `CXXFLAGS`. Spesso e' impostata per altri progetti e cambierebbe la libreria senza
  che si capisca perche'.

### D4. Dove sono gli header

La cartella di `argv[0]` se contiene un separatore; altrimenti la prima cartella di `PATH` che contiene `cpl2_native.h`.
Se `cpl2_native.h` non si trova: `cpl2_native.h not found: --build needs the headers beside the compiler`.

### D5. La libreria si sostituisce solo se riesce

Il compilatore C++ scrive un file temporaneo nella stessa cartella, con il numero del processo nel nome; se riesce,
`rename` lo mette al posto di `x.so`, altrimenti il temporaneo si cancella e la libreria di prima resta. Su POSIX un
programma che sta usando la vecchia continua (tabella sopra). Su Windows `rename` non sostituisce un file: prima si
cancella la vecchia `.dll`, e se e' in uso l'errore e' `cannot write x.dll: <motivo>`.

### D6. Errori e codice di uscita

- I messaggi del compilatore C++ vanno su stderr cosi' come sono. Dopo, `x.cpl: C++ compilation failed: <comando>`: il
  comando si puo' copiare e rilanciare.
- Un fallimento conta come **un** errore nel codice di uscita. Gli altri sorgenti si compilano lo stesso. Il `.pcd` resta
  valido.
- Con errori cpl2, o un corpo `native auto` non traducibile, il compilatore C++ non parte.
- Senza func `native` c'e' la nota di oggi, `no native func or proc`, e si esce con 0.
- Se riesce non si stampa niente.

### D7. Sempre da capo

`--build` ricompila ogni volta, senza guardare le date: il risultato dipende anche dagli header, da `CXX` e dalle opzioni,
che le date non mostrano. Chi vuole evitarlo ha il `Makefile`.

## Risks / Trade-offs

- [`CXX` e `CPL2_CXXFLAGS` sono eseguite dalla shell] -> sono dell'utente che lancia il comando, come con `make`; niente
  che venga dal sorgente cpl2 entra nel comando senza protezione.
- [Windows e macOS non sono disponibili qui] -> i rami `_WIN32` si controllano a mano su una macchina Windows, come il resto
  delle librerie native; restano un compito aperto.
- [Una libreria riuscita ma non aggiornata, dopo un errore] -> l'interprete confronta gia' firme e impronte e usa il corpo
  cpl2, con una nota.
