# line-continuation Specification

## Purpose
Fissa come un'istruzione si scrive su piu' righe fuori dalle parentesi: il segno `\` in fondo alla riga, dove e' ammesso, e
che cosa cambia nel p-code e nella sessione interattiva.

## Requirements

### Requirement: Un \ in fondo alla riga la unisce alla successiva

Fuori da stringhe e commenti, un `\` seguito fino alla fine della riga solo da blank e commenti chiusi SHALL togliere quel
fine riga: l'istruzione continua nella riga successiva. SHALL togliere un solo fine riga. Dentro una parentesi aperta non
SHALL cambiare niente.

#### Scenario: espressione su due righe
- **WHEN** si esegue `? 1 + \` seguito dalla riga `  2`
- **THEN** l'output e' `3`

#### Scenario: commento dopo il segno
- **WHEN** si esegue `? 1 + \ -- nota` seguito dalla riga `  2`
- **THEN** l'output e' `3`

#### Scenario: riga vuota dopo il segno
- **WHEN** si esegue `? 1 \` seguito da una riga vuota e da `? 2`
- **THEN** l'output e' `1` e poi `2`

#### Scenario: dentro una stringa
- **WHEN** si esegue `? "a\"`
- **THEN** l'output e' `a\`

### Requirement: Il p-code e' quello dell'istruzione su una riga

Una riga unita alla precedente non SHALL emettere il proprio `LINE`: un errore a runtime riporta la riga in cui comincia
l'istruzione.

#### Scenario: errore a runtime nella riga che continua
- **WHEN** la riga 1 di `p.cpl` e' `? 1 + \` e la riga 2 e' `  1 div 0`
- **THEN** l'errore e' `p:1: integer division by zero`

### Requirement: Un \ altrove e' un errore

Un `\` fuori da stringhe e commenti che non e' in fondo alla riga SHALL essere l'errore di compilazione
`'\' must be at the end of the line`, nella posizione del segno, contato nel codice di uscita.

#### Scenario: segno in mezzo alla riga
- **WHEN** si compila `var int x := 1 \ + 2`
- **THEN** il messaggio e' `1:16: '\' must be at the end of the line` e il codice di uscita e' 1

### Requirement: Un pezzo della sessione che finisce con \ e' incompleto

`cpl2-comp --repl` SHALL uscire con 2, senza stampare niente, quando l'input finisce subito dopo una riga che termina con `\`.

#### Scenario: sessione interattiva
- **WHEN** nella sessione si scrivono le righe `? 1 + \` e `  2`
- **THEN** la sessione aspetta la seconda riga e stampa `3`
