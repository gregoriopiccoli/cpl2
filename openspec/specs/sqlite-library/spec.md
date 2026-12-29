# sqlite-library Specification

## Purpose
La libreria `sqlite` di `lib/`: descrivere un database SQLite, collegarsi, eseguire frasi con i parametri e leggere le righe una alla volta come
oggetti di una classe, con i nomi e i tipi controllati.

## Requirements

### Requirement: DB descrive il database

`sqlite.DB(file)` SHALL descrivere un database senza aprirlo, e `Connect()` SHALL aprire una connessione nuova con le sue caratteristiche: `file`, `readonly`, `timeout`, `foreign_keys`. Un file che non si puo' aprire SHALL essere un errore che lo nomina.

#### Scenario: sola lettura
- **WHEN** un programma si collega con `readonly` a un database esistente ed esegue un `insert`
- **THEN** l'`insert` e' un errore, e una `select` riesce

### Requirement: Query da' le righe come oggetti di una classe

`c.Query[T](sql, valori...)` SHALL dare un `ResultSet[T]`. Ogni riga SHALL essere un'istanza nuova di `T`, con il valore di ogni colonna nell'attributo con lo stesso nome. Un attributo senza colonna SHALL tenere il suo valore iniziale.

#### Scenario: una classe
- **WHEN** `Cliente` ha `var str! codice := ""` e `var float sconto`, e si esegue `c.Query[Cliente]("select 'A1' as codice, 12 as sconto").Next()`
- **THEN** la riga e' un `Cliente` con `codice` `A1` e `sconto` `12.0`

#### Scenario: senza una classe
- **WHEN** si esegue `c.Query[dict[any]]("select 1 as n").Next()["n"]`
- **THEN** il valore e' `1`

### Requirement: Una colonna senza attributo

Una colonna che non corrisponde a un attributo di `T` SHALL essere un errore di `Query`, prima di leggere, che nomina la colonna e la classe.

#### Scenario: nessuna riga
- **WHEN** la frase ha una colonna `zz`, `Cliente` non ha `zz` e il risultato e' vuoto
- **THEN** `Query` e' un errore che nomina `zz`

### Requirement: Tipi dei valori

Un valore SHALL essere scritto solo se sta nel tipo dell'attributo, anche senza `-c`. Un intero SHALL diventare `bool` in un attributo `bool`, e un testo una data, un istante o un'ora in un attributo di quel tipo.

#### Scenario: conversioni
- **WHEN** `attivo` e' un `bool`, `nato` un `date` e la riga e' `select 1 as attivo, '1990-02-03' as nato`
- **THEN** `attivo` e' `true` e `nato` e' `1990-02-03`

#### Scenario: NULL
- **WHEN** `codice` e' uno `str!` e la colonna `codice` della riga e' `NULL`
- **THEN** leggere la riga e' un errore che nomina `codice`

### Requirement: Una riga alla volta

Un `ResultSet[T]` SHALL essere un `Iterable[T]` e leggere le righe quando servono, senza tenere quelle gia' date. `Eof()` SHALL dire se sono finite, `Next()` SHALL dare la prossima, e un errore dopo l'ultima; un `for each` SHALL scorrerlo direttamente.

#### Scenario: un milione di righe
- **WHEN** un `for each` scorre un milione di righe senza conservarle
- **THEN** la memoria usata non cresce con il numero delle righe

#### Scenario: due righe
- **WHEN** un programma tiene il risultato di due `Next()` consecutive
- **THEN** sono due oggetti diversi, ognuno con la sua riga

### Requirement: Chiusura

Un `ResultSet` SHALL chiudersi dopo l'ultima riga, con `Close()` e quando e' rilasciato. Chiudere la connessione SHALL chiudere i suoi `ResultSet`: leggerne uno dopo SHALL essere un errore.

#### Scenario: la connessione chiusa
- **WHEN** un programma legge una riga di un `ResultSet` che ne ha altre, chiude la connessione e chiama `Next()`
- **THEN** e' un errore

### Requirement: Exec e parametri

`Exec(sql, valori...)` SHALL eseguire una frase e dare il numero di righe cambiate. In `Query` e `Exec` i valori SHALL andare ai `?` della frase, mai nel testo; un numero di valori diverso SHALL essere un errore, anche senza `-c`.

#### Scenario: un apice
- **WHEN** si esegue `c.Exec("insert into clienti (codice) values (?)", "D'Angelo")`
- **THEN** il risultato e' `1` e il codice salvato e' `D'Angelo`

### Requirement: Compilare senza SQLite

`make` SHALL riuscire anche senza il pacchetto di sviluppo di SQLite, con una nota; il resto di cpl2 SHALL funzionare.

#### Scenario: senza la libreria
- **WHEN** `lib/sqlite.so` non esiste e un programma esegue `import sqlite`
- **THEN** l'errore dice che la libreria nativa non c'e'
