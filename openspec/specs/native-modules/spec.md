# native-modules Specification

## Purpose

Definisce i moduli nativi: insiemi di built-in scritti in C++ che un programma vede solo dopo
averli importati con `import`, a differenza dei built-in sempre presenti.

## Requirements

### Requirement: Un modulo nativo si usa solo dopo import

`import <nome>` di un modulo nativo SHALL creare nel contesto dell'importatore il simbolo
`<nome>`, il cui valore è il modulo, con le stesse regole dei moduli `.pcd`: nessun nome del
modulo copiato, e un nome locale già presente è l'errore `<nome>: name already in context`. Le funzioni del modulo SHALL essere raggiungibili come `<nome>.<funzione>`. Senza
l'`import` i nomi del modulo SHALL NOT essere visibili.

#### Scenario: chiamata dopo import
- **WHEN** il programma esegue `import time` e poi `? (time.Milliseconds() is int)`
- **THEN** stampa `true`

#### Scenario: senza import il nome non esiste
- **WHEN** il programma, senza `import time`, esegue `? Milliseconds()`
- **THEN** l'esecuzione fallisce con `Milliseconds name not found`

#### Scenario: stampa del modulo
- **WHEN** il programma esegue `import time` e poi `? time`
- **THEN** stampa `<module time>`

### Requirement: Un modulo nativo si carica una volta

Il modulo nativo SHALL essere creato al primo `import` che lo richiede e SHALL essere lo stesso
oggetto per ogni `import` successivo da moduli diversi, come un modulo `.pcd` in cache.

#### Scenario: due import nello stesso programma
- **WHEN** il programma esegue `import time` due volte
- **THEN** il secondo `import` fallisce con `time: name already in context`

#### Scenario: import da due moduli
- **WHEN** un modulo `m` esegue `import time` e il programma esegue `import m`, `import time`,
  `? m.time` e `? (time.Milliseconds() is int)`
- **THEN** stampa `<module time>` e poi `true`, senza errori

### Requirement: Un modulo nativo ha la precedenza su un file con lo stesso nome

Quando il nome scritto nell'`import` e' quello di un modulo nativo, `import` SHALL usarlo da qualunque cartella e SHALL NOT cercare
né caricare il file `.pcd` derivato da quel nome, anche quando quel file e' il programma principale.

#### Scenario: file omonimo ignorato
- **WHEN** nella directory del programma esiste `time.pcd` che stampa `caricato` e il programma
  esegue `import time` e poi `? time.Date`
- **THEN** non stampa `caricato` e stampa la firma di `Date`

#### Scenario: programma con il nome di un modulo nativo
- **WHEN** il programma principale `time.pcd` esegue `import time` e poi `? (time.Milliseconds() is int)`
- **THEN** stampa `true`

#### Scenario: file omonimo in una sottocartella
- **WHEN** `geo/math.pcd` dichiara `x` uguale a `7` e il programma esegue `import geo.math` e `? geo.math.x`
- **THEN** stampa `7`

### Requirement: I nomi di un modulo nativo non si assegnano

Un'assegnazione qualificata a un nome di un modulo nativo SHALL essere un errore runtime
`<modulo>: names of a native module cannot be assigned`, e il nome SHALL restare invariato.

#### Scenario: assegnazione rifiutata
- **WHEN** il programma esegue `import time` e poi `time.Date := 5`
- **THEN** l'esecuzione fallisce con `time: names of a native module cannot be assigned`

#### Scenario: assegnazione rifiutata anche dalla cache in linea
- **WHEN** il programma esegue `import time` e poi, nello stesso ciclo, legge `time.Date` e
  prova ad assegnare `time.Date := 5`
- **THEN** l'esecuzione fallisce con `time: names of a native module cannot be assigned`
