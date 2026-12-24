# Spec Delta

## ADDED Requirements

### Requirement: Str nei corpi tradotti

In un corpo `native auto` una chiamata di `Str` SHALL essere traducibile con ogni argomento di un tipo ammesso in quei
corpi (`int`, `float`, `bool`, `str`, i loro array e dizionari) e con `nil`, e SHALL dare la stessa stringa
dell'interprete, compreso l'ordine delle voci di un dizionario.

#### Scenario: valori semplici
- **WHEN** il corpo di `func str! f(int n, float! x) native auto` e' `result := Str(n) + " " + Str(x)` e si chiama
  `f(nil, 2)` con la libreria e senza
- **THEN** il risultato e' `nil 2.0` in entrambi i casi

#### Scenario: contenitori
- **WHEN** il corpo di `func str! g(array[int]! a, dict[int]! d) native auto` e' `result := Str(a) + Str(d)` e si chiama
  `g([1, nil], {"b": 1, "a": 2, "c": 3})` con la libreria e senza
- **THEN** il risultato e' lo stesso in entrambi i casi e comincia con `[1,nil]{`
