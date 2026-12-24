## ADDED Requirements

### Requirement: Import di un modulo interno

L'obbligo `import q` del modulo verificato SHALL essere `refuted`, con il messaggio dell'interprete, quando `q` e' un modulo interno
(`module local`) che quel modulo non puo' importare. Il simbolo di un modulo interno SHALL essere trattato come un nome `local` di chi lo
importa.

#### Scenario: import vietato
- **WHEN** `geo/base` e' interno e si verifica `main`, che contiene alla riga 1 `import geo.base`
- **THEN** `verify` riporta `main:1: import geo.base refuted` seguito da `  error: module geo.base is local to geo`

#### Scenario: simbolo della facciata
- **WHEN** `geo` importa `geo.base`, interno, e si verifica `main` che contiene `? geo.base`
- **THEN** `verify` riporta `name base of geo refuted`
