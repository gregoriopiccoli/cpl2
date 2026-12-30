## MODIFIED Requirements

### Requirement: La dichiarazione di un osservatore

`observer x.evento`, dopo i modificatori della firma di una proc, SHALL farne un osservatore. In un metodo `x` SHALL essere un attributo della classe, proprio
o ereditato; in una proc del modulo una variabile del modulo o un modulo importato, anche con i punti (`observer geo.base.cambiato`). Una func, `observer` senza nome e un altro genere di nome SHALL essere
errori.

#### Scenario: un metodo
- **WHEN** `class Pannello` ha `var Termometro! t` e `proc aggiorna(int! v) observer t.cambiato`
- **THEN** la classe si dichiara senza errori

#### Scenario: una variabile del modulo in un metodo
- **WHEN** un metodo ha `observer m.cambiato`, con `m` variabile del modulo e non attributo
- **THEN** c'e' un errore che nomina `m`
