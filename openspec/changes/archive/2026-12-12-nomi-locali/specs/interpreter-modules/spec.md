# Spec Delta

## ADDED Requirements

### Requirement: from rifiuta i nomi local
`from <modulo> import <nome>` SHALL fallire con `<nome> is local to module <modulo>` quando il modulo
dichiara `<nome>` come `local`; i nomi elencati prima di quello restano dichiarati, come per gli altri
errori di `from`.

#### Scenario: nome local
- **WHEN** il modulo `q1` dichiara `var int x := 5 local` e si esegue il modulo `m` con `from q1 import x`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:1: x is local to module q1`

#### Scenario: nome pubblico accanto
- **WHEN** il modulo `q1` dichiara `var int x := 5 local` e `var int y := 6`, e si esegue `from q1 import y`, `? y`
- **THEN** stampa `6`
