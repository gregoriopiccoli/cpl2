# Spec Delta

## MODIFIED Requirements

### Requirement: Init e' il costruttore

Quando una classe ha un metodo `Init`, la chiamata della classe `C(<argomenti>)` SHALL creare
l'istanza, chiamare `Init` su di essa con gli argomenti dati, con le regole dei parametri di un
metodo (default, `nil` per i mancanti, check di tipo con `--typecheck`, promozione int -> float),
e SHALL avere come valore l'istanza. Il valore restituito da `Init` non conta.

#### Scenario: costruttore con un argomento
- **WHEN** `class C` ha `var int n` e `proc Init(int x)` che esegue `n := x`, e il programma esegue `var any c := C(5)` e `? c.n`
- **THEN** stampa `5`

#### Scenario: parametro con default
- **WHEN** `Init` e' `proc Init(int x := 7)` e il programma esegue `? C().n`
- **THEN** stampa `7`

#### Scenario: errore nel corpo di Init
- **WHEN** il corpo di `Init` esegue una divisione intera per zero alla riga 4 di `m.cpl`
- **THEN** l'esecuzione fallisce con `m:4: integer division by zero`

### Requirement: Senza Init il costruttore non ha parametri

Una classe senza `Init` SHALL continuare a costruire l'istanza con `C()`. Una chiamata con almeno
un argomento, posizionale o per nome, SHALL fallire con `class <C>: without Init the constructor takes no parameters`, senza creare l'istanza. Qui e negli altri messaggi `<C>` e' il nome della classe
qualificato con il modulo, come negli altri errori di classe (`m.C` per la classe `C` di `m.cpl`).

#### Scenario: nessun argomento
- **WHEN** `class C` non ha `Init` e il programma esegue `? C()`
- **THEN** stampa l'istanza, come prima

#### Scenario: argomento senza Init
- **WHEN** `class C` di `m.cpl` non ha `Init` e il programma esegue `C(1)`
- **THEN** l'esecuzione fallisce con `class m.C: without Init the constructor takes no parameters` e il codice d'uscita e' 1

### Requirement: Storeslice scrive un'istanza con l'indice

L'assegnamento `c[<indice>] := <value>` su un'istanza SHALL chiamare
`c.Storeslice(<indice>, <value>)`.

#### Scenario: scrittura
- **WHEN** `class V` ha `proc Storeslice(int i, int x)` che esegue `a[i] := x`, e il programma esegue `v[0] := 5` e poi `? v[0]`
- **THEN** stampa `5`

### Requirement: Un'istanza senza il metodo non si indicizza

Su un'istanza la cui classe non ha `Slice`, `c[i]` SHALL fallire con `class <C>: Slice not defined`; senza `Storeslice`, `c[i] := v` SHALL fallire con `class <C>: Storeslice not defined`.
L'indicizzazione di array, dict e tuple non cambia.

#### Scenario: lettura senza Slice
- **WHEN** `class C` di `m.cpl` non ha `Slice` e il programma esegue `var any c := C()` e `? c[0]`
- **THEN** l'esecuzione fallisce con `class m.C: Slice not defined`

### Requirement: La forma dei metodi speciali si controlla alla chiusura della classe

Alla fine della definizione di una classe, compresi i membri ereditati, un membro di nome `Init`
SHALL essere una proc, un membro `Slice` SHALL essere una func con esattamente un parametro, un
membro `Storeslice` SHALL essere una proc con esattamente due parametri. Altrimenti la definizione
SHALL fallire con un errore a runtime: `class <C>: Init must be a proc`,
`class <C>: Slice must be a func with one parameter`,
`class <C>: Storeslice must be a proc with two parameters`.

#### Scenario: Init come func
- **WHEN** la classe `C` di `m.cpl` dichiara `func int Init()`
- **THEN** la definizione della classe fallisce con `class m.C: Init must be a proc`

#### Scenario: Slice con due parametri
- **WHEN** la classe `C` di `m.cpl` dichiara `func any Slice(int i, int j)`
- **THEN** la definizione della classe fallisce con `class m.C: Slice must be a func with one parameter`

#### Scenario: attributo con il nome di un metodo speciale
- **WHEN** la classe `C` di `m.cpl` dichiara `var int Init`
- **THEN** la definizione della classe fallisce con `class m.C: Init must be a proc`
