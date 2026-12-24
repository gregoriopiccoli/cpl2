## ADDED Requirements

### Requirement: Print definisce il testo di un'istanza

Se la classe, o una sua base, definisce `Print`, il suo risultato SHALL essere il testo dell'istanza per `?`, `??`, `Str`, le chiavi dei dict, i
messaggi scritti dal programma e la stampa di un contenitore che la contiene. Senza, il testo SHALL restare `<instance of <modulo>.<Classe>>`.

#### Scenario: da sola e in un array
- **WHEN** `punto` ha `func str Print() pure` che restituisce `"punto 1"` e si esegue `? p, " ", [p]`
- **THEN** stampa `punto 1 [punto 1]`

#### Scenario: messaggi dell'interprete
- **WHEN** con `-c` si assegna `p` a una variabile `int`
- **THEN** il messaggio contiene `<instance of m.punto>`

### Requirement: La forma di Print si controlla alla chiusura della classe

`Print` SHALL essere una func senza parametri, non generica e `pure`; altrimenti la dichiarazione della classe fallisce. Un risultato che non e' una
`str` SHALL essere l'errore `Print: the result is not a str`.

#### Scenario: non pura
- **WHEN** la classe `C` del modulo `m` dichiara `func str Print()` senza `pure`
- **THEN** l'errore e' `class m.C: Print must be pure`

#### Scenario: un parametro
- **WHEN** `C` dichiara `func str Print(int n) pure`
- **THEN** l'errore e' `class m.C: Print must be a func with no parameters`

### Requirement: Un'istanza che si sta gia' stampando

Un'istanza raggiunta di nuovo mentre il suo `Print` e' in corso SHALL stamparsi `<instance of <modulo>.<Classe>>`.

#### Scenario: Str(this) dentro Print
- **WHEN** `Print` restituisce `"[" + Str(this) + "]"`
- **THEN** `? p` stampa `[<instance of m.punto>]`
