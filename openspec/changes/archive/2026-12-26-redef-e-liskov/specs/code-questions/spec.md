## ADDED Requirements

### Requirement: redef e not liskov nell'impronta di una classe
L'impronta della domanda di una classe SHALL cambiare quando si aggiunge, si toglie o si cambia un `redef` o la scritta `not liskov`, nella classe o in una sua base dello stesso modulo. Per una classe che non li usa SHALL restare quella di prima.

#### Scenario: si aggiunge not liskov
- **WHEN** una classe ha una domanda con esito `ok` e si aggiunge `not liskov` alla sua intestazione
- **THEN** la domanda torna aperta

#### Scenario: domande gia' scritte
- **WHEN** si ricompila con il compilatore nuovo un sorgente con una classe la cui domanda ha esito `ok`
- **THEN** la domanda resta `ok`
