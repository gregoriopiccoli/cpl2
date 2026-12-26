# assume-statement Specification

## Purpose
L'istruzione `assume`: un fatto che il programmatore dà per vero, controllato a runtime finché non
c'è un dimostratore che lo usi senza dimostrarlo.

## Requirements

### Requirement: assume si controlla come assert
`assume <cond>` e `assume <cond> : <msg>` SHALL essere istruzioni ammesse dove è ammesso `assert`.
Una condizione `true` non fa nulla; `false` SHALL essere un errore a runtime sulla riga
dell'`assume`: `assume failed`, oppure `assume: <msg>` con il messaggio stampato; una condizione che
non è un `bool` SHALL essere `assume: the condition is not a bool`. Il messaggio è valutato anche
quando la condizione è vera. Come un `assert`, si valuta solo quando si controllano i contratti.

#### Scenario: assume vera
- **WHEN** il programma esegue `assume 1<2` e poi `? "ok"`
- **THEN** stampa `ok`

#### Scenario: assume falsa
- **WHEN** il programma esegue `assume 1>2`
- **THEN** l'esecuzione fallisce con `assume failed` sulla riga dell'`assume`

#### Scenario: assume con messaggio
- **WHEN** il programma esegue `assume 1>2 : "mai"`
- **THEN** l'esecuzione fallisce con `assume: mai`

#### Scenario: assume è riservata
- **WHEN** si compila `var int assume := 1`
- **THEN** il compilatore segnala un errore di sintassi

### Requirement: Le chiamate in un assume sono pure

Ogni chiamata scritta nella condizione o nel messaggio di un `assume` SHALL controllare il
chiamato come in un `assert`: un chiamato non puro SHALL essere l'errore a runtime `<nome> is not
pure` alla riga dell'`assume`.

#### Scenario: assume con una funzione non pura
- **WHEN** si esegue `assume f() = 1`, con `f` func senza `pure`
- **THEN** è l'errore a runtime `f is not pure`
