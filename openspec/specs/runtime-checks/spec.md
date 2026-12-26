# runtime-checks Specification

## Purpose
Definire quali controlli fa l'interprete durante l'esecuzione: niente senza opzioni, i tipi, i contratti e i test con le opzioni; quali errori restano sempre; che cosa vale per i programmi gia' compilati e per i corpi tradotti in C++.

## Requirements

### Requirement: Senza opzioni non si controlla niente
Senza `--typecheck`, `--contracts`, `--laws` e `--check` l'interprete SHALL NOT controllare i tipi, SHALL NOT valutare le condizioni dei contratti e SHALL NOT eseguire i test.

#### Scenario: un assert falso
- **WHEN** un programma ha `assert 1 = 2` e poi `? "fine"`, e si esegue `./interpreter m`
- **THEN** stampa `fine` e il codice d'uscita e' 0

### Requirement: L'opzione dei contratti
Con `--contracts` l'interprete SHALL controllare `pre`, `post` (scritti ed ereditati), `assert`, `assume`, `invariant`, `state` e gli stati di classe di metodi e attributi, e SHALL NOT per questo controllare i tipi.

#### Scenario: un pre violato
- **WHEN** `f` ha `pre n > 0` e si esegue `./interpreter --contracts m`, che chiama `f(0)`
- **THEN** l'esecuzione si ferma con `pre failed`

### Requirement: Gli errori che restano sempre
Gli errori delle operazioni, degli argomenti dei built-in e delle dichiarazioni SHALL restare gli stessi con qualunque opzione.

#### Scenario: indice fuori dai limiti
- **WHEN** si esegue senza opzioni un programma che legge `a[5]` di un array di 2 elementi
- **THEN** l'errore e' `array: index 5 out of range`

### Requirement: Contratti dei programmi gia' compilati
Un `.pcd` compilato prima di questa change SHALL controllare i suoi contratti con qualunque opzione, come quando e' stato compilato.

#### Scenario: pcd vecchio
- **WHEN** si esegue senza opzioni un `.pcd` di prima con un `assert` falso
- **THEN** l'esecuzione si ferma con `assert failed`

### Requirement: I corpi tradotti in C++ controllano sempre
Il corpo di una func `native auto` eseguito dalla libreria SHALL controllare tipi e contratti con qualunque opzione; i `pre` e i `post` della sua firma, in una chiamata da cpl2, SHALL seguire le opzioni.

#### Scenario: assert in un corpo tradotto
- **WHEN** senza opzioni il corpo in C++ di `g` arriva a un `assert` falso
- **THEN** la chiamata fallisce con `assert failed`
