## ADDED Requirements

### Requirement: Membri promessi di una classe aperta
`verify` SHALL trattare un membro dichiarato `liskov` in una classe `not liskov` come un membro di una classe normale: nelle dichiarazioni, con gli stessi messaggi dell'interprete, nelle chiamate su un ricevente di classe non esatta e nei `post` che si possono assumere dopo.

#### Scenario: il post di un metodo promesso
- **WHEN** `class Documento not liskov` ha `proc Numera(int! n) liskov` con `post numero = n`, e una proc con parametro `Documento! d` esegue `d.Numera(7)` e poi `assert d.numero = 7`
- **THEN** l'`assert` e' `proved`; senza `liskov` su `Numera` e' `not proved`

#### Scenario: il metodo ancora aperto
- **WHEN** la stessa proc esegue `d.Aggiungi(Riga())` e `Fattura.Aggiungi` prende `RigaPrezzo! r`
- **THEN** `call of Documento.Aggiungi` e' `not proved` con il motivo `Fattura.Aggiungi takes RigaPrezzo! r`

#### Scenario: una promessa non mantenuta
- **WHEN** una derivata cambia la firma di `Numera`
- **THEN** `class Fattura` e' `refuted` con lo stesso messaggio dell'interprete

### Requirement: Il motivo di una classe aperta
Quando `verify` segnala `call of C.m` perche' `m` e' aperto e la classe che lo apre ha un motivo, la riga `reason:` SHALL finire con `('not liskov': <motivo>)`.

#### Scenario: si esplora
- **WHEN** `class Documento not liskov : "le righe non si conoscono ancora"` e `Fattura.Aggiungi` prende `RigaPrezzo! r`
- **THEN** la riga e' `reason: Fattura.Aggiungi takes RigaPrezzo! r ('not liskov': le righe non si conoscono ancora)`
