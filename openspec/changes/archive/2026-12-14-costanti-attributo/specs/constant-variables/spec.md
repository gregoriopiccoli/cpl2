# Spec Delta

## ADDED Requirements

### Requirement: Attributi costanti
`const <tipo> <nome> := <valore>, ...` nel corpo di una classe, fuori dai metodi, SHALL dichiarare
ogni nome come un attributo dell'istanza il cui inizializzatore è valutato per ogni istanza, come
quello di un attributo `var` (prima di `Init`, nell'ordine del testo, con le stesse visibilità), e
che dopo l'inizializzazione non si può più assegnare. Letto dalla classe SHALL valere `nil`.

#### Scenario: un valore per istanza
- **WHEN** un programma dichiara una func `prossimo()` che restituisce un contatore e lo incrementa, una classe `C` con `const int id := prossimo()`, e stampa `C().id` due volte
- **THEN** stampa `0` e poi `1`

#### Scenario: attributi precedenti e lettura da un metodo
- **WHEN** una classe dichiara `const int id := prossimo()` e `const int doppio := id * 2` e un metodo che restituisce `id + doppio`, e il programma lo chiama sulla seconda istanza creata
- **THEN** la chiamata restituisce `3`

#### Scenario: classe generica
- **WHEN** un programma dichiara `class [T] G` con `const any tipo := T` e stampa `G[int]().tipo` e `G[str]().tipo`
- **THEN** stampa `int` e `str`

#### Scenario: lettura dalla classe
- **WHEN** una classe `C` dichiara `const int id := 1` e il programma stampa `C.id`
- **THEN** stampa `nil`

#### Scenario: const in un metodo resta locale al metodo
- **WHEN** un metodo di una classe dichiara `const int k := 1` e restituisce `k`
- **THEN** il programma compila e la chiamata restituisce `1`

#### Scenario: attributo costante local
- **WHEN** una classe dichiara `const str s := "s" local` e un suo metodo restituisce `s`, e il programma chiama il metodo e poi legge `C().s`
- **THEN** il metodo restituisce `s` e la lettura è l'errore a runtime `s is local to class <m>.C`

#### Scenario: un inizializzatore che fallisce
- **WHEN** una classe dichiara `const int k := 1 div 0` e il programma crea un'istanza
- **THEN** la costruzione si ferma con `integer division by zero` sulla riga della dichiarazione

### Requirement: Il valore di un attributo costante si dà solo nella dichiarazione
Un attributo costante SHALL ricevere il valore solo dal suo inizializzatore: senza valore il
compilatore SHALL segnalare `constant '<nome>' needs a value`, e un'assegnazione con il nome nudo
in un metodo, `Init` compreso, SHALL essere l'errore di compilazione `'<nome>' is a constant and
cannot be assigned`; entrambi contati nel codice d'uscita.

#### Scenario: attributo costante senza valore
- **WHEN** si compila `class C`, `const int k`, `end`
- **THEN** il compilatore segnala `constant 'k' needs a value` e il codice d'uscita è 1

#### Scenario: assegnazione in Init
- **WHEN** si compila una classe con `const int MAX := 100` e `proc Init()` che esegue `MAX := 5`
- **THEN** il compilatore segnala `'MAX' is a constant and cannot be assigned` alla posizione di `MAX` e il codice d'uscita è 1

### Requirement: Le scritture di un attributo costante sono rifiutate a runtime
Un'assegnazione qualificata a un attributo costante (`o.k := v` su un'istanza, `C.k := v` sulla
classe, `this.k := v` in un metodo) SHALL essere l'errore a runtime `<nome>: a constant cannot be
assigned`, anche su un'istanza di una classe derivata.

#### Scenario: scrittura su un'istanza
- **WHEN** un programma esegue `c.id := 1` con `c` istanza di una classe con `const int id := 0`
- **THEN** l'esecuzione si ferma con `id: a constant cannot be assigned`

#### Scenario: scrittura sulla classe
- **WHEN** un programma esegue `C.id := 1`
- **THEN** l'esecuzione si ferma con `id: a constant cannot be assigned`

#### Scenario: scrittura con this
- **WHEN** un metodo di una classe con `const int k := 5` esegue `this.k := 6`
- **THEN** l'esecuzione si ferma con `k: a constant cannot be assigned`

#### Scenario: scrittura su un'istanza derivata
- **WHEN** `D` deriva da `C`, che dichiara `const int id := 0`, e un programma esegue `D().id := 1`
- **THEN** l'esecuzione si ferma con `id: a constant cannot be assigned`

### Requirement: Ereditarietà di un attributo costante
Un attributo costante SHALL essere ereditato dalle classi derivate come attributo costante, con il
suo inizializzatore eseguito per le istanze della derivata prima di quelli della derivata; una
classe derivata che dichiara un membro con lo stesso nome SHALL essere l'errore della
ridefinizione di un attributo, alla fine del corpo della classe.

#### Scenario: attributo ereditato
- **WHEN** `D` deriva da `C`, che dichiara `const int id := 7`, e `D` dichiara `const int altro := id + 1000`, e un programma stampa `D().id` e `D().altro`
- **THEN** stampa `7` e `1007`

#### Scenario: ridefinizione nella derivata
- **WHEN** `D` deriva da `C`, che dichiara `const int MAX := 100`, e `D` dichiara `const int MAX := 200`
- **THEN** la costruzione di `D` si ferma con `class <m>.D: attribute 'MAX' already defined in base class <m>.C`

### Requirement: Niente attributi costanti in un with
Una dichiarazione `const` dentro un `with` di un corpo di classe SHALL essere l'errore di
compilazione `a constant attribute cannot be inside a with`, contato nel codice d'uscita.

#### Scenario: attributo costante in uno stato
- **WHEN** si compila una classe con `with ok Aperto`, `const int k := 1`, `end`
- **THEN** il compilatore segnala `a constant attribute cannot be inside a with` e il codice d'uscita è 1

## REMOVED Requirements

### Requirement: Costanti di classe
**Reason**: Sostituito da "Attributi costanti": l'inizializzatore gira per ogni istanza come per
`var`, non una volta per la classe.
**Migration**: Un valore uguale per tutte le istanze si ottiene con un inizializzatore costante
(`const int MAX := 100`); un valore da leggere dalla classe va in una `const` del modulo.

### Requirement: Il valore di una costante di classe si dà solo nella dichiarazione
**Reason**: Sostituito da "Il valore di un attributo costante si dà solo nella dichiarazione".
**Migration**: Nessuna: le regole sono le stesse.

### Requirement: Le scritture di una costante di classe sono rifiutate a runtime
**Reason**: Sostituito da "Le scritture di un attributo costante sono rifiutate a runtime".
**Migration**: Nessuna: le regole sono le stesse.

### Requirement: Ereditarietà di una costante di classe
**Reason**: Sostituito da "Ereditarietà di un attributo costante".
**Migration**: Nessuna: un attributo costante si eredita come prima e non si ridefinisce.

### Requirement: Niente costanti di classe in un with
**Reason**: Sostituito da "Niente attributi costanti in un with", con il messaggio
`a constant attribute cannot be inside a with`.
**Migration**: Nessuna.
