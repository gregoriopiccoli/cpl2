# Spec Delta

## ADDED Requirements

### Requirement: Al più un'istanziazione di ogni template in una gerarchia
Una classe SHALL avere nella sua gerarchia (basi e classi di cui dichiara la conformità) al più
un'istanziazione di ciascun template di classe generica; con due istanziazioni diverse la classe SHALL
fermarsi a `ENDCLASS` con `class <m>.<C> inherits two instantiations of the generic class <m>.<T>:
<prima> and <seconda>`. La stessa istanziazione raggiunta per due strade SHALL essere ammessa.

#### Scenario: due basi
- **WHEN** si esegue `class [T, int dim] v`, `end`, `class D(v[int,10], v[int,20])`, `end` nel modulo `m`
- **THEN** l'esecuzione si ferma alla riga 4 con `class m.D inherits two instantiations of the generic class m.v: m.v[int, 10] and m.v[int, 20]`

#### Scenario: base e conformità
- **WHEN** si esegue `class [T, int dim] v`, `end`, `class E(v[int,10]) <v[int,20]>`, `end` nel modulo `m`
- **THEN** l'esecuzione si ferma alla riga 4 con `class m.E inherits two instantiations of the generic class m.v: m.v[int, 10] and m.v[int, 20]`

#### Scenario: in un'istanziazione
- **WHEN** si esegue `class [U] doppia(vector[int,10], vector[U,10])`, `end`, poi `doppia[int]` e `doppia[str]` dentro un `try`
- **THEN** `doppia[int]` è una classe, `doppia[str]` dà `class m.doppia[str] inherits two instantiations of the generic class m.vector: m.vector[int, 10] and m.vector[str, 10]`
