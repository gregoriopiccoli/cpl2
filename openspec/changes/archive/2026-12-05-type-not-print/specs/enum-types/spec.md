## MODIFIED Requirements

### Requirement: il nome dell'enum e' un tipo
Un'enum SHALL poter essere usata come tipo (variabili, parametri, risultato di func,
alternativa di un'unione, `alfa!`). Con `--typecheck` un tipo `alfa` SHALL accettare solo i
valori di `alfa` e `nil` (non con `alfa!`), e rifiutare ogni altro valore con il messaggio
`<nome>: il valore <valore> non e' compatibile con il tipo alfa`. Senza `--typecheck` nessun
controllo.

#### Scenario: assegnamento di un valore di un'altra enum
- **WHEN** con `--typecheck` il programma dichiara `var alfa a := alfa.a1` ed esegue `a := beta.b3`
- **THEN** l'esecuzione fallisce con `a: il valore beta.b3 non e' compatibile con il tipo alfa`

#### Scenario: valore accettato
- **WHEN** con `--typecheck` il programma esegue `a := alfa.a3` e `? a`
- **THEN** stampa `alfa.a3`

#### Scenario: parametro tipizzato
- **WHEN** con `--typecheck` `proc p(alfa x)` viene chiamata con `p(1)`
- **THEN** l'esecuzione fallisce con `x: il valore 1 non e' compatibile con il tipo alfa`

#### Scenario: not rifiuta nil
- **WHEN** con `--typecheck` il programma esegue `var alfa not n := nil`
- **THEN** l'esecuzione fallisce con l'errore di tipo come per gli altri tipi `T!`
