# Spec Delta

## ADDED Requirements

### Requirement: I parametri valore non cambiano la versione del p-code
La forma dell'operando di `GENERIC_CLASS` e `GENERIC_FUNC` per un parametro valore
(change parametri-valore) SHALL lasciare invariata la versione del p-code: un `.pcd` 0.0.2 scritto
prima non la contiene e si esegue come prima. Un sorgente senza parametri valore SHALL produrre lo
stesso p-code, byte per byte, di prima della change.

#### Scenario: un p-code compilato prima
- **WHEN** si esegue senza ricompilare un `.pcd` 0.0.2 compilato prima della change con una classe generica e una func generica istanziate
- **THEN** il programma si esegue come prima, con la stessa uscita

#### Scenario: fixture invariate
- **WHEN** si compila ogni `.cpl` di `test/` con il compilatore di prima e con quello nuovo
- **THEN** i due `.pcd` di ogni sorgente sono identici, tranne quelli delle fixture nuove della change
