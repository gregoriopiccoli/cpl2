# Spec Delta

## MODIFIED Requirements

### Requirement: Dichiarazione const
`const <tipo> <nome> := <valore>, ...` SHALL dichiarare ogni nome della lista come una variabile
del tipo dato, inizializzata con il suo valore, e da quel momento costante. Valgono le regole di
`var`: adattamento, controllo di tipo con `--typecheck`, `name already in context`, `local` in coda.

#### Scenario: dichiarazione e lettura
- **WHEN** un programma esegue `const int k := 10, j := k + 1` e `? k, j`
- **THEN** stampa `1011`

#### Scenario: promozione come var
- **WHEN** un programma esegue `const float f := 1` e `? f`
- **THEN** stampa `1.0`

#### Scenario: in una proc
- **WHEN** una proc dichiara `const str s := "a"` e stampa `s`, e il programma la chiama due volte
- **THEN** stampa `a` due volte senza errori

#### Scenario: const in coda
- **WHEN** un programma esegue `var int k := 10, j := k + 1 const` e `? k, j`
- **THEN** stampa `1011`

## ADDED Requirements

### Requirement: const in coda a var
`var <tipo> <lista> const` SHALL essere equivalente a `const <tipo> <lista>` in ogni contesto
(modulo, funzione, blocco, ciclo, corpo di una classe), con le stesse regole e gli stessi messaggi
di errore, e SHALL produrre lo stesso p-code. `const` in coda SHALL potersi combinare con `local`
in qualunque ordine.

#### Scenario: stesso p-code
- **WHEN** si compilano due sorgenti che differiscono solo per `const int a := 1, b := a + 1` al posto di `var int a := 1, b := a + 1 const`
- **THEN** i due `.pcd` sono identici

#### Scenario: stesso p-code in un blocco e in una funzione
- **WHEN** si compilano due sorgenti con una proc che contiene un `for` il cui corpo dichiara rispettivamente `const int d := i * 2` e `var int d := i * 2 const`
- **THEN** i due `.pcd` sono identici

#### Scenario: assegnazione dopo la dichiarazione
- **WHEN** si compila `var int k := 1 const` seguito da `k := 2`
- **THEN** il compilatore segnala `'k' is a constant and cannot be assigned` alla posizione di `k` nella seconda riga e il codice d'uscita è 1

#### Scenario: costante senza valore
- **WHEN** si compila `var int a := 1, b const`
- **THEN** il compilatore segnala `constant 'b' needs a value` alla posizione di `b` e il codice d'uscita è 1

#### Scenario: assegnazione nella stessa lista
- **WHEN** si compila `var int a := 1, b := (a := 2) const`
- **THEN** il compilatore segnala `'a' is a constant and cannot be assigned` alla posizione della seconda `a` e il codice d'uscita è 1, come per `const int a := 1, b := (a := 2)`

#### Scenario: attributo costante
- **WHEN** una classe `C` dichiara `var int id := prossimo() const` e un programma esegue `c.id := 1` su una sua istanza in un `try`
- **THEN** il `catch` riceve `id: a constant cannot be assigned`, e il `.pcd` è identico a quello con `const int id := prossimo()`

#### Scenario: con local, nei due ordini
- **WHEN** il modulo `m` dichiara `var int a := 1 const local` e `var int b := 2 local const`, e un programma esegue `import m` e legge `m.a` in un `try`
- **THEN** il `catch` riceve `a is local to module m`, e un'assegnazione `a := 3` nel modulo `m` è l'errore di compilazione `'a' is a constant and cannot be assigned`

### Requirement: Un modificatore di var non si ripete
In una dichiarazione `var`/`const`, `const` presente due volte (davanti e in coda, o due volte in
coda) SHALL essere l'errore di compilazione contato `'const' is repeated`; `local` presente due
volte SHALL essere `'local' is repeated`.

#### Scenario: const davanti e in coda
- **WHEN** si compila `const int k := 1 const`
- **THEN** il compilatore segnala `'const' is repeated` alla posizione del secondo `const` e il codice d'uscita è 1

#### Scenario: local ripetuto
- **WHEN** si compila `var int k := 1 local const local`
- **THEN** il compilatore segnala `'local' is repeated` alla posizione del secondo `local` e il codice d'uscita è 1

## REMOVED Requirements

### Requirement: La forma var ... const non esiste più
**Reason**: Serve la compatibilità con i sorgenti di `cpl`, che dichiarano le costanti con `const`
in coda. La forma torna, equivalente a `const` davanti (requisito "const in coda a var").
**Migration**: Nessuna: nessun sorgente che compilava cambia significato; `var int k := 10 const`,
prima un errore di sintassi, ora dichiara una costante.
