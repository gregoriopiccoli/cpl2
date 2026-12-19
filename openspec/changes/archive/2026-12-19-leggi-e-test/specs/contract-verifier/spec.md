# Spec Delta

## ADDED Requirements

### Requirement: verify accetta leggi e test
`verify` SHALL accettare un programma con dichiarazioni `law`, istruzioni `test` e funzioni che
dichiarano `<f>` senza fermare l'unita' come `unsupported`. Un `test` SHALL essere saltato come
nell'esecuzione senza l'opzione dei test e non SHALL produrre obblighi. Il corpo di una legge non
SHALL essere un'unita' da verificare.

#### Scenario: programma con leggi e test
- **WHEN** `verify --all` gira su un modulo con una func astratta, una legge, un'implementazione `<f>`, un `test` e un `assert 1 + 1 = 2` dopo il test
- **THEN** l'`assert` e' `proved` e nessun obbligo riguarda la legge o il test
