# Spec Delta

## MODIFIED Requirements

### Requirement: Firme ed errori dei metodi di dict

I metodi di `dict` SHALL seguire il protocollo dei metodi built-in e stamparsi con la loro firma
(per esempio `<func any dict.Get(any! key, any fallback) -- built-in>`). Una chiave `nil` SHALL
essere rifiutata come ogni argomento di tipo `T!`. Un nome che non è un metodo SHALL fallire con
`dict: method '<nome>' not found`. I valori aggiunti o restituiti non si controllano rispetto al
tipo dichiarato dei valori del dict.

#### Scenario: stampa
- **WHEN** il programma esegue `var dict[int] d := {}` e `? d.Get`
- **THEN** stampa `<func any dict.Get(any! key, any fallback) -- built-in>`

#### Scenario: chiave nil
- **WHEN** il programma esegue `var dict[int] d := {}` e `? d.Has(nil)`
- **THEN** l'esecuzione fallisce con `Has: key: value nil is not compatible with type any!`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `var dict[int] d := {}` e `? d.Pippo()`
- **THEN** l'esecuzione fallisce con `dict: method 'Pippo' not found`
