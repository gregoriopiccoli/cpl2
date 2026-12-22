## ADDED Requirements

### Requirement: I moduli importati come interfaccia
`verify` SHALL leggere il `.pcd` di ogni modulo importato (non nativo), trovato come lo trova
l'interprete e anche transitivamente, e SHALL usarne le dichiarazioni (funzioni con i contratti,
classi, tipi delle variabili, costanti portabili, alias, enum) senza verificarne il codice e senza
riportarne gli obblighi.

#### Scenario: un modulo importato non si verifica
- **WHEN** il modulo `q` contiene una func con un `assert` falso e il programma esegue solo `import q`
- **THEN** il rapporto del programma non contiene obblighi delle righe di `q`

### Requirement: Le chiamate a funzioni di altri moduli
Una chiamata `q.f(args)`, o di una funzione presa con `from q import f`, con `f` una func o proc del
modulo `q` letto, SHALL essere risolta come una chiamata a una funzione del modulo: l'obbligo `pre of
q.f` sulla riga della chiamata, `type of` sugli argomenti, i `post` come ipotesi dopo la chiamata.

#### Scenario: un pre violato in un altro modulo
- **WHEN** il modulo `q` dichiara `func int! dividi(int! a, int! b)` con `pre b <> 0`, e il programma esegue `import q` e `? q.dividi(1, 0)`
- **THEN** il rapporto contiene `pre of q.dividi refuted`

#### Scenario: un post di un altro modulo come ipotesi
- **WHEN** `q` dichiara `func int! doppio(int! x)` con `pre -1000 < x < 1000` e `post result = 2 * x`, e il programma esegue `assert q.doppio(3) = 6`
- **THEN** con `--all` l'obbligo `assert` è `proved`

### Requirement: L'obbligo import q
Ogni `import` di un modulo non nativo SHALL dare l'obbligo `import q`: `proved` quando il `.pcd` del
modulo si è letto senza errori, `refuted` quando il `.pcd` ha errori di compilazione o quando non ci
sono né il `.pcd` né il `.cpl`, altrimenti `not proved`.

#### Scenario: un modulo che non c'è
- **WHEN** il programma esegue `import nonce` e nella sua directory non ci sono `nonce.pcd` né `nonce.cpl`
- **THEN** il rapporto contiene `import nonce refuted`

### Requirement: L'obbligo name x of q
Un nome di un modulo letto, usato con `q.x`, `q.x := v` o `from q import x`, SHALL dare l'obbligo `name
x of q`, deciso senza solver: il modulo dichiara `x`, non `local`, e per una scrittura non costante né
dichiarato da `func`, `proc`, `class`, `type`, `enum`, `import`.

#### Scenario: un nome che il modulo non dichiara
- **WHEN** il modulo `mq` dichiara solo `var int y := 1` e il programma esegue `from mq import z`
- **THEN** il rapporto contiene `name z of mq refuted`, e l'interprete si ferma con `from mq: name 'z' not found`

#### Scenario: una costante di un altro modulo assegnata
- **WHEN** il modulo `mq` dichiara `const int k := 1` e il programma esegue `import mq` e `mq.k := 2`
- **THEN** il rapporto contiene `name k of mq refuted`

### Requirement: I tipi di altri moduli
Alias, enum e classi di un modulo letto SHALL essere modellati in `type of x`, `is`, `switch type`, nei
parametri e come basi e interfacce, come quelli del modulo; una classe con una base di un modulo letto
SHALL avere l'obbligo `class C` deciso come per una base del modulo.

#### Scenario: una classe di un altro modulo come tipo
- **WHEN** il modulo `q` dichiara `class punto` e il programma ha `proc p(any x)` con `var q.punto v := x`
- **THEN** il rapporto contiene `type of v refuted` con un controesempio che non è un `punto`
