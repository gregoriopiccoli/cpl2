## ADDED Requirements

### Requirement: os.Error di ogni thread
`os.Error()` SHALL dare il motivo dell'ultima operazione del thread che la chiama.

#### Scenario: due thread
- **WHEN** un thread fallisce `os.Delete("manca")` e, prima che chiami `os.Error()`, un altro riesce in una copia
- **THEN** il primo riceve il motivo della sua `Delete`

### Requirement: Le pipe di un programma in thread diversi
Le pipe di uno stesso `Exec` SHALL poter essere usate da thread diversi, uno che scrive e uno che legge, senza bloccarsi qualunque sia la quantita' di dati.

#### Scenario: scrivere e leggere insieme
- **WHEN** un thread scrive 10 MB a `cat` e un altro ne legge l'uscita
- **THEN** il secondo riceve 10 MB uguali e tutti e due finiscono
