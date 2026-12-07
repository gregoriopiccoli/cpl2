# builtin-module Specification

## Purpose
Definisce la parola riservata `builtin`, che da' un nome al contesto dei built-in: l'accesso
qualificato ai built-in (anche quando un nome del modulo li nasconde), la sua stampa, e la regola
per cui i nomi dei built-in non si assegnano.

## Requirements

### Requirement: builtin vale il contesto dei built-in

`builtin` SHALL essere un'espressione che vale il contesto dei built-in, lo stesso in ogni modulo.
`? builtin` SHALL stampare `<module builtin>`. Un nome che non e' un built-in SHALL essere l'errore
a runtime `<nome> name not found`.

#### Scenario: stampa
- **WHEN** il programma esegue `? builtin`
- **THEN** stampa `<module builtin>`

#### Scenario: nome assente
- **WHEN** il programma esegue `? builtin.Pippo`
- **THEN** l'esecuzione fallisce con `Pippo name not found`

### Requirement: Un built-in si raggiunge anche qualificato

`builtin.<nome>` SHALL leggere il built-in `<nome>` e `builtin.<nome>(...)` SHALL chiamarlo con le
stesse regole della chiamata con il nome nudo (posizionali, per nome, ribaltamento, controllo dei
tipi, messaggi), anche quando il modulo, la funzione o l'istanza dichiarano un nome uguale.

#### Scenario: chiamata qualificata
- **WHEN** il programma esegue `? builtin.At("s", "casa")`
- **THEN** stampa `2`

#### Scenario: built-in nascosto
- **WHEN** il programma dichiara `func int At(int x)` che restituisce `x` ed esegue `? At(7), " ", builtin.At("a", "casa")`
- **THEN** stampa `7 1`

### Requirement: builtin e' una parola riservata

`builtin` SHALL essere una parola riservata: SHALL NOT poter essere il nome di una variabile, di
un parametro, di un membro, di una func/proc, di una classe, di un enum o di un type, ne' essere
assegnato (`builtin := x` e' un errore di sintassi).

#### Scenario: dichiarazione
- **WHEN** viene compilato un sorgente con `var any builtin`
- **THEN** il compilatore riporta un errore di sintassi con il suggerimento `'builtin' is a reserved word and cannot be used as a name` ed esce con un codice diverso da 0

### Requirement: I nomi dei built-in non si assegnano

Un'assegnazione che raggiunge un nome del contesto dei built-in SHALL essere l'errore a runtime
`builtin: names of a native module cannot be assigned`, e il built-in SHALL restare invariato. Vale
per `builtin.<nome> := v` e per l'assegnazione del nome nudo di un built-in che nessun contesto
piu' interno dichiara (`At := 5`), che prima sostituiva il built-in per tutto il processo.

#### Scenario: assegnazione qualificata
- **WHEN** il programma esegue `builtin.At := 1`
- **THEN** l'esecuzione fallisce con `builtin: names of a native module cannot be assigned`

#### Scenario: assegnazione del nome nudo
- **WHEN** il programma esegue `At := 5` dentro un `try` e poi `? At("a", "casa")`
- **THEN** il `catch` riceve `builtin: names of a native module cannot be assigned` e la stampa e' `1`

#### Scenario: nome locale uguale
- **WHEN** il programma dichiara `var int At := 1` ed esegue `At := 2` e `? At`
- **THEN** stampa `2`
