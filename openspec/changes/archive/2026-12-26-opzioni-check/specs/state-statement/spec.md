## MODIFIED Requirements

### Requirement: state controlla lo stato di un oggetto

`state <oggetto>.<Stato>` SHALL non fare niente se l'oggetto e' in quello stato, e SHALL essere un errore a runtime sulla riga dell'istruzione altrimenti. E' un contratto: SHALL valere solo quando si controllano i contratti (capability `runtime-checks`).

#### Scenario: oggetto nello stato
- **WHEN** `f` e' un'istanza con lo stato `Opened` vero e il programma esegue `state f.Opened`
- **THEN** il programma continua

#### Scenario: oggetto in un altro stato
- **WHEN** `f` e' un'istanza di `m.File` chiusa
- **THEN** l'errore e' `state: f is not in state m.File.Opened`

#### Scenario: nil
- **WHEN** `f` e' `nil`
- **THEN** l'errore e' `state: f is nil`
