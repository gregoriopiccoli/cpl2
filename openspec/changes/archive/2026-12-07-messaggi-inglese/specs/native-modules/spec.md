# Spec Delta

## MODIFIED Requirements

### Requirement: I nomi di un modulo nativo non si assegnano

Un'assegnazione qualificata a un nome di un modulo nativo SHALL essere un errore runtime
`<modulo>: names of a native module cannot be assigned`, e il nome SHALL restare invariato.

#### Scenario: assegnazione rifiutata
- **WHEN** il programma esegue `import time` e poi `time.Date := 5`
- **THEN** l'esecuzione fallisce con `time: names of a native module cannot be assigned`

#### Scenario: assegnazione rifiutata anche dalla cache in linea
- **WHEN** il programma esegue `import time` e poi, nello stesso ciclo, legge `time.Date` e
  prova ad assegnare `time.Date := 5`
- **THEN** l'esecuzione fallisce con `time: names of a native module cannot be assigned`
