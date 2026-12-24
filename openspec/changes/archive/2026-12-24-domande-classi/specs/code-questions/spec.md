## MODIFIED Requirements

### Requirement: La domanda =?

`=? "<frase>"` SHALL essere ammesso come prima istruzione del corpo di una func, di una proc, di un metodo o di un blocco `begin`, prima di
`pre` e `post`, e come prima riga del corpo di una classe; righe vuote e commenti prima SHALL essere ammessi. A runtime SHALL non avere effetto.

#### Scenario: in testa a una func
- **WHEN** `func int doppio(int n)` ha nel corpo `=? "il doppio di n"`, poi `pre n > 0` e `result := n * 2`
- **THEN** si compila e `doppio(4)` vale `8`

#### Scenario: in un blocco
- **WHEN** un blocco `begin` comincia con `=? "ordina a"`
- **THEN** si compila senza errori

### Requirement: Posizione sbagliata

Un `=?` in ogni altra posizione, o un secondo nello stesso corpo, SHALL essere l'errore di compilazione `'=?' must be the first statement of a
func, proc, method, class or begin block`.

#### Scenario: dopo un'istruzione
- **WHEN** nel corpo di una func `=?` viene dopo `result := 0`
- **THEN** la compilazione fallisce con quel messaggio

#### Scenario: al livello del modulo
- **WHEN** `=?` sta fuori da ogni corpo
- **THEN** la compilazione fallisce con quel messaggio

#### Scenario: dopo un attributo
- **WHEN** nel corpo di una classe `=?` viene dopo `var int x`
- **THEN** la compilazione fallisce con quel messaggio

## ADDED Requirements

### Requirement: La domanda di una classe

`=?` in testa al corpo di una classe, anche generica, SHALL riguardare l'intera classe, con lo stesso esito e la stessa impronta scritta delle altre
domande. I metodi SHALL poter avere anche le loro. `verify` SHALL elencarla come le altre.

#### Scenario: classe e metodo con una domanda
- **WHEN** una classe comincia con `=? "una pila"` e il suo metodo `Push` con `=? "aggiunge in cima"`
- **THEN** si compila, la classe si usa come prima e `verify` elenca due domande `open`

### Requirement: L'impronta di una classe

L'impronta di una classe SHALL comprendere la frase, la testata, gli attributi, gli stati, gli invarianti, i metodi, le classi base dello stesso
modulo e le dichiarazioni del modulo nominate. Un metodo o una base con un suo `=?` SHALL contare senza i corpi. Commenti, spazi, leggi e
test SHALL non cambiarla.

#### Scenario: metodo cambiato
- **WHEN** cambia il corpo di un metodo senza domanda
- **THEN** l'impronta calcolata della classe cambia

#### Scenario: metodo con una sua domanda
- **WHEN** cambia solo il corpo di un metodo che ha un suo `=?`
- **THEN** cambia l'impronta del metodo e non quella della classe

#### Scenario: classe base cambiata
- **WHEN** cambia un metodo della classe base, dichiarata nello stesso modulo e senza domande
- **THEN** l'impronta calcolata della classe derivata cambia

### Requirement: Una classe da scrivere

`-? "<frase>"` SHALL essere ammesso come unica riga del corpo di una classe. Dichiararla SHALL non avere altri effetti; costruirne un'istanza SHALL essere
l'errore `program not implemented: ToDo <frase>`. Accanto ad altri membri SHALL essere l'errore di compilazione `'-?' must be the only statement
of a class body`.

#### Scenario: classe dichiarata e non usata
- **WHEN** il programma dichiara una classe con il solo `-? "una pila"` e poi esegue `? 1`
- **THEN** l'output e' `1`

#### Scenario: istanza
- **WHEN** lo stesso programma costruisce un'istanza della classe
- **THEN** si ferma con `program not implemented: ToDo una pila`

#### Scenario: accanto a un attributo
- **WHEN** il corpo contiene `var int x` e `-? "una pila"`
- **THEN** la compilazione fallisce con quel messaggio
