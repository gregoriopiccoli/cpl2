## ADDED Requirements

### Requirement: liskov su un membro nell'impronta di una classe
L'impronta della domanda di una classe `not liskov` SHALL cambiare quando si aggiunge o si toglie `liskov` a un suo membro o a uno di una sua base dello stesso modulo. In una classe normale la parola senza motivo SHALL NOT cambiare l'impronta. Un motivo aggiunto, tolto o cambiato SHALL cambiarla.

#### Scenario: si promette un metodo
- **WHEN** una classe `not liskov` ha una domanda con esito `ok` e si aggiunge `liskov` a un suo metodo
- **THEN** la domanda torna aperta

#### Scenario: una classe normale
- **WHEN** si aggiunge `liskov` a un metodo di una classe che non e' `not liskov`
- **THEN** la domanda resta `ok`
