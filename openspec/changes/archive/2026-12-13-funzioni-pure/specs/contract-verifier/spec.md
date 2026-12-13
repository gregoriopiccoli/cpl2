## ADDED Requirements

### Requirement: verify accetta le funzioni pure

`verify` SHALL analizzare un programma con funzioni `pure` e chiamate con il flag `P` senza fermare
nessuna unità come `unsupported`. Il marcatore di purezza in testa al corpo SHALL non avere
effetto sull'analisi, e il flag `P` SHALL non impedire di risolvere una chiamata (come `V`, a
differenza di `N` e `S`); il controllo di purezza del chiamato non produce obblighi.

#### Scenario: pre di una funzione pura
- **WHEN** si esegue `./verify --all` su `func int f(int n) pure`, `pre n >= 0`, `result := n`, `end` e `var int y := f(2)` nel modulo
- **THEN** la chiamata `f(2)` è risolta, `pre of f` è `proved` e nessuna unità è `unsupported`
