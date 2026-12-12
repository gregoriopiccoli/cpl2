## MODIFIED Requirements

### Requirement: Le diagnostiche identificano il file sorgente e la riga
In modalita' file, ogni diagnostica SHALL riportare il percorso del file sorgente come
prefisso; una diagnostica che riguarda un punto del sorgente SHALL avere la forma
`<sorgente>:<riga>:<colonna>: <messaggio>`, con il numero di riga che riparte da 1 per ciascun
file e la colonna che parte da 1 e conta i caratteri UTF-8. In modalita' standard input le
diagnostiche SHALL essere emesse senza il prefisso del sorgente (`<riga>:<colonna>: <messaggio>`).

#### Scenario: Prefisso con il nome del file
- **WHEN** `b.cpl` contiene un errore di sintassi alla riga 3 e viene eseguito `compiler a.cpl b.cpl`
- **THEN** su stderr compare un messaggio che inizia con `b.cpl:3:`

#### Scenario: La numerazione riparte per ogni file
- **WHEN** due file diversi hanno ciascuno un errore di sintassi alla propria riga 1 e vengono compilati insieme
- **THEN** entrambi i messaggi iniziano con `<file>:1:`

#### Scenario: Modalita' standard input senza prefisso
- **WHEN** l'utente esegue `compiler < a.cpl` e il sorgente ha un errore di sintassi alla riga 3
- **THEN** il messaggio su stderr inizia con `3:`, senza prefisso di file

### Requirement: Le diagnostiche nominano il percorso risolto
Ogni diagnostica emessa durante la traduzione di un sorgente indicato in command line SHALL
essere preceduta dal percorso del file realmente tradotto, cioe' quello aperto, e non dal
percorso originariamente digitato.

#### Scenario: Prefisso con il percorso risolto
- **WHEN** l'utente esegue `compiler fib`, esiste solo `fib.cpl` e `fib.cpl` ha un errore di sintassi alla riga 3
- **THEN** su stderr compare un messaggio che inizia con `fib.cpl:3:`

#### Scenario: Scanner sul percorso risolto
- **WHEN** l'utente esegue `compiler fib`, esiste solo `fib.cpl` e `fib.cpl` contiene una stringa non terminata
- **THEN** su stderr compare `unterminated string` con il prefisso `fib.cpl:`

## ADDED Requirements

### Requirement: Le diagnostiche del compilatore sono in inglese
Tutte le diagnostiche del compilatore SHALL essere in inglese. In particolare, con la posizione
del token interessato: `unterminated string`, `malformed date literal`, `malformed number`,
`this outside a method in a class body`, `invalid date: <letterale>`, `invalid time: <letterale>`,
`invalid date and time: <letterale>`; senza posizione: `cannot open source: <percorsi>: <motivo>`,
`cannot open p-code: <motivo>`.

#### Scenario: stringa non terminata
- **WHEN** la riga 2 di `s.cpl` e' `? "abc` e viene eseguito `compiler s.cpl`
- **THEN** su stderr compare una riga che inizia con `s.cpl:2:3: unterminated string` e il codice d'uscita non e' 0

#### Scenario: data non valida
- **WHEN** viene compilato `? #20261301#`
- **THEN** su stderr compare `invalid date: #20261301#` e il codice d'uscita non e' 0

#### Scenario: sorgente assente
- **WHEN** l'utente esegue `compiler manca` e non esistono ne' `manca` ne' `manca.cpl`
- **THEN** su stderr compare un messaggio che inizia con `cannot open source: manca, manca.cpl: `

### Requirement: I messaggi sulle opzioni sono in inglese
Un errore nella riga di comando del compilatore SHALL essere segnalato con uno dei messaggi
`unknown option: <opzione>`, `option <opzione> requires a value`,
`option <opzione> does not take a value: <valore>`, gli stessi degli altri programmi del progetto.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `compiler -x fib.cpl`
- **THEN** su stderr compare `unknown option: -x` e il codice di uscita e' 1
