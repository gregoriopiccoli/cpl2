## MODIFIED Requirements

### Requirement: Nessuna interazione con la modalita' di misura

`runtest` SHALL eseguire i test in modalita' normale e SHALL NOT usare l'opzione di misura
dell'interprete, ne' confrontare l'output di una misura con un file `.out`. Le sole opzioni che
`runtest` SHALL passare all'interprete sono `--check` e `--jit` per i test completi, `--typecheck` per i `.pcd`
conservati, cosi' che i `test` di una fixture girino e un test fallito faccia fallire la fixture.

#### Scenario: Nessuna tabella di misura nel confronto

- **WHEN** `runtest` esegue il p-code di un test
- **THEN** lo standard output catturato e' quello di una singola esecuzione, senza la tabella dei tempi di nanobench

#### Scenario: Nessun report del GC nel confronto

- **WHEN** `runtest` esegue il p-code di un test
- **THEN** lo standard output catturato non contiene il report del GC, perche' `runtest` non passa `--gc` all'interprete

#### Scenario: I test di una fixture girano

- **WHEN** una fixture completa contiene un `test` che fallisce
- **THEN** l'interprete termina con codice 1 e `runtest` conta la fixture come fallita
