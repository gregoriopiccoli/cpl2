## MODIFIED Requirements

### Requirement: LOADX restituisce il valore del nome nel contenitore
`LOADX nome` SHALL sostituire il valore in cima alla pila con il risultato dell'accesso per
nome su quel valore: il nome di un modulo (o, risalendo, un builtin), il membro di
un'istanza (materializzato al primo accesso, un metodo legato all'istanza), il membro di una
classe (un metodo non legato per i metodi). Un nome assente SHALL dare gli stessi errori di oggi.

#### Scenario: nome di un modulo importato
- **WHEN** il modulo `modq` dichiara `var int cont := 1` e il programma esegue `? modq.cont`
- **THEN** stampa `1`

#### Scenario: builtin raggiunto tramite un modulo
- **WHEN** il programma esegue `? modq.typecheck`
- **THEN** stampa `<func bool builtin.typecheck(bool on) -- built-in>`

#### Scenario: metodo di una classe
- **WHEN** `class A` dichiara `func int get()` e il programma esegue `? A.get`
- **THEN** stampa il metodo non legato `<unbound methf int <modulo>.A.get() -- pcode>`

#### Scenario: nome assente in un'istanza
- **WHEN** di un'istanza di una classe senza `k` si legge `c.k`
- **THEN** l'esecuzione fallisce con `name 'k' not found in istance of class <modulo>.C`

