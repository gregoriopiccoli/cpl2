## MODIFIED Requirements

### Requirement: Esecuzione del p-code FOREACH_INIT
L'interprete SHALL eseguire `FOREACH_INIT`, senza operando (o con `0`), sostituendo la collezione
in cima allo stack con un iteratore posizionato prima del primo elemento: la profondità dello stack
non cambia. Una collezione che non è array, dizionario o tupla SHALL sollevare un errore.

#### Scenario: Inizializzazione su un array

- **WHEN** viene eseguito `FOREACH_INIT` con l'array `[1,2]` in cima allo stack
- **THEN** in cima allo stack c'è un iteratore su quell'array e la profondità è invariata

#### Scenario: Valore non iterabile

- **WHEN** viene eseguito `FOREACH_INIT` con `nil` in cima allo stack
- **THEN** viene sollevato un errore

#### Scenario: Iteratore parallelo

- **WHEN** viene eseguito `FOREACH_INIT 2` con lo stack `[..., [1,2], ["a","b"]]`
- **THEN** lo stack diventa `[..., <iteratore>]`: un solo iteratore su entrambe le collezioni e la
  profondità diminuita di 1

#### Scenario: Iteratore parallelo su un valore non iterabile

- **WHEN** viene eseguito `FOREACH_INIT 2` con lo stack `[..., [1], 5]`
- **THEN** viene sollevato l'errore del `for each` su un valore non iterabile

### Requirement: Esecuzione del p-code FOREACH_NEXT
L'interprete SHALL eseguire `FOREACH_NEXT`, il cui operando intero è una label, con un iteratore in
cima allo stack: se non restano elementi SHALL saltare alla label; altrimenti SHALL avanzare
all'elemento successivo e assegnarne valore e chiave alle variabili registrate, con le regole di
`STORE`. Lo stack SHALL restare invariato in entrambi i casi.

#### Scenario: Elemento disponibile

- **WHEN** viene eseguito `FOREACH_NEXT 3` per la prima volta su un iteratore dell'array `[7,8]`
  con `FOREACH_VAR v` e `FOREACH_KEY k` registrati
- **THEN** `v` vale `7`, `k` vale `0`, l'esecuzione prosegue con il p-code successivo e lo stack è
  invariato

#### Scenario: Collezione esaurita

- **WHEN** viene eseguito `FOREACH_NEXT 3` su un iteratore che ha già restituito tutti gli elementi
- **THEN** l'esecuzione prosegue dalla posizione della `LABEL 3`, le variabili sono invariate e lo
  stack è invariato

#### Scenario: Passo di un iteratore parallelo

- **WHEN** viene eseguito `FOREACH_NEXT 3` per la prima volta su un iteratore parallelo di `[7,8]` e
  `["a","b"]` con `FOREACH_VAR v` e `FOREACH_KEY k` registrati
- **THEN** `v` vale `7`, `k` vale `"a"` e lo stack è invariato

#### Scenario: Iteratore parallelo con lunghezze diverse

- **WHEN** viene eseguito `FOREACH_NEXT 3` su un iteratore parallelo di `[7]` e `["a","b"]` dopo
  che ha già restituito la prima coppia
- **THEN** viene sollevato un errore di lunghezze diverse e l'esecuzione non salta alla `LABEL 3`

### Requirement: Esecuzione del p-code COMPR_APPEND
L'interprete SHALL eseguire `COMPR_APPEND`, senza operando, con lo stack che contiene in cima un
valore, sotto di esso un iteratore e sotto ancora un array: SHALL aggiungere il valore in fondo a
quell'array e toglierlo dallo stack, lasciando array e iteratore al loro posto.

#### Scenario: Aggiunta di un elemento

- **WHEN** viene eseguito `COMPR_APPEND` con lo stack `[..., [1], <iteratore>, 2]`
- **THEN** lo stack diventa `[..., [1,2], <iteratore>]`: la profondità diminuisce di 1 e l'array è
  lo stesso oggetto di prima, con un elemento in più

#### Scenario: Inserimento di una coppia

- **WHEN** viene eseguito `COMPR_APPEND 2` con lo stack `[..., {}, <iteratore>, 0, 7]`
- **THEN** lo stack diventa `[..., {0:7}, <iteratore>]`: la profondità diminuisce di 2 e il
  dizionario è lo stesso oggetto di prima

#### Scenario: Chiave già presente

- **WHEN** viene eseguito `COMPR_APPEND 2` con lo stack `[..., {a:1}, <iteratore>, "a", 2]`
- **THEN** il dizionario diventa `{a:2}`

## ADDED Requirements

### Requirement: FOREACH_INIT 2 crea un iteratore parallelo
Con l'operando `2` `FOREACH_INIT` SHALL sostituire le due collezioni in cima allo stack (la prima
sotto, la seconda in cima) con un unico iteratore parallelo su entrambe: la profondità diminuisce
di 1, ognuna delle due SHALL essere array, dizionario o tupla, e l'iteratore SHALL ammettere
`FOREACH_KEY` anche quando una delle due è una tupla.

#### Scenario: iteratore parallelo su un dizionario e un array
- **WHEN** viene eseguito `FOREACH_INIT 2` con lo stack `[..., {a:1}, [5]]`
- **THEN** lo stack diventa `[..., <iteratore>]` e la profondità è diminuita di 1

#### Scenario: chiave ammessa con una tupla
- **WHEN** dopo `FOREACH_INIT 2` con lo stack `[..., (1,2), [3,4]]` viene eseguito `FOREACH_KEY k`
- **THEN** non viene sollevato alcun errore e `k` è registrata come chiave dell'iteratore

#### Scenario: prima collezione non iterabile
- **WHEN** viene eseguito `FOREACH_INIT 2` con lo stack `[..., 5, [1]]`
- **THEN** viene sollevato l'errore del `for each` su un valore non iterabile

### Requirement: FOREACH_NEXT su un iteratore parallelo
Su un iteratore parallelo `FOREACH_NEXT` SHALL assegnare come valore l'elemento della prima
collezione e come chiave l'elemento della seconda; SHALL saltare alla label quando entrambe sono
finite e SHALL sollevare un errore di lunghezze diverse quando ne è finita una sola.

#### Scenario: entrambe finite
- **WHEN** viene eseguito `FOREACH_NEXT 3` su un iteratore parallelo di `[7]` e `["a"]` dopo che ha già restituito la prima coppia
- **THEN** l'esecuzione prosegue dalla posizione della `LABEL 3` e lo stack è invariato

#### Scenario: prima collezione più lunga
- **WHEN** viene eseguito `FOREACH_NEXT 3` su un iteratore parallelo di `[7,8]` e `["a"]` dopo che ha già restituito la prima coppia
- **THEN** viene sollevato un errore di lunghezze diverse e l'esecuzione non salta alla `LABEL 3`

### Requirement: COMPR_APPEND 2 inserisce una coppia nel dizionario
Con l'operando `2` lo stack SHALL contenere in cima un valore, sotto una chiave, sotto un
iteratore e sotto ancora un dizionario: `COMPR_APPEND 2` SHALL inserire nel dizionario la coppia,
con la chiave convertita in stringa come nella costante dizionario e l'eventuale valore
precedente sostituito, e togliere chiave e valore dallo stack.

#### Scenario: chiave non stringa
- **WHEN** viene eseguito `COMPR_APPEND 2` con lo stack `[..., {}, <iteratore>, 1, "x"]`
- **THEN** il dizionario ha la chiave `"1"` con valore `"x"`, come in `{1:"x"}`, e la profondità diminuisce di 2

#### Scenario: due chiavi diverse
- **WHEN** viene eseguito `COMPR_APPEND 2` due volte, con le coppie `"a", 1` e `"b", 2`
- **THEN** il dizionario contiene entrambe le coppie
