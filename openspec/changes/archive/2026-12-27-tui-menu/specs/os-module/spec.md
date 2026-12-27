## ADDED Requirements

### Requirement: IsLink

`os.IsLink(name)` SHALL dare `true` se `name` e' un collegamento simbolico, anche quando quello che indica non c'e', e `false` in ogni altro caso.

#### Scenario: collegamento a una cartella
- **WHEN** `legame` e' un collegamento alla cartella `vera`
- **THEN** `os.IsLink("legame")` e `os.IsDir("legame")` danno `true`, e `os.IsLink("vera")` da' `false`
