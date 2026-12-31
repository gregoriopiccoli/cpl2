## ADDED Requirements

### Requirement: Versione 5 per i generatori
Una libreria con un generatore tradotto SHALL dichiarare la versione 5 dell'interfaccia; le altre SHALL dichiarare la versione di prima. L'interprete SHALL accettare le versioni da 1 a 5.

#### Scenario: solo dove serve
- **WHEN** si generano due moduli `native auto` che usano oggetti, uno solo con un generatore
- **THEN** il suo raccordo dichiara la versione 5 e l'altro la 4
