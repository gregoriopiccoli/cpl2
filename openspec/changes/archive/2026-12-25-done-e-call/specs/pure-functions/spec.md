## ADDED Requirements

### Requirement: Chiamare un'istanza in un contesto puro

In un contesto puro la chiamata di un'istanza SHALL essere accettata solo se il `Call` della sua classe e' puro; altrimenti SHALL essere l'errore `<nome> is not pure`.

#### Scenario: Call non puro
- **WHEN** un `assert` chiama un'istanza il cui `Call` non e' `pure`
- **THEN** il programma si ferma con un errore che finisce con `is not pure`
