# Un'area di lavoro con forme nella libreria tui, e un editor di casi d'uso

## Why
Con `tui` si fanno maschere e testi, non disegni. Per un diagramma servono forme da mettere, scegliere con il mouse, spostare, collegare e modificare.

## What Changes
- `tui.Canvas`: un'area con delle forme; si scelgono, si spostano, si aggiungono, si cancellano, si annulla. Un click su una forma gia' scelta emette `opened`.
- `tui.Shape`: una forma, da derivare per altri disegni; `container` e `resizable` per i bordi che ne contengono altre.
- `tui.Link`: una linea fra due forme, che le segue.
- `tui.HOLE` e `tui.Center`, per disegnare.
- `docs/casi uso con tui.cpl`: un editor di diagrammi dei casi d'uso.

## Capabilities

### New Capabilities
Nessuna.

### Modified Capabilities
- `tui-library`: `Canvas`, `Shape`, `Link`.

## Impact
- `lib/tui.cpl`, che ora importa anche `math`.
- Linguaggio, p-code e interprete non cambiano.
