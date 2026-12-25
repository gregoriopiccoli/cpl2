## MODIFIED Requirements

### Requirement: Le funzioni di un modulo nativo sono pure se il modulo lo dichiara
Le funzioni dei moduli nativi `time` e `file`, e i metodi di `File`, SHALL restare non puri (hanno
effetti); quelle del modulo nativo `math` SHALL essere pure, tranne `Rand` e `Randomize`.

#### Scenario: time in una func pura
- **WHEN** una func pura chiama `time.Milliseconds()`
- **THEN** a runtime è l'errore `Milliseconds is not pure`

#### Scenario: math in una func pura
- **WHEN** una func pura chiama `math.Sqrt(2.0)`
- **THEN** la chiamata riesce

#### Scenario: Rand in una func pura
- **WHEN** una func pura chiama `math.Rand(3)`
- **THEN** a runtime è l'errore `Rand is not pure`
