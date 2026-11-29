## MODIFIED Requirements

### Requirement: Una classe non può dichiarare un nome bloccato da un antenato
La creazione di una classe SHALL fallire se dichiara un membro (attributo o metodo) con un nome
bloccato da una sua classe base, o se eredita da una base un membro con un nome bloccato da
un'altra base. L'errore SHALL essere riportato come ogni errore a runtime (una riga su stderr
con modulo e riga) con il messaggio `class <classe>: name '<nome>' is blocked by class
<antenato> (module name used in its methods)` e interrompere l'esecuzione.

#### Scenario: la derivata riusa un nome di modulo della base
- **WHEN** `B` blocca `limite` e `class D(B)` dichiara `var int limite := 99`
- **THEN** su stderr compare `<modulo>:<riga>: class <modulo>.D: name 'limite' is blocked by class <modulo>.B (module name used in its methods)` e l'esecuzione termina con codice 1

#### Scenario: la derivata ridefinisce come metodo un nome bloccato
- **WHEN** `B` blocca `aiuto` e `class D(B)` dichiara `func int aiuto()`
- **THEN** la creazione di `D` fallisce con lo stesso messaggio per `aiuto`

#### Scenario: membro ereditato da un'altra base
- **WHEN** `B1` blocca `x`, `B2` ha un membro `x` e il programma dichiara `class D(B1, B2)`
- **THEN** la creazione di `D` fallisce indicando che `x` è bloccato da `B1`

### Requirement: Una classe non può usare come nome di modulo un membro di un antenato
La creazione di una classe SHALL fallire se blocca un nome che è un membro ereditato da una
classe base. L'errore SHALL essere riportato come ogni errore a runtime (una riga su stderr con
modulo e riga) con il messaggio `class <classe>: name '<nome>' is a module name used in its
methods and a member of base class <antenato>` e interrompere l'esecuzione.

#### Scenario: la base ha un membro con il nome di modulo usato dalla derivata
- **WHEN** il modulo dichiara `var int soglia`, `class B` dichiara `var int soglia` e un metodo di `class D(B)` legge `soglia`
- **THEN** su stderr compare `<modulo>:<riga>: class <modulo>.D: name 'soglia' is a module name used in its methods and a member of base class <modulo>.B` e l'esecuzione termina con codice 1
