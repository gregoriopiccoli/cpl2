## ADDED Requirements

### Requirement: Un messaggio in state

`state <voci> : <espressione>` SHALL usare il testo dell'espressione come messaggio, `state: <testo>`, quando l'oggetto di una voce non e' nello stato o e' `nil`. Il messaggio SHALL essere uno solo, dopo l'ultima voce, e valere per tutte. Le chiamate che contiene SHALL essere pure. Gli errori di un nome che non e' uno stato, o di un valore che non ne ha, SHALL restare quelli senza messaggio.

#### Scenario: stato diverso
- **WHEN** `f` e' chiuso e si esegue `state f.Opened : "lo stato non e' quello atteso!"`
- **THEN** l'errore e' `state: lo stato non e' quello atteso!`

#### Scenario: piu' voci
- **WHEN** `a` e' aperto, `b` e' `nil` e si esegue `state a.Opened, b.Opened : "non pronti"`
- **THEN** l'errore e' `state: non pronti`

#### Scenario: nome sbagliato
- **WHEN** la classe `m.File` non ha uno stato `Opend` e si esegue `state f.Opend : "x"`
- **THEN** l'errore e' `state: class m.File has no state Opend`
