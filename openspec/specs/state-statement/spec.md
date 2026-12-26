# state-statement Specification

## Purpose
Definire l'istruzione `state <oggetto>.<Stato>`: come si riconosce senza riservare la parola `state`, quali stati accetta, quando si ferma e con quali messaggi.

## Requirements

### Requirement: state controlla lo stato di un oggetto

`state <oggetto>.<Stato>` SHALL non fare niente se l'oggetto e' in quello stato, e SHALL essere un errore a runtime sulla riga dell'istruzione altrimenti. E' un contratto: SHALL valere solo quando si controllano i contratti (capability `runtime-checks`).

#### Scenario: oggetto nello stato
- **WHEN** `f` e' un'istanza con lo stato `Opened` vero e il programma esegue `state f.Opened`
- **THEN** il programma continua

#### Scenario: oggetto in un altro stato
- **WHEN** `f` e' un'istanza di `m.File` chiusa
- **THEN** l'errore e' `state: f is not in state m.File.Opened`

#### Scenario: nil
- **WHEN** `f` e' `nil`
- **THEN** l'errore e' `state: f is nil`

### Requirement: Piu' stati in un'istruzione

`state` SHALL accettare piu' coppie separate da virgole, controllate nell'ordine in cui sono scritte.

#### Scenario: il secondo fallisce
- **WHEN** `f` e' aperto, `g` e' chiuso e il programma esegue `state f.Opened, g.Opened`
- **THEN** l'errore nomina `g`

### Requirement: state accetta solo stati

Un nome che non e' uno stato della classe dell'oggetto, e un valore che non puo' averne, SHALL essere un errore a runtime.

#### Scenario: nome sbagliato
- **WHEN** la classe `m.File` non ha uno stato `Opend` e il programma esegue `state f.Opend`
- **THEN** l'errore e' `state: class m.File has no state Opend`

#### Scenario: un intero
- **WHEN** `f` vale `5`
- **THEN** l'errore e' `state: f has no states: 5`

### Requirement: Le chiamate in uno state sono pure

Una chiamata a una funzione non pura nell'oggetto di uno `state` SHALL essere l'errore `<f> is not pure`.

#### Scenario: func non pura
- **WHEN** `apri` non e' `pure` e il programma esegue `state apri().Opened`
- **THEN** l'errore e' `apri is not pure`

### Requirement: state non e' una parola riservata

`state` SHALL essere il comando solo a inizio istruzione, o dopo `switch`, e solo se la parola seguente sulla stessa riga e' un nome, `this`, `thismodule` o `result`. Altrove SHALL essere un nome come gli altri.

#### Scenario: variabile di nome state
- **WHEN** il sorgente contiene `var any state := [1]`, `state[0] := 5`, `state.Append(6)` e `? state`
- **THEN** compila e stampa `[5,6]`

#### Scenario: switch su una variabile di nome state
- **WHEN** `state` vale `7` e il sorgente contiene `switch state mod 2` con `case 1`
- **THEN** si esegue il ramo `case 1`

#### Scenario: una variabile state che e' un oggetto
- **WHEN** la variabile `state` contiene un'istanza aperta e il programma esegue `state state.Opened`
- **THEN** il programma continua

### Requirement: Un messaggio in state

`state <voci> : <espressione>` SHALL usare il testo dell'espressione come messaggio, `state: <testo>`, quando l'oggetto di una voce non e' nello stato o e' `nil`. Il messaggio SHALL essere uno solo, dopo l'ultima voce, e valere per tutte. Le chiamate che contiene SHALL essere pure. Gli errori di un nome che non e' uno stato, o di un valore che non ne ha, SHALL restare quelli senza messaggio.

#### Scenario: stato diverso
- **WHEN** `f` e' chiuso e si esegue `state f.Opened : "lo stato non e' quello atteso!"`
- **THEN** l'errore e' `state: lo stato non e' quello atteso!`

#### Scenario: piu' voci
- **WHEN** `a` e' aperto, `b` e' `nil` e si esegue `state a.Opened, b.Opened : "non pronti"`
- **THEN** l'errore e' `state: non pronti`

#### Scenario: nome sbagliato
- **WHEN** la classe `m.File` non ha uno stato `Opend` e si esegue `state f.Opend : "x"`
- **THEN** l'errore e' `state: class m.File has no state Opend`
