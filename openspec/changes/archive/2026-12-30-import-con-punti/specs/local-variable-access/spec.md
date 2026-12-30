## MODIFIED Requirements

### Requirement: Le posizioni del modulo contano tutte le sue dichiarazioni
Le posizioni del modulo SHALL contare, nell'ordine del testo, ogni nome che il livello del
modulo aggiunge al proprio contesto: `var`, func e proc, class, il simbolo creato da ogni
`import` (il primo componente del nome). Un nome gia' dichiarato NON SHALL ricevere una seconda
posizione.

#### Scenario: dichiarazioni di tipo diverso
- **WHEN** un modulo contiene nell'ordine `import qc_mod`, `var int g := 0`, `func int f()`, `class C`, `var int h := 1`
- **THEN** le posizioni sono `qc_mod` 0, `g` 1, `f` 2, `C` 3, `h` 4
