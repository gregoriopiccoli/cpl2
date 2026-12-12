# Spec Delta

## MODIFIED Requirements

### Requirement: Le chiamate con nomi sbagliati sono errori
La chiamata SHALL fallire con un errore a runtime, senza eseguire il corpo, quando: un nome non è
un parametro della proc/func/metodo o del built-in, salvo che la proc/func/metodo abbia un
variadico nominato (`T nome*`), che lo raccoglie; un parametro riceve due valori (per posizione
e per nome, o due volte per nome); i valori posizionali sono più dei parametri, salvo che la
proc/func/metodo abbia un variadico posizionale (`T nome ...`), che li raccoglie; il nome è quello
di un parametro variadico; la chiamata con parametri per nome è diretta a un oggetto che non
accetta parametri per nome.

#### Scenario: nome sconosciuto
- **WHEN** il programma chiama `p(c:=1)`
- **THEN** l'esecuzione fallisce con `parameter 'c' not found calling p`

#### Scenario: nome sconosciuto raccolto dal variadico nominato
- **WHEN** il programma dichiara `proc q(int a, any d*)` e chiama `q(1, c:=1)`
- **THEN** la chiamata riesce e `d` contiene la chiave `c`

#### Scenario: parametro passato due volte
- **WHEN** il programma chiama `p(1, a:=2)`
- **THEN** l'esecuzione fallisce con `parameter 'a' passed twice calling p`

#### Scenario: troppi valori posizionali
- **WHEN** il programma chiama `p(1, 2, 3, b:=4)`
- **THEN** l'esecuzione fallisce con l'errore `too many parameters` delle chiamate senza nomi

#### Scenario: valori posizionali raccolti dal variadico posizionale
- **WHEN** il programma dichiara `proc r(int a, int x ...)` e chiama `r(1, 2, 3, k:=4)`
- **THEN** l'esecuzione fallisce con `parameter 'k' not found calling r`, perché `r` non ha un variadico nominato; con `r(1, 2, 3)` la chiamata riesce e `x` vale `[2,3]`

#### Scenario: variadico passato per nome
- **WHEN** il programma dichiara `proc r(int a, int x ...)` e chiama `r(1, x:=2)`
- **THEN** l'esecuzione fallisce con `parameter 'x' is variadic calling r`

#### Scenario: builtin
- **WHEN** il programma chiama `typecheck(x:=true)`
- **THEN** l'esecuzione fallisce con `parameter 'x' not found calling typecheck`

#### Scenario: oggetto che non accetta nomi
- **WHEN** il programma dichiara `var int x := 1` e chiama `x(y:=1)`
- **THEN** l'esecuzione fallisce con `named parameters are allowed only calling proc, func or methods`
