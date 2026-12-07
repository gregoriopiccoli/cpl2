# Spec Delta

## MODIFIED Requirements

### Requirement: Il risultato resta nell'intervallo dei letterali

Un metodo che produrrebbe una data con anno fuori da 0000–9999 SHALL fallire con
`<metodo>: date out of range 0000-9999`.

#### Scenario: oltre l'ultimo giorno
- **WHEN** il programma esegue `? #9999-12-31#.AddDays(1)`
- **THEN** l'esecuzione fallisce con `AddDays: date out of range 0000-9999`

#### Scenario: prima del primo giorno
- **WHEN** il programma esegue `? #0000-01-01#.AddMonths(-1)`
- **THEN** l'esecuzione fallisce con `AddMonths: date out of range 0000-9999`

### Requirement: Firme ed errori dei metodi di date

I metodi di `date` SHALL seguire il protocollo dei metodi built-in e stamparsi con la loro firma
(per esempio `<func date date.AddDays(int! days) -- built-in>`). Un nome che non è un metodo
SHALL fallire con `date: method '<nome>' not found`.

#### Scenario: stampa
- **WHEN** il programma esegue `? #2026-10-11#.DaysTo`
- **THEN** stampa `<func int date.DaysTo(date! other) -- built-in>`

#### Scenario: argomento non data
- **WHEN** il programma esegue `? #2026-10-11#.DaysTo(3)`
- **THEN** l'esecuzione fallisce con `DaysTo: other: value 3 is not compatible with type date!`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `? #2026-10-11#.Hour()`
- **THEN** l'esecuzione fallisce con `date: method 'Hour' not found`

### Requirement: Una parentesi non chiusa è un errore

Una `[` nel pattern senza una `]` successiva SHALL far fallire l'esecuzione con
`Format: unclosed [ in pattern`. Una `]` senza `[` SHALL essere copiata come testo.

#### Scenario: parentesi aperta
- **WHEN** il programma esegue `? #2026-10-04#.Format("[giorno D")`
- **THEN** l'esecuzione fallisce con `Format: unclosed [ in pattern`

#### Scenario: parentesi chiusa da sola
- **WHEN** il programma esegue `? #2026-10-04#.Format("D]")`
- **THEN** stampa `4]`
