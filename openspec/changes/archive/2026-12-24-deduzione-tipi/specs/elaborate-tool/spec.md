## ADDED Requirements

### Requirement: Il tipo ? di una variabile

`elaborate` SHALL sostituire il `?` che e' il tipo di una variabile (`var`, `const`, attributi, variabili di cicli, comprensioni e quantificatori) con
il tipo del suo valore, senza assistente e prima dei segni. `any` SHALL restare. `--types` SHALL fare solo questo.

#### Scenario: valore iniziale
- **WHEN** il sorgente ha `var ? x := 1` e `var any y := 1`
- **THEN** diventano `var int x := 1` e `var any y := 1`

#### Scenario: variabile di un ciclo
- **WHEN** `m` e' un `dict[str]` e il ciclo e' `for each ? v, ? k in m`
- **THEN** la testa diventa `for each str v, str k in m`

### Requirement: Un tipo che non va bene non si scrive

Una sostituzione SHALL restare solo se il sorgente si compila e `verify` non confuta niente di nuovo. Un `?` senza valore, dal tipo ignoto, o con nomi
di tipi diversi SHALL restare, con il motivo nel rapporto e uscita 1.

#### Scenario: scrittura successiva di un altro tipo
- **WHEN** dopo `var ? a := 1` c'e' `a := "x"`
- **THEN** il `?` resta e il rapporto riporta l'obbligo confutato

#### Scenario: lista con tipi diversi
- **WHEN** il sorgente ha `var ? r := 1, s := "a"`
- **THEN** il `?` resta

### Requirement: Assegnazioni non dimostrate

Il rapporto SHALL elencare gli obblighi `type of` che le sostituzioni aggiungono e che `verify` non dimostra.

#### Scenario: risultato di un metodo
- **WHEN** `v` e' un parametro di classe `punto` e `var ? a := v.area()` diventa `var int a := v.area()`
- **THEN** sotto quella riga c'e' `type of a not proved`
