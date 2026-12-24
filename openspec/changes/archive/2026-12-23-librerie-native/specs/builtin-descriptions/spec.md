# Spec Delta

## MODIFIED Requirements

### Requirement: native al posto del corpo
In un sorgente `builtin module` la firma di una func, di una proc o di un metodo SHALL finire con `native`,
dopo i modificatori e la freccia dei contratti, e SHALL NOT avere un corpo né `end`; `native ...` SHALL essere un
errore. `const <tipo> <nome> native` SHALL dichiarare una costante senza valore; in ogni altro sorgente SHALL
essere l'errore `a 'native' constant is allowed only in a builtin module`.

#### Scenario: con la freccia
- **WHEN** un modulo descrittivo contiene `func float Sqrt(float! x) pure not (x < 0) >> native`
- **THEN** la dichiarazione è accettata

#### Scenario: con una post
- **WHEN** un modulo descrittivo contiene `func int Size(str! name) >> result >= -1 native`
- **THEN** la dichiarazione è accettata

#### Scenario: costante
- **WHEN** un modulo descrittivo contiene `const float Pi native`
- **THEN** la dichiarazione è accettata senza `needs a value`

#### Scenario: in un programma
- **WHEN** un sorgente senza intestazione contiene `const int k native`
- **THEN** la compilazione fallisce con `a 'native' constant is allowed only in a builtin module`
