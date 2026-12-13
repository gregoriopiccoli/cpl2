# Spec Delta

## ADDED Requirements

### Requirement: Costanti di classe
`const <tipo> <nome> := <valore>, ...` nel corpo di una classe, fuori dai metodi, SHALL dichiarare
ogni nome come una costante della classe, con il valore calcolato una volta alla costruzione della
classe e letto uguale dalla classe, dalle istanze e dai metodi. Valgono le regole di `const`
(adattamento, `--typecheck`, `local` in coda); l'espressione vede i nomi del modulo, le costanti
precedenti e i parametri di tipo.

#### Scenario: lettura dalla classe, dall'istanza e da un metodo
- **WHEN** un programma dichiara `class C` con `const int MAX := 100` e un metodo `func int doppio()` che restituisce `2 * MAX`, e stampa `C.MAX`, `C().MAX` e `C().doppio()`
- **THEN** stampa `100`, `100` e `200`

#### Scenario: nomi del modulo e costanti precedenti
- **WHEN** un programma dichiara `const int BASE := 10` e poi `class C` con `const int MIN := BASE + 1, MAX := MIN * 2`, e stampa `C.MAX`
- **THEN** stampa `22`

#### Scenario: classe generica
- **WHEN** un programma dichiara `class [T] G` con `const any tipo := T` e stampa `G[int].tipo` e `G[str]().tipo`
- **THEN** stampa `int` e `str`

#### Scenario: const in un metodo resta locale al metodo
- **WHEN** un metodo di una classe dichiara `const int k := 1` e restituisce `k`
- **THEN** il programma compila e la chiamata restituisce `1`

#### Scenario: costante di classe local
- **WHEN** una classe dichiara `const int k := 7 local` e un suo metodo restituisce `k`, e il programma chiama il metodo e poi legge `C().k`
- **THEN** il metodo restituisce `7` e la lettura è l'errore a runtime `k is local to class <m>.C`

### Requirement: Il valore di una costante di classe si dà solo nella dichiarazione
Una costante di classe SHALL ricevere il valore solo nella sua dichiarazione: senza valore il
compilatore SHALL segnalare `constant '<nome>' needs a value`, e un'assegnazione con il nome nudo
in un metodo, `Init` compreso, SHALL essere l'errore di compilazione `'<nome>' is a constant and
cannot be assigned`; entrambi contati nel codice d'uscita.

#### Scenario: costante di classe senza valore
- **WHEN** si compila `class C`, `const int k`, `end`
- **THEN** il compilatore segnala `constant 'k' needs a value` e il codice d'uscita è 1

#### Scenario: assegnazione in Init
- **WHEN** si compila una classe con `const int MAX := 100` e `proc Init()` che esegue `MAX := 5`
- **THEN** il compilatore segnala `'MAX' is a constant and cannot be assigned` alla posizione di `MAX` e il codice d'uscita è 1

### Requirement: Le scritture di una costante di classe sono rifiutate a runtime
Un'assegnazione qualificata a una costante di classe (`c.k := v` su un'istanza, `C.k := v` sulla
classe, `this.k := v` in un metodo) SHALL essere l'errore a runtime `<nome>: a constant cannot be
assigned`, anche su un'istanza di una classe derivata.

#### Scenario: scrittura su un'istanza
- **WHEN** un programma esegue `c.MAX := 1` con `c` istanza di una classe con `const int MAX := 100`
- **THEN** l'esecuzione si ferma con `MAX: a constant cannot be assigned`

#### Scenario: scrittura sulla classe
- **WHEN** un programma esegue `C.MAX := 1`
- **THEN** l'esecuzione si ferma con `MAX: a constant cannot be assigned`

#### Scenario: scrittura su un'istanza derivata
- **WHEN** `D` deriva da `C`, che dichiara `const int MAX := 100`, e un programma esegue `D().MAX := 1`
- **THEN** l'esecuzione si ferma con `MAX: a constant cannot be assigned`

### Requirement: Ereditarietà di una costante di classe
Una costante di classe SHALL essere ereditata dalle classi derivate con il suo valore e come
costante; una classe derivata che dichiara un membro con lo stesso nome SHALL essere l'errore della
ridefinizione di un attributo, alla fine del corpo della classe.

#### Scenario: costante ereditata
- **WHEN** `D` deriva da `C`, che dichiara `const int MAX := 100`, e un programma stampa `D.MAX` e `D().MAX`
- **THEN** stampa `100` e `100`

#### Scenario: ridefinizione nella derivata
- **WHEN** `D` deriva da `C`, che dichiara `const int MAX := 100`, e `D` dichiara `const int MAX := 200`
- **THEN** la costruzione di `D` si ferma con `class <m>.D: attribute 'MAX' already defined in base class <m>.C`

### Requirement: Niente costanti di classe in un with
Una dichiarazione `const` dentro un `with` di un corpo di classe SHALL essere l'errore di
compilazione `a class constant cannot be inside a with`, contato nel codice d'uscita.

#### Scenario: costante in uno stato
- **WHEN** si compila una classe con `with ok Aperto`, `const int k := 1`, `end`
- **THEN** il compilatore segnala `a class constant cannot be inside a with` e il codice d'uscita è 1

## REMOVED Requirements

### Requirement: Niente costanti nel corpo di una classe
**Reason**: Sostituito dal requisito "Costanti di classe": una dichiarazione `const` nel corpo di
una classe è ora una costante della classe.
**Migration**: Nessuna: l'errore spariva solo da sorgenti che non compilavano; `const` dentro il
corpo di un metodo resta ammesso come prima.
