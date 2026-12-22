## ADDED Requirements

### Requirement: Gli argomenti si abbinano come nell'interprete
Per una chiamata con argomenti per nome, referenze `@v` o variadici a una func o proc del modulo, a un
metodo risolto o a un built-in, `verify` SHALL abbinare argomenti e parametri come l'interprete:
posizionali dal primo parametro, nomi al loro parametro, avanzi ai variadici, gli altri al default
letterale, a un valore qualunque del tipo (default calcolato) o a `nil`.

#### Scenario: un argomento per nome
- **WHEN** una proc ha `proc p(int! a, int! b := 2)` con `pre b > a`, e una proc esegue `p(5, b:=1)`
- **THEN** il rapporto contiene `pre of p refuted`

#### Scenario: un default letterale
- **WHEN** la stessa proc esegue `p(1)`
- **THEN** con `--all` l'obbligo `pre of p` è `proved`

### Requirement: Gli errori di abbinamento sono certi
Un errore di abbinamento (nome che non c'è, passato due volte, troppi argomenti, referenza mancante o
di troppo, tipi di referenza diversi, variadico per nome) SHALL dare l'obbligo `arguments of f`
`refuted`, deciso senza solver, con la riga `  error: <messaggio dell'interprete>` al posto del
controesempio.

#### Scenario: un nome che non c'è
- **WHEN** una proc esegue `p(1, c:=3)` con `p` dichiarata `proc p(int a, int b := 2)`
- **THEN** il rapporto contiene `arguments of p refuted` seguito da `  error: parameter 'c' not found calling p`

#### Scenario: troppi argomenti
- **WHEN** una proc esegue `p(1, 2, 3)`
- **THEN** il rapporto contiene `arguments of p refuted` seguito da `  error: too many parameters calling p`

#### Scenario: una referenza di tipo diverso
- **WHEN** una proc ha `var float ff := 1.0` ed esegue `r(@ff)` con `proc r(int@ v)`
- **THEN** il rapporto contiene `arguments of r refuted` seguito da `  error: parameter 'v' is int@, @ff is float calling r`

### Requirement: Le chiamate con referenze sono risolte
Una chiamata a una func o proc del modulo con parametri `@` legati a variabili del chiamante SHALL essere
risolta: nella testa il parametro vale la variabile, dopo la chiamata la variabile è un valore
qualunque del suo tipo, e nei `post` assunti il parametro nomina il nuovo valore e `old` quello salvato.

#### Scenario: scambia
- **WHEN** una proc dichiara `proc scambia(int@ a, int@ b)` con `post a = old.b and b = old.a`, e una proc esegue `var int x := 1, y := 2`, `scambia(@x, @y)` e `assert x = 2 and y = 1`
- **THEN** con `--all` l'obbligo `assert` è `proved`

### Requirement: Le chiamate con variadici sono risolte
Un parametro `T a ...` SHALL ricevere gli avanzi posizionali come un array di lunghezza nota, e `T d*` i
nomi sconosciuti come un dict con quelle chiavi.

#### Scenario: la lunghezza di un variadico
- **WHEN** una func `func int! conta(int a ...)` con `post result = a.Len` esegue `result := a.Len`, e una proc esegue `assert conta(1, 2, 3) = 3`
- **THEN** con `--all` l'obbligo `assert` è `proved`
