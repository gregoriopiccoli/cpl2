# assume-statement Specification

## Purpose
L'istruzione `assume`: un fatto che il programmatore dà per vero, controllato a runtime finché non
c'è un dimostratore che lo usi senza dimostrarlo.

## Requirements

### Requirement: assume si controlla come assert
`assume <cond>` e `assume <cond> : <msg>` SHALL essere istruzioni ammesse dove è ammesso `assert`.
Una condizione `true` non fa nulla; `false` SHALL essere un errore a runtime sulla riga
dell'`assume`: `assume fallito`, oppure `assume: <msg>` con il messaggio stampato; una condizione che
non è un `bool` SHALL essere `assume: la condizione non e' un bool`. Il messaggio è valutato anche
quando la condizione è vera. Con e senza `--typecheck`.

#### Scenario: assume vera
- **WHEN** il programma esegue `assume 1<2` e poi `? "ok"`
- **THEN** stampa `ok`

#### Scenario: assume falsa
- **WHEN** il programma esegue `assume 1>2`
- **THEN** l'esecuzione fallisce con `assume fallito` sulla riga dell'`assume`

#### Scenario: assume con messaggio
- **WHEN** il programma esegue `assume 1>2 : "mai"`
- **THEN** l'esecuzione fallisce con `assume: mai`

#### Scenario: assume è riservata
- **WHEN** si compila `var int assume := 1`
- **THEN** il compilatore segnala un errore di sintassi
