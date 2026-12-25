## ADDED Requirements

### Requirement: Le liste reads ? e modifies ?

`elaborate` SHALL sostituire il `?` di `reads ?` e `modifies ?` con la lista calcolata da `verify`, senza assistente, dopo i tipi e prima dei segni. In
`reads` SHALL non ripetere cio' che e' in `modifies`. Una lista che supera la larghezza della riga SHALL continuare sulla riga dopo con `\`. `--effects`
SHALL fare solo questo.

#### Scenario: due liste
- **WHEN** la firma e' `func int! f(int! n) reads ? modifies ?` e la funzione legge `totale` e incrementa `letti`
- **THEN** diventa `func int! f(int! n) reads totale modifies letti`

#### Scenario: nessuna variabile
- **WHEN** una proc con `modifies ?` non modifica variabili di moduli
- **THEN** la clausola diventa `modifies nil`

### Requirement: Una lista che non si conosce resta

Se `verify` non segue tutto il codice della funzione il `?` SHALL restare, con il motivo nel rapporto e uscita 1.

#### Scenario: chiamata di un valore
- **WHEN** una proc con `modifies ?` chiama una variabile `any`
- **THEN** il `?` resta e il rapporto dice `modifies ? of boh left: line 18: a call that verify does not follow`

### Requirement: Le liste e le domande

Riempire una lista SHALL non cambiare l'impronta delle domande `=?`.

#### Scenario: domanda nella stessa funzione
- **WHEN** una proc con `modifies ?` ha una domanda `=?` con un esito
- **THEN** dopo `elaborate --effects` l'esito non e' scaduto
