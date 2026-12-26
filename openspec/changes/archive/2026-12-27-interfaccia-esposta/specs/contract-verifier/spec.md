## ADDED Requirements

### Requirement: I membri esposti di un'interfaccia in verify

L'obbligo `class C` SHALL seguire le regole dell'interprete sui membri che `<I>` chiede, con gli stessi messaggi.

#### Scenario: un local non richiesto
- **WHEN** a `C <I>` manca solo un attributo `local` di `I`
- **THEN** con `--all` il rapporto contiene `class C proved`

#### Scenario: un membro reso local
- **WHEN** un attributo esposto di `I` e' `local` in `C <I>`
- **THEN** il rapporto contiene `class C refuted` e `error: class m.C: x is local, but m.I exposes it`

### Requirement: Un post che chi implementa non promette

Dopo una chiamata di `I.p` su un ricevente che puo' essere di una classe che implementa `I`, un `post` che nomina un membro `local` di `I` SHALL NOT essere un'ipotesi. Su un'istanza certamente di `I` SHALL esserlo.

#### Scenario: un parametro
- **WHEN** `I.p()` ha `post x = nascosto and x = 1`, con `nascosto` `local`, e una proc con `I! o` esegue `o.p()` e `assert o.x = 1`
- **THEN** l'`assert` e' `not proved`

#### Scenario: un pre che nomina un local
- **WHEN** `I.r()` ha `pre nascosto >= 0`, con `nascosto` `local`, e `C <I>` scrive `r()` con un suo `pre`
- **THEN** il rapporto contiene `pre wider than I.r not proved` con `reason: the contract names a local member`

### Requirement: I metodi che chi implementa puo' non avere

Su un ricevente che puo' essere di una classe che implementa `I`, `o.Init` e `o.Done` SHALL dare l'obbligo `member` al piu' `not proved`, e i `post` di `I.Clone` e `I.Print` SHALL NOT essere ipotesi.

#### Scenario: Init su un parametro
- **WHEN** `I` ha `proc Init(int! a)` e una proc con `I! o` esegue `o.Init(3)`
- **THEN** il rapporto contiene `member Init of I not proved`

### Requirement: L'attributo di un'interfaccia e quello di chi la implementa

Sullo stesso oggetto l'attributo `x` di `I` e quello di `C <I>` SHALL essere la stessa casella. Se i loro tipi sono diversi l'attributo SHALL essere un valore sconosciuto.

#### Scenario: due nomi per lo stesso oggetto
- **WHEN** un metodo di `C` con parametro `I! altro` salva `altro.x` in `prima`, scrive `x := prima + 1` e ha `assert altro.x = prima`
- **THEN** l'`assert` e' `refuted`

#### Scenario: un post mantenuto
- **WHEN** `I.q()` ha `post x = 2` e `C.q()` scrive `x := 2`
- **THEN** `post of I.q` e' `proved`
