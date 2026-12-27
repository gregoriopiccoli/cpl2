## MODIFIED Requirements

### Requirement: La cartella dell'interprete

La cartella `lib` e gli altri programmi di cpl2 SHALL essere cercati accanto all'eseguibile vero, anche quando e' lanciato dal `PATH` o attraverso un collegamento simbolico. Se `lib` non c'e' SHALL non essere un errore.

#### Scenario: dal PATH
- **WHEN** `/opt/cpl2` e' nel `PATH`, contiene `cpl2` e `lib/tui.pcd`, e da un'altra cartella si esegue `cpl2 prog` con `import tui`
- **THEN** si carica `/opt/cpl2/lib/tui.pcd`

#### Scenario: da un collegamento
- **WHEN** `~/bin/cpl2` e' un collegamento a `/opt/cpl2/cpl2`
- **THEN** la libreria e' `/opt/cpl2/lib`
