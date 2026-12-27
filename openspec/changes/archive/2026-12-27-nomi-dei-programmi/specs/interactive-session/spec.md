## MODIFIED Requirements

### Requirement: La sessione trova il compilatore accanto all'interprete

La sessione SHALL compilare ogni pezzo con il compilatore che sta nella directory dell'interprete,
trovato come per `--jit`. Se il compilatore non c'e', la sessione SHALL stampare su stderr
`jit: compiler not found: <percorso>` e SHALL terminare con codice di uscita 1 prima di leggere input.

#### Scenario: interprete senza compilatore
- **WHEN** l'interprete e' copiato da solo in un'altra directory e l'utente esegue `./cpl2 -i`
- **THEN** su stderr compare `jit: compiler not found: ` seguito dal percorso cercato, che finisce con `cpl2-comp`, e il codice di uscita e' 1
