# Spec Delta

## ADDED Requirements

### Requirement: Il tipo date accetta solo valori date

Con `--typecheck`/`-c`, un nome dichiarato `date` (variabile, parametro o risultato di func) SHALL
accettare solo valori `date`, oltre a `nil` quando il tipo non e' `not`. Ogni altro valore SHALL
essere rifiutato con il messaggio d'errore degli altri tipi, che nomina il valore e il tipo
`date`. Senza `--typecheck` il controllo non SHALL essere applicato.

#### Scenario: Assegnazione accettata

- **WHEN** con `--typecheck` viene eseguito `var date d := #20261011` seguito da `d := #20261012` e `? d`
- **THEN** l'assegnazione riesce e l'output e' `2026-10-12`

#### Scenario: Assegnazione rifiutata

- **WHEN** con `--typecheck` viene eseguito `var date d := 20261011`
- **THEN** l'esecuzione fallisce con un errore che nomina `20261011` e il tipo `date`

#### Scenario: Parametro date

- **WHEN** con `--typecheck` viene chiamata `proc p(date x)` con `p(1)`
- **THEN** la chiamata fallisce con l'errore di tipo per il valore `1` e il parametro `x`

#### Scenario: Risultato date

- **WHEN** con `--typecheck` una func dichiarata `func date f()` esegue `result := "2026-10-11"`
- **THEN** l'assegnazione a `result` fallisce con l'errore di tipo per il tipo `date`

#### Scenario: Tipo not date e nil

- **WHEN** con `--typecheck` viene eseguito `var date not nd := #20261011` seguito da `nd := nil`
- **THEN** l'assegnazione di `nil` fallisce come per ogni altro tipo `not`

#### Scenario: Unione con date

- **WHEN** con `--typecheck` viene eseguito `var date|int u := 1` seguito da `u := #20261011` e `? u`
- **THEN** entrambe le assegnazioni riescono e l'output e' `2026-10-11`
