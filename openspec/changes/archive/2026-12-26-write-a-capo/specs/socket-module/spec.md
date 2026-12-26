## MODIFIED Requirements

### Requirement: Testo senza byte 0

`Write(text := "", newline := true)` SHALL spedire il testo seguito da `\n`, e solo il testo se `newline` e' `false`. `ReadLine()` SHALL dare la riga seguente senza l'a capo, `Read(count)` fino a `count` byte, `ReadAll()` tutto fino alla chiusura; ognuno `nil` se la connessione e' finita e non
c'e' piu' niente da leggere.

#### Scenario: righe
- **WHEN** arrivano `GET / HTTP/1.0`, `\r\n` e una riga vuota
- **THEN** `ReadLine()` da' `GET / HTTP/1.0` e poi `""`

#### Scenario: a capo
- **WHEN** un lato esegue `Write("a", false)`, `Write("b")` e `Write("c")`
- **THEN** l'altro legge con `ReadLine()` `ab` e poi `c`
