# Spec Delta

## MODIFIED Requirements

### Requirement: Date restituisce la data corrente

`time.Date(bool! utc:=false)` SHALL restituire un valore `date` con la data corrente: quella
del fuso orario locale del processo quando `utc` è `false`, quella UTC quando `utc` è `true`.

#### Scenario: data locale
- **WHEN** il programma esegue `import time` e poi `? (time.Date() is date)`
- **THEN** stampa `true`, e la data è quella che `date +%Y-%m-%d` dà nello stesso momento

#### Scenario: data UTC
- **WHEN** il programma esegue `import time` e poi `? time.Date(utc:=true)`
- **THEN** stampa la data che `date -u +%Y-%m-%d` dà nello stesso momento

#### Scenario: utc non può essere nil
- **WHEN** il programma esegue `import time` e poi `time.Date(nil)`
- **THEN** l'esecuzione fallisce con `Date: utc: value nil is not compatible with type bool!`

#### Scenario: firma
- **WHEN** il programma esegue `import time` e poi `? time.Date`
- **THEN** stampa `<func date time.Date(bool! utc:=false) -- built-in>`
