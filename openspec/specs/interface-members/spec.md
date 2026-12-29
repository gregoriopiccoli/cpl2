# interface-members Specification

## Purpose
Dire quali membri `class C <I>` chiede a `C`: quelli che chi usa un `I` puo' vedere, non i dettagli interni di `I` ne' il modo di costruirlo.

## Requirements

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

### Requirement: Un membro esposto resta esposto

Un membro esposto di `I` SHALL essere esposto anche in `C`: se in `C` e' `local` la dichiarazione SHALL fallire.

#### Scenario: local solo in C
- **WHEN** `I` ha `var int! x := 0` e `C <I>` ha `var int! x := 0 local`
- **THEN** l'errore e' `class m.C: x is local, but m.I exposes it`

### Requirement: Un local di I non vincola C

Un membro `local` di `I` SHALL NOT vincolare un membro di `C` con lo stesso nome.

#### Scenario: due usi dello stesso nome
- **WHEN** `I` ha `var int! n := 0 local` e `C <I>` ha `var str! n := ""`
- **THEN** la classe `C` si dichiara senza errori

### Requirement: I post che nominano un local

Un `post` di un metodo di `I` SHALL NOT essere chiesto a chi implementa `I` se il `post`, o un `pre`, un `old.x` o lo stato di quel metodo, nomina un membro `local` di `I`. Una classe che deriva da `I` SHALL mantenerlo.

#### Scenario: un post interno
- **WHEN** `I.p()` ha `post x = nascosto`, con `nascosto` `local`, `C <I>` scrive `p()` con `x := 9`, e si esegue `C().p()` con `-c`
- **THEN** la chiamata finisce senza errori

#### Scenario: una derivata
- **WHEN** una classe `D(I)` ridefinisce `p()` nello stesso modo e si esegue `D().p()` con `-c`
- **THEN** l'errore e' `m.D.p does not keep the post of m.I.p`

### Requirement: Il parametro di tipo di un'interfaccia non e' richiesto

Una classe che implementa un'interfaccia generica istanziata SHALL NOT dover avere i membri che sono i suoi parametri di tipo o di valore.

#### Scenario: un tipo preciso
- **WHEN** `class [T] I` ha `func T dai() abstract`, e `class C <I[int]>` ha solo `func int dai()`
- **THEN** la dichiarazione di `C` riesce
