## ADDED Requirements

### Requirement: start max in un corpo tradotto
Uno `start max` di una func `native auto` del modulo, con argomenti e risultato `int`, `float`, `bool` o `str`, assegnato a una variabile locale `thread[T]` usata solo per `Result()` e `Join()`, SHALL essere tradotto in C++. Senza posto la chiamata SHALL essere diretta, senza creare oggetti dell'interprete. Negli altri casi lo SHALL eseguire l'interprete.

#### Scenario: una ricorsione tradotta
- **WHEN** `f(n)` `native auto` esegue `var thread[int] a := start max 4 f(n-1)`, `var int b := f(n-2)`, `result := a.Result() + b`, e si chiama `f(30)` con la libreria compilata
- **THEN** il risultato e' quello del corpo cpl2, e `cpl2-comp --native` non dice che ci sono istruzioni eseguite dall'interprete

#### Scenario: un thread in un array
- **WHEN** un corpo `native auto` mette `start max 4 f(1)` in un `array[thread[int]]`
- **THEN** il risultato e' quello del corpo cpl2

### Requirement: Errori di start max in un corpo tradotto
Un errore di una chiamata lanciata da un corpo tradotto SHALL uscire dove uscirebbe nel corpo cpl2, con lo stesso messaggio, valore e riga. Uno che nessuno ha chiesto SHALL essere scritto alla fine del programma, che SHALL finire con codice 1.

#### Scenario: un errore da Result
- **WHEN** la func lanciata esegue `raise("ko")` e il corpo tradotto chiama `Result()` dentro un `try`
- **THEN** il `catch` riceve `ko` con la riga del `raise`

#### Scenario: un errore non chiesto
- **WHEN** la func lanciata esegue `raise("ko")` e il corpo tradotto finisce senza `Result()` ne' `Join()`
- **THEN** il programma prosegue, alla fine scrive l'errore su stderr ed esce con 1

### Requirement: start max tradotto dentro own
Un corpo tradotto che arriva a uno `start max` mentre il thread ha un `own` aperto SHALL dare l'errore `start: max cannot be used inside own`, come il corpo cpl2.

#### Scenario: chiamato da dentro own
- **WHEN** nel corpo di `own n` si chiama `g`, `native auto`, che esegue `start max 4 f(1)`
- **THEN** c'e' l'errore, con la libreria e senza
