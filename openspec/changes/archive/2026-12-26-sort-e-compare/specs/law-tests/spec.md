## ADDED Requirements

### Requirement: Le leggi generiche nei test
`test g for each [...]`, con `g` che dichiara `<f[A]>` ed `f` generica, SHALL provare le leggi di `f` con `T` uguale ad `A`: i campioni si assegnano secondo i tipi cosi' ottenuti. Una legge di `f` senza parametri di tipo SHALL valere per ogni istanziazione.

#### Scenario: campioni del tipo giusto
- **WHEN** `rev` dichiara `<compare[int]>`, la legge e' `law [T] compare.opposti(T a, T b) ...` e si esegue `test rev for each [1, 2]`
- **THEN** la legge gira su 4 casi

#### Scenario: nessun campione
- **WHEN** si esegue `test rev for each ["a"]`
- **THEN** la legge e' saltata con `no sample of type int for a`
