## ADDED Requirements

### Requirement: Gli attributi in reads of f e modifies of f

Nei metodi gli obblighi `reads of f` e `modifies of f` SHALL contare anche gli attributi di `this`, con le regole delle variabili del modulo: assegnazione,
passaggio con `@`, contenuto cambiato attraverso il nome. Un attributo usato e non coperto da `this.x` o da `this` SHALL dare `refuted`. Gli attributi di
un altro oggetto SHALL non contare.

#### Scenario: un attributo dimenticato
- **WHEN** `func int! add1(int! i) reads xxx, yyy modifies xxx` esegue alla riga 15 `zzz := xxx`, con `zzz` attributo
- **THEN** `modifies of ipcSrv.add1 refuted`, con `error: not in the list: this.zzz (line 15)`

#### Scenario: un attributo dichiarato
- **WHEN** la stessa func ha `modifies xxx, this.zzz`, o `modifies xxx, this`
- **THEN** l'obbligo e' `proved`

#### Scenario: il contenuto di un attributo
- **WHEN** un metodo con `modifies nil` esegue `voci["a"] := 1`, con `voci` attributo
- **THEN** l'obbligo e' `refuted` e nomina `this.voci`

### Requirement: Un attributo ereditato nelle liste

In una classe con basi `verify` SHALL controllare che ogni `this.x` delle liste sia un attributo della classe, proprio o ereditato. Se non lo e' l'obbligo
SHALL essere `refuted`; se una base non si conosce SHALL essere `not proved`.

#### Scenario: attributo della base
- **WHEN** `class B(A)`, `A` ha `n`, e un metodo di `B` con `modifies this.n` esegue `n := 1`
- **THEN** l'obbligo e' `proved`

### Requirement: Gli attributi con --effects

`verify --effects` SHALL elencare nei metodi gli attributi di `this`, scritti `this.x`, insieme alle variabili dei moduli.

#### Scenario: un metodo che scrive un attributo
- **WHEN** il metodo `add1` della riga 12 esegue `xxx := yyy` e `zzz := xxx`, con `zzz` attributo
- **THEN** l'output contiene `c:12: modifies of ipcSrv.add1: this.zzz, xxx`
