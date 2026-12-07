# Spec Delta

## MODIFIED Requirements

### Requirement: from importa nomi copiandone valore e tipo

`from <modulo> import <n1>, ..., <nk>` SHALL caricare il modulo come `import` (cache, moduli
nativi, percorso relativo) e dichiarare nel contesto corrente, nell'ordine della lista, ciascun
nome con il valore e il tipo dichiarato che ha nel modulo in quel momento. Il nome importato SHALL
essere una copia: un'assegnazione nell'importatore non cambia il modulo e viceversa.

#### Scenario: variabile e funzione
- **WHEN** il modulo `a` dichiara `var int x := 1` e `func int f(int k)` che restituisce `k+x`, e il programma esegue `from a import x, f`, `? x` e `? f(2)`
- **THEN** stampa `1` e `3`

#### Scenario: copia, non legame
- **WHEN** con `x` che vale `1` nel modulo `a`, il programma esegue `from a import x` e `import a`, poi `a.x := 7`, `? x`, `x := 5` e `? a.x`
- **THEN** stampa `1` e `7`

#### Scenario: tipo copiato
- **WHEN** con `--typecheck`, dopo `from a import x` con `x` dichiarata `int` nel modulo, il programma esegue `x := "s"`
- **THEN** l'esecuzione fallisce con `x: value s is not compatible with type int`

#### Scenario: classe, enum e tipo
- **WHEN** il modulo dichiara una classe `C`, `enum colore rosso,verde` e `type int! intero`, e il programma li importa con `from`
- **THEN** il programma crea `C()`, stampa `colore.rosso` e usa `intero` come tipo come nel modulo

#### Scenario: modulo nativo
- **WHEN** il programma esegue `from time import Date` e `? (Date() is date)`
- **THEN** stampa `true`
