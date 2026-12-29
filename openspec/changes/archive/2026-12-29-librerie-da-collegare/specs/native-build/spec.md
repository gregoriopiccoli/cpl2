## ADDED Requirements

### Requirement: Librerie da collegare

`native link "<nome>"[, "<nome>"...]`, a livello di modulo, SHALL far collegare a `cpl2-comp --build` le librerie nominate, dopo i sorgenti e le opzioni di `CPL2_CXXFLAGS`, nell'ordine del
testo e ognuna una volta. Senza `--build` SHALL NOT avere effetti, e il p-code SHALL NOT contenerla. `link` SHALL restare un nome libero altrove.

#### Scenario: zlib
- **WHEN** `controllo.cpl` contiene `native link "z"`, `controllo.cpp` usa `crc32` e si esegue `./cpl2-comp --build controllo.cpl` senza `CPL2_CXXFLAGS`
- **THEN** `controllo.so` esiste e si carica

#### Scenario: libreria assente
- **WHEN** un modulo contiene `native link "nonesiste"` e si usa `--build`
- **THEN** stderr contiene `C++ compilation failed: ` con `-lnonesiste` nel comando, e il codice di uscita e' 1

#### Scenario: due sorgenti
- **WHEN** si esegue `./cpl2-comp --build a.cpl b.cpl` e solo `a.cpl` contiene `native link "z"`
- **THEN** il comando per `b` non contiene `-lz`

### Requirement: Nomi di libreria ammessi

Un nome SHALL contenere solo lettere, cifre, `_`, `+`, `-` e `.`, non vuoto e non con `-` all'inizio; altrimenti SHALL essere l'errore contato `invalid library name: "<nome>"`, e il compilatore C++ SHALL NOT
partire.

#### Scenario: un comando nel nome
- **WHEN** un modulo contiene `native link "z; rm x"` e si usa `--build`
- **THEN** l'errore e' `invalid library name: "z; rm x"` e nessun comando e' eseguito

#### Scenario: un'altra parola
- **WHEN** un modulo contiene `native lib "z"`
- **THEN** l'errore e' `only 'native link' can start a statement, not 'native lib'`
