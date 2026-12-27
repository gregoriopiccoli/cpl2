## ADDED Requirements

### Requirement: I moduli di libreria in verify

`verify` SHALL cercare i moduli importati nelle stesse cartelle e nello stesso ordine dell'interprete. Un modulo che non c'e' in nessuna, o un import che l'interprete rifiuta perche' due file hanno lo stesso nome completo, SHALL dare `import <nome> refuted`.

#### Scenario: nella libreria
- **WHEN** `tui.pcd` c'e' solo in `lib/` e si esegue `verify --all prog.pcd` su un programma con `import tui`
- **THEN** il rapporto contiene `import tui proved`

#### Scenario: con --path
- **WHEN** `x.pcd` c'e' solo in `comuni/` e il programma esegue `import x`
- **THEN** `verify --path comuni --all prog` da' `import x proved`, e `verify prog` da' `import x refuted`
