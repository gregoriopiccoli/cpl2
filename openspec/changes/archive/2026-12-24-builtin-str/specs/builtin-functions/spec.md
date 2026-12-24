# Spec Delta

## ADDED Requirements

### Requirement: Str restituisce il testo di un valore

`Str(value)` SHALL restituire come `str` il testo di `value`, lo stesso che `?` stampa per quel valore. SHALL accettare
qualunque valore, `nil` compreso, il cui testo e' `nil`; il risultato SHALL NOT essere mai `nil`. Una stringa SHALL dare
se stessa.

#### Scenario: valori semplici
- **WHEN** il programma esegue `? Str(42) + "|" + Str(1.0) + "|" + Str(true) + "|" + Str("a") + "|" + Str(#2026-12-24#)`
- **THEN** stampa `42|1.0|true|a|2026-12-24`

#### Scenario: nil
- **WHEN** il programma esegue `? Str(nil) = "nil", " ", Str() = "nil"`
- **THEN** stampa `true true`

#### Scenario: contenitori
- **WHEN** il programma esegue `? Str([1, "a", [2.5, nil]]) + Str({"k": 1}) + Str(|1, "x"|)`
- **THEN** stampa `[1,a,[2.5,nil]]{k:1}|1,x|`

#### Scenario: istanza
- **WHEN** nel modulo `m` il programma esegue `? Str(C()) + "!"`, con `C` una classe
- **THEN** stampa `<instance of m.C>!`

### Requirement: Str e' pura

`Str` SHALL essere una funzione pura: SHALL poter essere chiamata nel corpo di una func `pure` e nelle condizioni e nei
messaggi dei contratti.

#### Scenario: messaggio di un contratto
- **WHEN** una `proc p(int n)` con `pre n > 0 : "n = " + Str(n)` e' chiamata con `p(-1)`
- **THEN** l'errore e' `pre: n = -1`

### Requirement: Nessuna conversione implicita in stringa

L'operatore `+` fra una `str` e un valore di un altro tipo SHALL restare un errore a runtime: la conversione si scrive
con `Str`.

#### Scenario: concatenazione
- **WHEN** il programma esegue `? "n = " + 5`
- **THEN** l'esecuzione fallisce con `str + with a non str`

### Requirement: Un nome Str del programma nasconde il built-in

Un nome `Str` dichiarato dal programma SHALL prevalere sul built-in, che SHALL restare raggiungibile con `builtin.Str`.

#### Scenario: func del modulo
- **WHEN** il modulo dichiara `func int Str(int x)` che restituisce `x * 2` ed esegue `? Str(3), " ", builtin.Str(3)`
- **THEN** stampa `6 3`
