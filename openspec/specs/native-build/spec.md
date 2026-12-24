# native-build Specification

## Purpose
Definisce l'opzione `--build` del compilatore, che crea la libreria nativa di un modulo chiamando il compilatore C++:
quali file compila, con quale comando, dove cerca gli header e che cosa resta quando la compilazione fallisce.

## Requirements

### Requirement: Opzione --build del compilatore

`compiler --build <x>.cpl` SHALL scrivere gli stessi file di `--native` e poi creare con il compilatore C++ la libreria del
modulo, `<x>.so` (`<x>.dll` su Windows), accanto a `<x>.pcd`. Se riesce SHALL NOT stampare niente ed esce con 0.
`--native` senza `--build` SHALL NOT lanciare il compilatore C++.

#### Scenario: native auto
- **WHEN** si esegue `./compiler --build numeri.cpl`, un modulo con sole func `native auto`
- **THEN** esistono `numeri.pcd`, `numeri_native.h`, `numeri_native.cpp` e `numeri.so`, e un programma che importa `numeri` usa la libreria

#### Scenario: solo --native
- **WHEN** si esegue `./compiler --native numeri.cpl` in una cartella senza `numeri.so`
- **THEN** `numeri.so` non viene creata

#### Scenario: standard input
- **WHEN** si esegue `./compiler --build < numeri.cpl`
- **THEN** l'errore e' `--build needs a source file` e il codice di uscita e' 1

### Requirement: File C++ scritti a mano

Se il modulo ha almeno una func o proc `native` con il corpo scritto a mano, `--build` SHALL compilare anche `<x>.cpp`; se il
file non si puo' aprire SHALL essere l'errore contato `cannot open <x>.cpp: the C++ body of '<f>' goes there`, con la
prima di quelle func. Se tutte sono `native auto`, un `<x>.cpp` presente SHALL essere ignorato.

#### Scenario: corpo scritto a mano
- **WHEN** `saluti.cpl` dichiara `func str! saluta(str! nome) native`, `saluti.cpp` ne contiene il corpo e si esegue `./compiler --build saluti.cpl`
- **THEN** `saluti.so` esiste e `saluti.saluta("Anna")` da' il risultato del C++

#### Scenario: il file manca
- **WHEN** lo stesso comando si esegue senza `saluti.cpp`
- **THEN** l'errore e' `saluti.cpl: cannot open saluti.cpp: the C++ body of 'saluta' goes there` e `saluti_native.h` e' scritto

#### Scenario: un file estraneo
- **WHEN** accanto a un modulo `numeri.cpl` con sole func `native auto` c'e' un `numeri.cpp` che non si compila
- **THEN** `./compiler --build numeri.cpl` crea `numeri.so` ed esce con 0

### Requirement: Scelta del compilatore C++

`--build` SHALL usare il compilatore C++ indicato da `CXX`, o quello predefinito se e' assente o vuota, e SHALL aggiungere
le opzioni di `CPL2_CXXFLAGS` dopo i sorgenti. Entrambe SHALL poter contenere piu' parole. I percorsi con spazi o
apici SHALL funzionare.

#### Scenario: una libreria in piu'
- **WHEN** `controllo.cpp` usa `zlib` e si esegue `CPL2_CXXFLAGS=-lz ./compiler --build controllo.cpl`
- **THEN** `controllo.so` esiste e si carica

#### Scenario: cartella con uno spazio
- **WHEN** si esegue `./compiler --build "mia dir/numeri.cpl"`
- **THEN** esiste `mia dir/numeri.so`

### Requirement: Compilazione C++ fallita

Se il compilatore C++ non parte o fallisce, i suoi messaggi SHALL arrivare su stderr, seguiti da
`<sorgente>: C++ compilation failed: <comando>`, e il fallimento SHALL contare come un errore nel codice di uscita. Il
`.pcd` SHALL restare valido e gli altri sorgenti SHALL essere compilati lo stesso.

#### Scenario: errore nel C++
- **WHEN** `saluti.cpp` contiene un errore e si esegue `./compiler --build saluti.cpl numeri.cpl`
- **THEN** stderr contiene l'errore del compilatore C++ e `saluti.cpl: C++ compilation failed: `, `numeri.so` esiste e il codice di uscita e' 1

#### Scenario: compilatore assente
- **WHEN** si esegue `CXX=nonesiste ./compiler --build numeri.cpl`
- **THEN** stderr contiene `numeri.cpl: C++ compilation failed: nonesiste ` e il codice di uscita e' 1

### Requirement: Sostituzione della libreria

La libreria esistente SHALL essere sostituita solo da una compilazione riuscita: dopo un fallimento SHALL restare quella
di prima, senza file temporanei. Su Linux un programma che la sta usando SHALL poter finire con la vecchia.

#### Scenario: fallimento con una libreria presente
- **WHEN** `saluti.so` esiste, `saluti.cpp` contiene un errore e si esegue `./compiler --build saluti.cpl`
- **THEN** `saluti.so` e' quella di prima, byte per byte, e nella cartella non ci sono file temporanei

### Requirement: Quando il compilatore C++ non parte

Con errori di compilazione cpl2 o con un corpo `native auto` non traducibile, `--build` SHALL NOT lanciare il
compilatore C++ e SHALL dare gli errori di `--native`. Senza func o proc `native` SHALL dare la nota
`no native func or proc` ed uscire con 0.

#### Scenario: corpo non traducibile
- **WHEN** una func `native auto` legge una variabile del modulo e si usa `--build`
- **THEN** l'errore e' `cannot translate: ...`, il codice di uscita e' 1 e la libreria non viene creata

### Requirement: Dove si trovano gli header

`--build` SHALL cercare `cpl2_native.h` nella cartella del compilatore, anche quando `compiler` e' trovato attraverso
`PATH`. Se non c'e' SHALL essere l'errore contato `cpl2_native.h not found: --build needs the headers beside the compiler`.

#### Scenario: compiler nel PATH
- **WHEN** la cartella di cpl2 e' in `PATH` e da un'altra cartella si esegue `compiler --build numeri.cpl`
- **THEN** `numeri.so` viene creata
