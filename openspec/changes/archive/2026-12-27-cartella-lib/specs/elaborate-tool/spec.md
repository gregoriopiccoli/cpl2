## ADDED Requirements

### Requirement: Moduli di libreria in elaborate

`elaborate` SHALL trovare i moduli importati come l'interprete, comprese le cartelle di `--path` e `lib`, e passare quelle cartelle a `verify` e all'interprete. Un programma che usa `file`, `socket`, `ipc`, `zip`, `os` o `term` attraverso un modulo di libreria SHALL non essere eseguito senza `--run`.

#### Scenario: la libreria usa i file
- **WHEN** il programma importa `archivio`, che sta in `lib/` ed esegue `import file`, e si lancia `elaborate` senza `--run`
- **THEN** il rapporto contiene `not run: the program uses the module file (--run to run it)`
