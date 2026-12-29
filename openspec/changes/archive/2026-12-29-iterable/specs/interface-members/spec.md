## ADDED Requirements

### Requirement: Il parametro di tipo di un'interfaccia non e' richiesto

Una classe che implementa un'interfaccia generica istanziata SHALL NOT dover avere i membri che sono i suoi parametri di tipo o di valore.

#### Scenario: un tipo preciso
- **WHEN** `class [T] I` ha `func T dai() abstract`, e `class C <I[int]>` ha solo `func int dai()`
- **THEN** la dichiarazione di `C` riesce

## MODIFIED Requirements

### Requirement: Un'interfaccia chiede i membri esposti

`class C <I>` SHALL chiedere a `C` ogni metodo e attributo di `I`, proprio o ereditato, che non e' `local`, tranne `Init`, `Done` e i parametri di tipo o di valore di `I`. `Clone` e `Print` SHALL NOT mancare mai: ogni istanza li ha. Se ne manca uno la dichiarazione SHALL fallire come oggi.

#### Scenario: un attributo local
- **WHEN** `I` ha `var int! x := 0` e `var int! nascosto := 0 local`, e `C <I>` ha solo `var int! x := 0`
- **THEN** la classe `C` si dichiara senza errori, e un suo oggetto e' un `I`

#### Scenario: Init
- **WHEN** `I` ha `proc Init(int! a)` e `C <I>` non ha `Init`
- **THEN** la classe `C` si dichiara senza errori

#### Scenario: Clone e Print
- **WHEN** `I` scrive `Done`, `Clone` e `Print` e `C <I>` non li ha
- **THEN** la classe `C` si dichiara senza errori e `? C()` stampa `<instance of m.C>`

#### Scenario: un metodo esposto che manca
- **WHEN** `I` ha `proc p()` e `C <I>` non lo ha
- **THEN** l'errore e' `class m.C does not implement m.I.p`
