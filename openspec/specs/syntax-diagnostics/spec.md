# syntax-diagnostics Specification

## Purpose

Fissa come il compilatore riporta un errore di sintassi: la posizione del token che il parser non
accetta, la riga del sorgente con il segno sotto la colonna, il token trovato e quelli attesi
descritti a parole, e le note e i suggerimenti che aiutano a trovare la causa (parentesi e blocchi
rimasti aperti, `:=` al posto di `=`, parole riservate usate come nomi).

## Requirements

### Requirement: Un errore di sintassi indica la posizione del token

Un errore di sintassi SHALL essere riportato su stderr come
`<sorgente>:<riga>:<colonna>: syntax error: <descrizione>` (senza `<sorgente>:` in modalita'
standard input), con la posizione del token che il parser non ha potuto accettare. La colonna SHALL
partire da 1 e contare i caratteri UTF-8. La fine della riga SHALL stare nella colonna che segue
l'ultimo carattere della riga; la fine del file, nella stessa posizione sull'ultima riga letta.

#### Scenario: colonna di un simbolo
- **WHEN** la riga 5 di `d.cpl` e' `var int y = 3` e viene eseguito `cpl2-comp d.cpl`
- **THEN** su stderr compare una riga che inizia con `d.cpl:5:11: syntax error: `

### Requirement: Un errore di sintassi mostra la riga con il segno

Dopo il messaggio SHALL comparire la riga del sorgente, preceduta dal suo numero e da ` | `, e una
riga con un `^` sotto la colonna dell'errore, allineato anche quando la riga contiene tabulazioni.

#### Scenario: riga e segno
- **WHEN** la riga 5 di `d.cpl` e' `var int y = 3` e viene eseguito `cpl2-comp d.cpl`
- **THEN** al messaggio seguono la riga `var int y = 3` preceduta da `5 | ` e una riga con `^` sotto il carattere `=`

#### Scenario: tabulazione prima del token
- **WHEN** la riga che contiene l'errore inizia con una tabulazione
- **THEN** la riga del segno riproduce la tabulazione e il `^` cade sotto il token

#### Scenario: modalita' standard input
- **WHEN** viene eseguito `cpl2-comp < d.cpl` con lo stesso errore
- **THEN** la riga dell'errore inizia con `5:11: syntax error: `

### Requirement: Un errore di sintassi descrive il token trovato

La descrizione SHALL iniziare con `unexpected ` seguito dal token trovato a parole: un simbolo fra
apici (`'='`, `':='`, `')'`), `end of line`, `end of file`, `reserved word '<parola>'`,
`name '<nome>'`, `number <testo>`, `string "<testo>"`, `date literal <testo>`.

#### Scenario: simbolo
- **WHEN** si compila `var int y = 3`
- **THEN** la descrizione inizia con `unexpected '='`

#### Scenario: parola riservata
- **WHEN** si compila `var int class := 1`
- **THEN** la descrizione inizia con `unexpected reserved word 'class'`

#### Scenario: fine riga
- **WHEN** si compila `var int x := 1 +` seguito da una riga `? x`
- **THEN** la descrizione dell'errore alla riga 1 inizia con `unexpected end of line`

### Requirement: Un errore di sintassi elenca i token attesi

Dopo il token trovato la descrizione SHALL elencare, dopo `, expected `, i token che il parser
avrebbe accettato in quel punto, calcolati sullo stato del parser prima del token rifiutato,
separati da `, ` e l'ultimo da ` or `; una lista troppo lunga SHALL essere abbreviata. Se il
calcolo non e' disponibile con la versione di lemon in uso, la descrizione SHALL fermarsi al token
trovato.

#### Scenario: assegnamento con =
- **WHEN** si compila `var int y = 3`
- **THEN** fra i token attesi compare `':='`

### Requirement: I token attesi si riassumono per categoria

I token attesi che formano una categoria SHALL essere riassunti dal suo nome: `an expression` per
gli inizi di un'espressione, `a type` per gli inizi di un tipo, `a name` per un identificatore.

#### Scenario: espressione mancante
- **WHEN** si compila `var int x := 1 +` seguito da una riga `? x`
- **THEN** la descrizione e' `unexpected end of line, expected an expression`

#### Scenario: parentesi da chiudere
- **WHEN** si compila `? f(1,)`
- **THEN** la descrizione inizia con `unexpected ')'` e fra gli attesi compare `an expression`

### Requirement: Una parentesi aperta ha una nota

Lo scanner SHALL tenere la pila delle parentesi aperte (`(`, `[`, `{`) con riga e colonna. Quando un
errore di sintassi avviene con almeno una parentesi aperta, al messaggio SHALL seguire la nota
`<sorgente>:<riga>:<colonna>: note: '<p>' opened here is still open` per la piu' interna.

#### Scenario: parentesi non chiusa
- **WHEN** la riga 2 e' `x := (1 + 2` e la riga 3 e' `? x`
- **THEN** l'errore di sintassi e' seguito da una nota che inizia con `<sorgente>:2:6: note: '(' opened here is still open`

### Requirement: Le parentesi chiuse male non sospendono il fine riga

Una parentesi chiusa da quella di un altro tipo SHALL togliere l'aperta dalla pila e, se ne segue un
errore, dare la nota `note: '<p>' opened here is closed by '<q>'`. Una parentesi di chiusura senza
apertura SHALL NOT cambiare la pila, e il fine riga SHALL continuare a essere passato al parser.

#### Scenario: chiusura in piu'
- **WHEN** il sorgente e' `? 1)`, seguito dalle righe `? 2` e `var int y = 3`
- **THEN** il compilatore segnala l'errore della riga 1 e anche quello della riga 3, e il codice d'uscita e' 2

#### Scenario: chiusura del tipo sbagliato
- **WHEN** si compila `? (1]`
- **THEN** l'errore di sintassi e' seguito da una nota con `'(' opened here is closed by ']'`

### Requirement: Un blocco senza chiusura ha una nota a fine file

Lo scanner SHALL tenere la pila dei blocchi aperti dalle parole che iniziano un'istruzione (`if`,
`for`, `while`, `switch`, `try`, `func`, `proc`, `class`, `begin`, chiusi da `end`; `repeat`, chiuso
da `until`), con riga e colonna; una dichiarazione `abstract` SHALL NOT restare aperta. Quando
l'errore avviene sulla fine del file con almeno un blocco aperto, SHALL seguire la nota
`<sorgente>:<riga>:<colonna>: note: '<parola>' opened here has no matching '<chiusura>'` per il
piu' interno.

#### Scenario: if senza end
- **WHEN** il sorgente e' `var int x := 1`, `if x > 0`, `  ? x` e finisce
- **THEN** l'errore `unexpected end of file` e' seguito dalla nota `<sorgente>:2:1: note: 'if' opened here has no matching 'end'`

#### Scenario: func senza end
- **WHEN** il sorgente e' `func int f(int a)`, `  result := a` e finisce
- **THEN** la nota e' `<sorgente>:1:1: note: 'func' opened here has no matching 'end'`

#### Scenario: metodo astratto
- **WHEN** una classe dichiara `func int area() abstract` e il resto del sorgente e' corretto
- **THEN** non compare nessuna nota e la compilazione riesce

#### Scenario: begin senza end
- **WHEN** il sorgente e' `begin "x"`, `  ? 1` e finisce
- **THEN** la nota e' `<sorgente>:1:1: note: 'begin' opened here has no matching 'end'`

### Requirement: Gli sbagli frequenti hanno un suggerimento

Dopo il messaggio e le note SHALL comparire una riga `hint: ...` quando l'errore e' uno sbaglio
frequente riconosciuto: `=` dove e' atteso `:=` (`hint: use ':=' to assign`), una parola riservata
dove e' atteso un nome (`hint: '<parola>' is a reserved word and cannot be used as a name`), una
dichiarazione `var` senza tipo (`hint: a declaration needs a type, e.g. var any <nome> := ...`).

#### Scenario: uguale al posto di assegna
- **WHEN** si compila `var int y = 3`
- **THEN** compare `hint: use ':=' to assign`

#### Scenario: parola riservata
- **WHEN** si compila `var int class := 1`
- **THEN** compare `hint: 'class' is a reserved word and cannot be used as a name`

#### Scenario: var senza tipo
- **WHEN** si compila `var x := 1`
- **THEN** compare `hint: a declaration needs a type, e.g. var any x := ...`

### Requirement: Note e suggerimenti non contano come errori

Il codice d'uscita del compilatore SHALL restare il numero di errori: ogni errore di sintassi
riportato conta uno, le note e i suggerimenti non contano.

#### Scenario: un errore con suggerimento
- **WHEN** il sorgente e' la sola riga `var int y = 3`
- **THEN** compaiono il messaggio e il suggerimento, e il codice d'uscita e' 1
