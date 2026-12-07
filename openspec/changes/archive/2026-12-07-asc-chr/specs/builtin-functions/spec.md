# Spec Delta

## ADDED Requirements

### Requirement: Asc restituisce il codice del primo carattere

`Asc(text)` SHALL restituire come `int` il codice del primo carattere di `text`: il codice ASCII per
un carattere ASCII, il code point Unicode per gli altri, decodificando la stringa come UTF-8. I
caratteri dopo il primo SHALL essere ignorati. Una stringa vuota SHALL essere l'errore a runtime
`Asc: empty string`; un primo carattere che non e' UTF-8 valido SHALL essere l'errore
`Asc: invalid UTF-8 string`. `text` e' obbligatorio (`str!`).

#### Scenario: ASCII
- **WHEN** il programma esegue `? Asc("A"), " ", Asc("abc"), " ", Asc(" ")`
- **THEN** stampa `65 97 32`

#### Scenario: carattere non ASCII
- **WHEN** il programma esegue `? Asc("è"), " ", Asc("€")`
- **THEN** stampa `232 8364`

#### Scenario: stringa vuota
- **WHEN** il programma esegue `? Asc("")`
- **THEN** l'esecuzione fallisce con `Asc: empty string`

### Requirement: Chr restituisce il carattere di un codice

`Chr(code)` SHALL restituire la stringa di un solo carattere il cui codice e' `code`, codificata in
UTF-8, per ogni `code` da 0 a 1114111 escluso l'intervallo dei surrogati 55296-57343. Ogni altro
valore SHALL essere l'errore a runtime `Chr: invalid code: <code>`. `code` e' obbligatorio (`int!`).
`Asc(Chr(n))` SHALL valere `n` per ogni `n` valido, 0 compreso.

#### Scenario: ASCII
- **WHEN** il programma esegue `? Chr(65), Chr(98), "[", Chr(32), "]"`
- **THEN** stampa `Ab[ ]`

#### Scenario: a capo
- **WHEN** il programma esegue `? "uno" + Chr(10) + "due"`
- **THEN** stampa `uno` e `due` su due righe

#### Scenario: carattere non ASCII
- **WHEN** il programma esegue `? Chr(232), " ", Chr(8364).Len, " ", Asc(Chr(128512))`
- **THEN** stampa `è 1 128512`

#### Scenario: codice non valido
- **WHEN** il programma esegue `? Chr(-1)`, `? Chr(1114112)` e `? Chr(55296)`
- **THEN** ognuna fallisce con `Chr: invalid code: ` seguito dal numero
