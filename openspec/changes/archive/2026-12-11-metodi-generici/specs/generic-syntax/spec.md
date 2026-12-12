# Spec Delta

## REMOVED Requirements

### Requirement: Le forme generiche compilano ma non girano
**Reason**: con i metodi generici nessuna forma generica emette più un `COMMENT`: tutte girano.
**Migration**: gli scenari ancora validi passano al requisito "Le forme generiche girano"; la
semantica è in `generic-classes`, `generic-functions` e `generic-methods`.

## ADDED Requirements

### Requirement: Le forme generiche girano
Classi, func, proc e metodi con parametri di tipo e i tipi nominali con argomenti SHALL girare con la
semantica di `generic-classes`, `generic-functions` e `generic-methods`; nessuno SHALL emettere un
`COMMENT`. I nomi citati nei vincoli e negli argomenti SHALL essere letti prima, quindi un nome che
non esiste dà `name not found`.

#### Scenario: classe conforme a un generico
- **WHEN** si compila ed esegue un programma con `class aaa`, `end`, `class mia <aaa[int]>`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr una riga che contiene `class m.aaa is not generic`

#### Scenario: metodo generico con vincolo
- **WHEN** si compila ed esegue un programma con `class sortable`, `end`, `class c`, `func [T<sortable>] int f()`, `result := 0`, `end`, `end`, `? "dopo"`
- **THEN** stampa `dopo` e l'esecuzione termina con codice d'uscita 0

#### Scenario: func con vincolo
- **WHEN** si compila ed esegue un programma con `class sortable`, `end`, `func [T<sortable>] int f()`, `result := 0`, `end`, `? "dopo"`
- **THEN** stampa `dopo` e l'esecuzione termina con codice d'uscita 0

#### Scenario: variabile di tipo generico
- **WHEN** si compila ed esegue un programma con `class aa`, `end`, `var aa[int] x`, `? "dopo"`
- **THEN** l'esecuzione termina con codice d'uscita 1, su stderr `class m.aa is not generic` e su stdout niente

#### Scenario: nome del vincolo inesistente
- **WHEN** si compila ed esegue un programma con solo `class mia <aaa[int]>`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `aaa name not found`

#### Scenario: classe generica dichiarata
- **WHEN** si compila ed esegue un programma con `class [T] mia`, `end`, `? "dopo"`
- **THEN** stampa `dopo` e l'esecuzione termina con codice d'uscita 0
