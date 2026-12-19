## ADDED Requirements

### Requirement: = e <> su un'istanza contano come una chiamata
`verify` SHALL trattare `=` e `<>` con un operando sinistro che puo' essere un'istanza (un valore
opaco, che non e' certamente nil, int, bool o di un genere di base) come una chiamata: valori di
modulo e parametri per riferimento arbitrari e risultato un bool sconosciuto, perche' `Eq` puo'
eseguire codice qualunque. Gli operandi di cui `verify` conosce il genere (int, bool, nil, stringhe,
date, ...) SHALL restare modellati come oggi.

#### Scenario: un Eq che scrive una variabile di modulo
- **WHEN** `var int k := 0` e' una variabile di modulo, `Eq` della classe `P` esegue `k := 1`, e il modulo esegue `var any u := a = b` seguito da `assert k = 0`
- **THEN** l'obbligo `assert` non e' `proved`

#### Scenario: un confronto fra int non cambia
- **WHEN** una func confronta due parametri `int!` con `=`
- **THEN** il risultato e' modellato come prima, senza effetti
