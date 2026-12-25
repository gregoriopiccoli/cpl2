## ADDED Requirements

### Requirement: I programmi che usano la rete non si eseguono da soli

Se il programma o un modulo importato importa `socket`, `elaborate` SHALL eseguire test e leggi solo con `--run`, e altrimenti SHALL dire perche' non li ha eseguiti.

#### Scenario: senza --run
- **WHEN** `elaborate` esamina un programma che importa `socket`
- **THEN** non lo esegue e scrive `not run: the program uses the module socket (--run to run it)`
