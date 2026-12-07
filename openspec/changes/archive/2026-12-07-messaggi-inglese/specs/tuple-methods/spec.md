# Spec Delta

## MODIFIED Requirements

### Requirement: Firme ed errori dei metodi di tuple

I metodi di `tuple` SHALL seguire il protocollo dei metodi built-in e stamparsi con la loro
firma (`<func int tuple.get_Len() -- built-in>`, `<func array[any] tuple.ToArray() -- built-in>`). Un nome
che non è un metodo SHALL fallire con `tuple: method '<nome>' not found`; `t.Len := x` SHALL fallire con `tuple: Len is read-only`.

#### Scenario: stampa
- **WHEN** il programma esegue `var tuple[int,int] t := |1,2|` e `? t.ToArray`
- **THEN** stampa `<func array[any] tuple.ToArray() -- built-in>`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `var tuple[int,int] t := |1,2|` e `? t.Append(3)`
- **THEN** l'esecuzione fallisce con `tuple: method 'Append' not found`
