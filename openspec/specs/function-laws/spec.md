# function-laws Specification

## Purpose
Permette di dichiarare le leggi di una funzione o di una classe del modulo: proprieta' con nome e
parametri tipati che ogni implementazione deve rispettare, usate dai test e, in futuro, da `verify`.

## Requirements

### Requirement: Dichiarazione di una legge
Il compilatore SHALL accettare a livello di modulo `law <soggetto>.<nome>(<parametri>)
<espressione>`, con i parametri scritti come quelli di una func (tipo e nome, senza `@`, `...`,
`*` e senza default). `law` SHALL essere una parola riservata. Una legge dichiarata non SHALL
eseguire niente quando il modulo gira: si esegue solo nei test.

#### Scenario: legge a una riga
- **WHEN** si compila un modulo con `func float distance(point x, point y) pure abstract` e `law distance.simmetria(point x, point y) distance(x, y) = distance(y, x)`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: la legge non gira nell'esecuzione normale
- **WHEN** viene eseguito un modulo con `func int f(int a) pure`, `result := a`, `end`, `law f.falsa(int a) f(a) <> a` e `? 1`
- **THEN** viene stampato `1` e il programma termina con codice 0

#### Scenario: law e' riservata
- **WHEN** si compila `var int law := 1`
- **THEN** la compilazione fallisce con un errore di sintassi

### Requirement: Il soggetto e' del modulo
Il soggetto SHALL essere una func, una proc o una classe dichiarata dal modulo che contiene la
legge, prima o dopo la legge. Un soggetto qualificato con un modulo, o un nome che il modulo non
dichiara come func, proc o classe, SHALL essere l'errore di compilazione `law <soggetto>.<nome>:
'<soggetto>' is not a func, proc or class of this module`.

#### Scenario: soggetto dichiarato dopo la legge
- **WHEN** si compila `law somma.commutativa(int a, int b) somma(a, b) = somma(b, a)` seguito da `func int somma(int a, int b) pure`, `result := a + b`, `end`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: soggetto di un altro modulo
- **WHEN** si compila `import geo` seguito da `law geo.distance.simmetria(int a) true`
- **THEN** la compilazione fallisce e il codice di uscita conta l'errore

#### Scenario: soggetto che non e' una funzione o una classe
- **WHEN** si compila `var int k := 1` seguito da `law k.positivo() k > 0`
- **THEN** la compilazione fallisce con `law k.positivo: 'k' is not a func, proc or class of this module`

### Requirement: Nomi delle leggi
Il nome completo di una legge SHALL essere `<soggetto>.<nome>`. Due leggi con lo stesso nome
completo nello stesso modulo SHALL essere l'errore di compilazione `law <soggetto>.<nome> is
already declared`. Il nome completo SHALL comparire nei messaggi dei test.

#### Scenario: legge ripetuta
- **WHEN** si compila un modulo con la func `f` e due volte `law f.p(int a) true`
- **THEN** la compilazione fallisce con `law f.p is already declared`

### Requirement: Il soggetto dentro la legge e' l'implementazione
Dentro una legge il nome del soggetto SHALL indicare l'implementazione sotto esame: per una func o
proc la funzione testata, per una classe la classe testata. Gli altri nomi SHALL essere quelli del
modulo, come in una funzione pura.

#### Scenario: la legge chiama l'implementazione
- **WHEN** `euclidea` implementa `distance`, una legge di `distance` chiama `distance(x, y)` e un test esegue le leggi su `euclidea`
- **THEN** la chiamata dentro la legge esegue `euclidea`

#### Scenario: la classe dentro la legge
- **WHEN** `ListaPila` dichiara `<Pila>`, la legge con corpo `law Pila.vuota()`, `var Pila p := Pila()`, `post p.Empty()`, `end` e un test esegue le leggi su `ListaPila`
- **THEN** `Pila()` dentro la legge costruisce un'istanza di `ListaPila`

#### Scenario: costruire nella forma a una riga
- **WHEN** `ListaPila` ha un attributo con inizializzatore e la legge e' `law Pila.vuota() Pila().Empty()`
- **THEN** la legge fallisce con `ListaPila is not pure`, perche' la costruzione con inizializzatori non e' pura

### Requirement: La forma a una riga e' pura
L'espressione di una legge a una riga SHALL essere un contesto puro: valgono le regole del corpo di
una funzione pura (niente letture di variabili del modulo, niente assegnazioni a nomi non locali,
niente `?`), e ogni chiamata SHALL fallire con `<f> is not pure` se il chiamato non e' puro.
Un'espressione che non vale un bool SHALL far fallire la legge con `the condition is not a bool`.

#### Scenario: variabile del modulo in una legge
- **WHEN** si compila `var int k := 1`, la func `f` e `law f.p(int a) f(a) > k`
- **THEN** la compilazione fallisce con `'k' is a module variable: a pure func cannot read it`

### Requirement: La forma con corpo
Una legge SHALL potersi scrivere anche con un corpo: la riga `law <soggetto>.<nome>(<parametri>)`,
istruzioni, uno o piu' `post` in fondo, `end`. Il corpo SHALL poter modificare i parametri e
dichiarare variabili; le condizioni dei `post` SHALL essere contesti puri. La legge SHALL valere
quando il corpo arriva in fondo e ogni `post` e' vero.

#### Scenario: legge con corpo
- **WHEN** si compila `law Pila.push_top(Pila p, int v)`, `p.Push(v)`, `post p.Top() = v`, `end` in un modulo che dichiara `Pila`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: una legge con corpo senza post
- **WHEN** si compila `law Pila.solo(Pila p)`, `p.Push(1)`, `end`
- **THEN** la compilazione fallisce con `law Pila.solo needs at least one post`

### Requirement: verify usa le leggi a una riga
Una legge a una riga di una func pura o di un'astratta pura del modulo, con risultato del soggetto
`int`/`bool` e parametri `int`, `bool`, `any` o classi del modulo, SHALL essere usata da `verify` come
ipotesi (`contract-verifier`); le altre leggi (con il corpo, di classi, di soggetti non puri) SHALL
restare solo test, senza effetto su `verify`.

#### Scenario: una legge con il corpo
- **WHEN** l'astratta `distanza` ha solo una legge con il corpo che dice la simmetria
- **THEN** `verify` lascia `not proved` l'`assert d(x, y) = d(y, x)`

### Requirement: Le leggi di una funzione generica
`law [T] f.nome(<parametri>)` SHALL dichiarare una legge della func o proc generica `f` del modulo, nella forma a una riga o con il corpo. I nomi fra quadre SHALL valere come tipi nella legge e corrispondere per posizione ai parametri di `f`. Un numero diverso SHALL essere un errore di compilazione.

#### Scenario: una legge generica
- **WHEN** si compila `func [T] int! compare(T a, T b) pure abstract` e `law [T] compare.opposti(T a, T b) compare(a, b) = -compare(b, a)`
- **THEN** non ci sono errori

#### Scenario: numero sbagliato
- **WHEN** si compila `law [T, U] compare.x(T a, U b) true`
- **THEN** il compilatore segnala che `compare` ha un solo parametro di tipo

#### Scenario: soggetto non generico
- **WHEN** `somma` non e' generica e si compila `law [T] somma.x(T a) true`
- **THEN** il compilatore segnala un errore
