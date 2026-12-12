# Spec Delta

## MODIFIED Requirements

### Requirement: il nome dell'enum e' un tipo
Un'enum SHALL poter essere usata come tipo (variabili, parametri, risultato di func,
alternativa di un'unione, `alfa!`). Con `--typecheck` un tipo `alfa` SHALL accettare solo i
valori di `alfa` e `nil` (non con `alfa!`), e rifiutare ogni altro valore con il messaggio
`<nome>: value <value> is not compatible with type alfa`. Senza `--typecheck` nessun
controllo.

#### Scenario: assegnamento di un valore di un'altra enum
- **WHEN** con `--typecheck` il programma dichiara `var alfa a := alfa.a1` ed esegue `a := beta.b3`
- **THEN** l'esecuzione fallisce con `a: value beta.b3 is not compatible with type alfa`

#### Scenario: valore accettato
- **WHEN** con `--typecheck` il programma esegue `a := alfa.a3` e `? a`
- **THEN** stampa `alfa.a3`

#### Scenario: parametro tipizzato
- **WHEN** con `--typecheck` `proc p(alfa x)` viene chiamata con `p(1)`
- **THEN** l'esecuzione fallisce con `x: value 1 is not compatible with type alfa`

#### Scenario: not rifiuta nil
- **WHEN** con `--typecheck` il programma esegue `var alfa not n := nil`
- **THEN** l'esecuzione fallisce con l'errore di tipo come per gli altri tipi `T!`
