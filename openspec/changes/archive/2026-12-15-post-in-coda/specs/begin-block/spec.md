# Spec Delta

## MODIFIED Requirements

### Requirement: Il post del blocco si controlla all'uscita
`post <cond> [: <msg>]` in testa o in coda al blocco SHALL essere valutato a ogni uscita normale dal
blocco, dopo l'ultima istruzione, nell'ordine in cui è scritto, e vede le variabili del blocco con i
valori finali. Messaggi: `post failed`, `post: <msg>`, `post: the condition is not a bool`, sulla
riga del `post`. Un'uscita per errore SHALL NOT valutare i `post`.

#### Scenario: post soddisfatto
- **WHEN** viene eseguito `var int t := 0`, `begin`, `post t = 6`, `t := 1 + 2 + 3`, `end`, `? t`
- **THEN** viene stampato `6`

#### Scenario: post violato
- **WHEN** viene eseguito `var int t := 0`, `begin`, `post t > 0 : "vuoto"`, `t := 0`, `end`
- **THEN** l'esecuzione fallisce con `post: vuoto` sulla riga del `post`

#### Scenario: post e variabili del blocco
- **WHEN** viene eseguito `begin`, `post k = 5`, `var int k := 5`, `end`
- **THEN** il programma termina senza errori

#### Scenario: post in coda
- **WHEN** viene eseguito `begin "blocco"`, `var int k := 5`, `k := k + 1`, `post k = 6`, `end`
- **THEN** il programma termina senza errori

#### Scenario: uscita per errore
- **WHEN** dentro un `try` viene eseguito un `begin` con `post false` e un corpo che esegue `raise("x")`
- **THEN** il `catch` riceve l'errore `x` e non quello del `post`
