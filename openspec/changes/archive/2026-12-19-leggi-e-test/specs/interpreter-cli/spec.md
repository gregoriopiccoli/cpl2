# Spec Delta

## ADDED Requirements

### Requirement: L'opzione dei test
L'interprete SHALL riconoscere l'opzione dei test con le grafie `--laws` e `-l`, in qualunque
posizione della command line, senza valore, e con l'opzione SHALL eseguire il programma nella
modalita' test (spec `law-tests`). Le istruzioni d'uso SHALL elencarla.

#### Scenario: opzione dei test
- **WHEN** viene eseguito `./interpreter -l prog.pcd` e `prog` ha un test che passa
- **THEN** il programma gira, su stderr compare `test: 1 passed, 0 failed` e il codice di uscita e' 0

#### Scenario: opzione dopo il percorso
- **WHEN** viene eseguito `./interpreter prog.pcd --laws`
- **THEN** l'effetto e' lo stesso di `./interpreter --laws prog.pcd`

### Requirement: Con quali opzioni si combina l'opzione dei test
L'opzione dei test SHALL combinarsi con `--typecheck`/`-c`, `--jit` e `--gc`. Con `--bench`/`-b` o
con `--interactive`/`-i` SHALL essere un errore di command line, `-l and -b cannot be combined` o
`-l and -i cannot be combined`, seguito dalle istruzioni d'uso, con codice di uscita 1.

#### Scenario: con il tipo-check
- **WHEN** viene eseguito `./interpreter -l -c prog.pcd`
- **THEN** il programma gira con il controllo di tipo acceso e i suoi test girano

#### Scenario: con la misura
- **WHEN** viene eseguito `./interpreter -l -b prog.pcd`
- **THEN** su stderr compare `-l and -b cannot be combined` seguito dalle istruzioni d'uso, e il codice di uscita e' 1
