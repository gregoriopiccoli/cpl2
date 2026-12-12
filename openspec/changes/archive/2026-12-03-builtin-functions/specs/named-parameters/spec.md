# Spec Delta

## MODIFIED Requirements

### Requirement: Le chiamate con nomi sbagliati sono errori
La chiamata SHALL fallire con un errore a runtime, senza eseguire il corpo, quando: un nome non è
un parametro della proc/func/metodo o del built-in; un parametro riceve due valori (per posizione
e per nome, o due volte per nome); i valori posizionali sono più dei parametri; la chiamata con
parametri per nome è diretta a un oggetto che non accetta parametri per nome.

#### Scenario: nome sconosciuto
- **WHEN** il programma chiama `p(c:=1)`
- **THEN** l'esecuzione fallisce con `parameter 'c' not found calling p`

#### Scenario: parametro passato due volte
- **WHEN** il programma chiama `p(1, a:=2)`
- **THEN** l'esecuzione fallisce con `parameter 'a' passed twice calling p`

#### Scenario: troppi valori posizionali
- **WHEN** il programma chiama `p(1, 2, 3, b:=4)`
- **THEN** l'esecuzione fallisce con l'errore `too many parameters` delle chiamate senza nomi

#### Scenario: builtin
- **WHEN** il programma chiama `typecheck(x:=true)`
- **THEN** l'esecuzione fallisce con `parameter 'x' not found calling typecheck`

#### Scenario: oggetto che non accetta nomi
- **WHEN** il programma dichiara `var int x := 1` e chiama `x(y:=1)`
- **THEN** l'esecuzione fallisce con `named parameters are allowed only calling proc, func or methods`
