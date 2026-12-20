## ADDED Requirements

### Requirement: Nomi nei metodi

In un metodo di una classe non generica del modulo, con le basi tutte del modulo, `verify` SHALL dare
l'obbligo `name x` per un nome nudo letto o scritto che non e' della funzione, non e' un membro della
classe (proprio o ereditato), non e' del modulo e non e' un built-in letto; se una classe del modulo
derivata dichiara `x` l'obbligo SHALL essere `not proved`, altrimenti `refuted`.

#### Scenario: un nome che nessuno dichiara
- **WHEN** un metodo `m` di una classe `C` esegue `? nonCe` e nessuno dichiara `nonCe`
- **THEN** il rapporto contiene `name nonCe refuted`

#### Scenario: un membro ereditato
- **WHEN** `class D(C)` ha un metodo che legge `y`, attributo di `C`, e si verifica con `--all`
- **THEN** il rapporto non contiene `name y`

### Requirement: Membri con il punto

Per `o.x` e `o.x := v` con `o` di una classe `C` non generica del modulo, e per `C.x`, `verify` SHALL
dare l'obbligo `member x of C`: `x` e' un membro di `C` (su un'istanza, o un accessore della meta'
usata), non e' `local`, e in una scrittura non e' costante. Su un'istanza costruita con `C()` o sulla
classe l'obbligo SHALL essere deciso; su un valore che puo' essere di una derivata, un `x` assente
SHALL essere `not proved`.

#### Scenario: un membro che manca
- **WHEN** una `proc a()` esegue `var C c := C()` e poi `? c.q`, e `C` non ha `q`
- **THEN** il rapporto contiene `member q of C refuted`

#### Scenario: un parametro
- **WHEN** una `proc b(C! c)` esegue `? c.q`, e `C` non ha `q`
- **THEN** il rapporto contiene `member q of C not proved`

#### Scenario: un membro locale
- **WHEN** `C` dichiara `var int x local` e una `proc d()` esegue `var C c := C()` e `? c.x`
- **THEN** il rapporto contiene `member x of C refuted`

#### Scenario: un accessore in sola lettura
- **WHEN** `C` ha solo `func int get_z()` e una `proc e()` esegue `var C c := C()` e `c.z := 1`
- **THEN** il rapporto contiene `member z of C refuted`

#### Scenario: un metodo assegnato
- **WHEN** `C` ha il metodo `m` e una `proc f()` esegue `var C c := C()` e `c.m := nil`
- **THEN** il rapporto contiene `member m of C refuted`

#### Scenario: un membro che c'e'
- **WHEN** `C` ha l'attributo `y` e una `proc h(C! c)` esegue `c.y := 1`, e si verifica con `--all`
- **THEN** il rapporto non contiene `member y of C`
