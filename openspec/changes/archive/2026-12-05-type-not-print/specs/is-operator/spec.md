## MODIFIED Requirements

### Requirement: nil appartiene solo ad any

Il valore `nil` SHALL appartenere solo a `any` (scritto anche `?`) e ai tipi unione che hanno `any`
fra le alternative; per ogni altro tipo `is` SHALL dare `false`. Questa regola SHALL valere solo per
`is`: il check di tipo sulle assegnazioni SHALL continuare ad accettare `nil` nei tipi senza `!`.

#### Scenario: nil e un tipo definito

- **WHEN** vengono eseguiti `? (nil is int)` e `? (nil is array[int])`
- **THEN** l'output è `false` per entrambi

#### Scenario: nil e any

- **WHEN** vengono eseguiti `? (nil is any)`, `? (nil is ?)` e `? (nil is int|?)`
- **THEN** l'output è `true` per tutti

#### Scenario: Una variabile int che vale nil

- **WHEN** viene eseguito `var int i := nil` e poi `? (i is int)`
- **THEN** la dichiarazione è accettata anche con il check di tipo acceso e l'output è `false`

### Requirement: Tipo NOT

Un valore SHALL appartenere a `<tipo>!` (scritto anche `<tipo> not`) se non è `nil` e appartiene a `<tipo>`.

#### Scenario: NOT su un tipo semplice

- **WHEN** vengono eseguiti `? (1 is int not)`, `? (nil is int not)` e `? ("a" is int not)`
- **THEN** l'output è, riga per riga, `true`, `false`, `false`

#### Scenario: NOT su any

- **WHEN** vengono eseguiti `? (1 is ? not)` e `? (nil is ? not)`
- **THEN** l'output è `true` e poi `false`
