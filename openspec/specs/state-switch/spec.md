# state-switch Specification

## Purpose
Definire `switch state <oggetto>`: come sceglie il ramo dallo stato dell'oggetto, il `case nil`, che cosa succede senza un ramo adatto e gli errori.

## Requirements

### Requirement: switch state sceglie il ramo dallo stato

`switch state <espr>` SHALL valutare l'espressione una volta ed eseguire il primo `case` che nomina uno stato in cui si trova l'oggetto. Un `case` SHALL poter elencare piu' stati.

#### Scenario: due stati
- **WHEN** `f` e' chiuso e ci sono `case Opened` e `case Closed`
- **THEN** si esegue solo il ramo `Closed`

#### Scenario: stati annidati
- **WHEN** `f` e' `Readable`, che e' dentro `Opened`, e `case Opened` viene prima di `case Readable`
- **THEN** si esegue il ramo `Opened`

#### Scenario: il ramo cambia lo stato
- **WHEN** il ramo `Opened` esegue `f.Close()` e dopo c'e' `case Closed`
- **THEN** il ramo `Closed` non si esegue

### Requirement: nil e nessuna corrispondenza

Un selettore `nil` SHALL corrispondere solo a `case nil`. Senza corrispondenze SHALL eseguirsi `else`, se c'e', altrimenti niente.

#### Scenario: nil senza case nil
- **WHEN** `f` e' `nil`, c'e' `case Opened` e c'e' un `else`
- **THEN** si esegue l'`else`

### Requirement: Errori di switch state

Un `case` con uno stato che la classe non ha SHALL essere un errore a runtime quando viene provato. Un selettore che non puo' avere stati SHALL essere un errore.

#### Scenario: nome sbagliato
- **WHEN** si prova `case Opend` su un'istanza di `m.File`
- **THEN** l'errore e' `switch state: class m.File has no state Opend`

#### Scenario: selettore senza stati
- **WHEN** il selettore vale `5`
- **THEN** l'errore e' `switch state: the value has no states: 5`

### Requirement: I case di switch state sono nomi

Un `case` di `switch state` SHALL contenere solo nomi senza punti o `nil`; altro SHALL essere un errore di sintassi. I rami SHALL essere blocchi.

#### Scenario: costante
- **WHEN** un `switch state` contiene `case 1`
- **THEN** il compilatore da' un errore di sintassi
