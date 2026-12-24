## ADDED Requirements

### Requirement: --build con errori cpl2 o senza func native

Con errori di compilazione cpl2 `--build` SHALL NOT lanciare il compilatore C++ e SHALL dare gli errori di `--native`.
Senza func, proc o metodi `native` SHALL dare la nota `no native func or proc` ed uscire con 0.

#### Scenario: un errore cpl2
- **WHEN** un modulo `native auto` contiene `var int x = 3` e si usa `--build`
- **THEN** compare l'errore di sintassi, il codice di uscita e' 1 e la libreria non viene creata

## MODIFIED Requirements

### Requirement: Opzione --build del compilatore

`compiler --build <x>.cpl` SHALL scrivere gli stessi file di `--native` e poi creare con il compilatore C++ la libreria del
modulo, `<x>.so` (`<x>.dll` su Windows), accanto a `<x>.pcd`. Se riesce esce con 0 e SHALL NOT stampare niente, tranne le note di `--native`.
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

## REMOVED Requirements

### Requirement: Quando il compilatore C++ non parte
**Reason**: un corpo `native auto` è sempre traducibile; il resto è in «--build con errori cpl2 o senza func native».
**Migration**: nessuna.
