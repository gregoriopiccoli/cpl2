# inherited-contracts Specification

## Purpose
I `post` che un metodo ridefinito deve mantenere da quelli delle basi e delle interfacce: quali si ereditano, quando e con quali valori si controllano, il messaggio di errore.

## Requirements

### Requirement: Una ridefinizione mantiene i post della base
Un metodo che ne ridefinisce un altro SHALL rispettare, oltre ai suoi, i `post` promessi dalle basi e dalle interfacce della sua classe. Si SHALL controllare a ogni uscita normale, dopo i suoi `post` e prima degli invarianti, quando si controllano i contratti, comunque il metodo sia chiamato. Un `post` falso SHALL fermare la chiamata sulla riga del `post` con `<m>.<D>.<metodo> does not keep the post of <m>.<C>.<metodo>`, seguito da `: <msg>` se il `post` ha un messaggio.

#### Scenario: una commissione
- **WHEN** `Conto.Preleva(int! amount)` ha `post saldo = old.saldo - amount` e `ConCommissione` lo ridefinisce togliendo `amount + 1`
- **THEN** `ConCommissione().Preleva(10)` fallisce con `m.ConCommissione.Preleva does not keep the post of m.Conto.Preleva`

#### Scenario: un'interfaccia
- **WHEN** `class C2(Fermo) <Crescente>` ha il metodo `g` dalla base `Fermo`, che non rispetta il `post` di `Crescente.g`
- **THEN** `C2().g(1)` fallisce, mentre `Fermo().g(1)` no

### Requirement: I valori di un post ereditato
Un `post` ereditato SHALL leggere i parametri con i valori passati da chi chiama, anche se la ridefinizione li assegna; un parametro `@` SHALL nominare la variabile di chi chiama con il valore finale; `old.x` SHALL essere il valore all'ingresso e `result` il risultato della ridefinizione.

#### Scenario: parametro assegnato
- **WHEN** `ConCommissione.Preleva` esegue `amount := amount + 1` e poi `inherited(amount)`
- **THEN** il `post` di `Conto` si controlla con l'importo passato, ed e' falso

### Requirement: Il post ereditato vale se valeva il pre della base
Un `post` ereditato SHALL essere controllato solo se all'ingresso valevano i `pre` del metodo che lo dichiara, e lo stato in cui e' dichiarato. Un `pre` che non si puo' valutare SHALL contare come falso, senza errore. Il `pre` della base SHALL NOT fermare la chiamata.

#### Scenario: la ridefinizione accetta di piu'
- **WHEN** `Conto.Preleva` ha `pre amount > 0` e `Largo.Preleva` non fa niente per un importo negativo
- **THEN** `Largo().Preleva(-10)` termina senza errori

### Requirement: Che cosa si eredita
SHALL essere ereditati i `post` di ogni classe che non e' `not liskov`, anche per i metodi che non ridefinisce, a ogni livello sotto. SHALL NOT esserlo: i `post` che nominano una variabile del corpo o un parametro non `@` che il corpo assegna; quelli di `Init`, `Done` e dei metodi generici; quelli di una classe `not liskov`, che passa pero' quelli ricevuti.

#### Scenario: classe aperta in mezzo
- **WHEN** `Semi(Conto) not liskov` e `Fine(Semi)` ridefiniscono `Meta`
- **THEN** `Fine().Meta` deve rispettare il `post` di `Conto.Meta` ma non quello di `Semi.Meta`

#### Scenario: due basi
- **WHEN** `class Due(Crescente, Pari)` ridefinisce `g`
- **THEN** `Due().g` deve rispettare i `post` di entrambe

### Requirement: Contratti ereditati e p-code di prima
Un metodo compilato senza il segno `POSTS` SHALL NOT promettere niente, e una classe senza `LISKOV` SHALL NOT essere controllata: i programmi gia' compilati girano come prima. Le chiamate di metodi senza post da mantenere SHALL NOT costare di piu'.

#### Scenario: programma gia' compilato
- **WHEN** si esegue un `.pcd` scritto prima di questa change in cui una ridefinizione viola il `post` della base
- **THEN** il programma gira come prima

### Requirement: I post di un metodo promesso
I `post` di un metodo dichiarato `liskov` in una classe `not liskov` SHALL essere ereditati come quelli di una classe normale; quelli degli altri metodi della classe no.

#### Scenario: uno promesso e uno no
- **WHEN** `class A not liskov` ha `proc p() liskov` con `post n = 1` e `proc q()` con `post n = 2`, e `class B(A)` li ridefinisce tutti e due con `n := 0`
- **THEN** con `-c` `B().p()` fallisce con `m.B.p does not keep the post of m.A.p`, e `B().q()` riesce
