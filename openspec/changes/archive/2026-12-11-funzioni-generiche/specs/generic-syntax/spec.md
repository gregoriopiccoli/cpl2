# Spec Delta

## MODIFIED Requirements

### Requirement: Le forme generiche compilano ma non girano
Finché la semantica dei metodi generici non c'è, il p-code di una func o proc con parametri di tipo
dichiarata **in una classe** SHALL contenere un `COMMENT` e l'esecuzione SHALL fermarsi con `pcode
not implemented` prima di creare il metodo. Le classi generiche, i tipi nominali con argomenti e le
func e proc generiche del modulo non emettono più un `COMMENT`: girano con la semantica di
`generic-classes` e `generic-functions`. I nomi citati si leggono comunque prima (un nome che non
esiste dà `name not found`).

#### Scenario: classe conforme a un generico
- **WHEN** si compila ed esegue un programma con `class aaa`, `end`, `class mia <aaa[int]>`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr una riga che contiene `class m.aaa is not generic`

#### Scenario: metodo generico con vincolo
- **WHEN** si compila ed esegue un programma con `class sortable`, `end`, `class c`, `func [T<sortable>] int f()`, `result := 0`, `end`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr una riga che contiene `pcode not implemented:` e `da fare generics`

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
