# Spec Delta

## ADDED Requirements

### Requirement: Un test completo gira nella directory temporanea

`runtest` SHALL eseguire l'interprete di ogni test completo con la directory temporanea del giro come
directory corrente, cosi' che i file che il programma crea con un percorso relativo finiscano li' e
vengano rimossi con essa. La directory di test e quella da cui si lancia `runtest` SHALL NOT ricevere
file scritti dai programmi.

#### Scenario: file scritto da un test
- **WHEN** un test completo scrive `prova.txt` con il modulo `file` e `runtest` termina
- **THEN** ne' la directory di test ne' la directory corrente di `runtest` contengono `prova.txt`
