# Spec Delta

## MODIFIED Requirements

### Requirement: thismodule.nome := valore assegna il nome di modulo
`thismodule.nome := valore` SHALL assegnare il nome del modulo con le stesse regole
dell'assegnamento qualificato a un modulo importato: promozione int -> float secondo il tipo
dichiarato, controllo di tipo con `--typecheck`, valore lasciato come risultato
dell'espressione.

#### Scenario: assegnamento da una proc con parametro omonimo
- **WHEN** il modulo dichiara `var int g := 0` e `proc set(int g) thismodule.g := g end`, e il programma esegue `set(4)` e poi `? g`
- **THEN** stampa `4`

#### Scenario: assegnamento da un metodo con campo omonimo
- **WHEN** il modulo dichiara `var int cont := 0` e `class K` dichiara `var int cont := 0` e `proc inc() cont := cont+1; thismodule.cont := thismodule.cont+10 end`; il programma esegue `var any k := K()`, esegue due volte `k.inc()` e stampa `k.cont, ' ', cont`
- **THEN** stampa `2 20`

#### Scenario: promozione su un float del modulo
- **WHEN** il modulo dichiara `var float f := 0.5` e una proc esegue `thismodule.f := 3` e poi il programma stampa `f`
- **THEN** stampa `3.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` il modulo dichiara `var int g := 0` e una proc esegue `thismodule.g := "a"`
- **THEN** l'esecuzione fallisce con lo stesso messaggio di `g := "a"` (`g: value a is not compatible with type int`)
