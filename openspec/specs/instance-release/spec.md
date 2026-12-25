# instance-release Specification

## Purpose
Definire il metodo speciale `Done` delle classi: quando si esegue al rilascio di un'istanza, una volta sola, che cosa succede ai suoi errori e alla fine del programma.

## Requirements

### Requirement: Done si esegue quando l'istanza viene rilasciata

Un metodo `proc Done()` SHALL essere eseguito dall'interprete dopo che il garbage collector ha scoperto che l'istanza non e' piu' raggiungibile, prima di liberarla. Gli attributi SHALL
essere ancora leggibili. Il momento e l'ordine fra piu' istanze non SHALL essere garantiti.

#### Scenario: istanze abbandonate
- **WHEN** un ciclo crea e abbandona 20000 istanze di una classe il cui `Done` aumenta un contatore del modulo
- **THEN** alla fine del ciclo il contatore e' maggiore di 0

#### Scenario: istanza ancora in uso
- **WHEN** un'istanza e' in una variabile del modulo mentre il ciclo crea altri 20000 oggetti
- **THEN** il suo `Done` non viene eseguito durante il ciclo

### Requirement: Dove gira un Done automatico

Un `Done` automatico SHALL partire solo all'inizio di una riga del programma, mai a meta' di un'operazione, e non SHALL partire mentre ne gira un altro.

#### Scenario: raccolta dentro un'espressione
- **WHEN** la raccolta parte mentre si costruisce un array con una comprensione
- **THEN** l'array risulta completo e il `Done` gira a una riga successiva

### Requirement: Done si esegue una volta sola

Per ogni istanza il corpo di `Done` SHALL essere eseguito al massimo una volta. `o.Done()` SHALL eseguirlo subito; una chiamata successiva non SHALL fare niente, e il garbage collector non
SHALL ripeterlo.

#### Scenario: chiamata a mano
- **WHEN** `Done` stampa `chiuso` e il programma esegue `o.Done()` due volte e poi finisce
- **THEN** `chiuso` viene stampato una volta

#### Scenario: versione della base
- **WHEN** `Done` della derivata chiama `inherited()`
- **THEN** il corpo di `Done` della base viene eseguito

### Requirement: Done alla fine del programma

Alla fine del programma, anche dopo un errore non preso, SHALL essere eseguito il `Done` di ogni istanza che non l'ha ancora eseguito, con i moduli ancora disponibili. Un'istanza creata
durante questa fase non SHALL eseguirlo.

#### Scenario: istanza rimasta in una variabile
- **WHEN** il programma finisce con un'istanza in una variabile del modulo e il suo `Done` stampa `via`
- **THEN** `via` e' l'ultima riga stampata

#### Scenario: Done che crea un'istanza
- **WHEN** `Done` crea un'altra istanza della stessa classe
- **THEN** il programma finisce

### Requirement: Solo le istanze costruite

Un'istanza SHALL avere diritto a `Done` dalla fine della sua costruzione: se `Init` fallisce, `Done` non SHALL essere eseguito. Le copie di `Clone()` e le istanze lette con `Retrieve`
SHALL avere il loro.

#### Scenario: Init che fallisce
- **WHEN** `Init` esegue `raise("no")` e il chiamante prende l'errore
- **THEN** `Done` non viene eseguito

#### Scenario: copia
- **WHEN** un programma crea un'istanza, ne fa `Clone()` e finisce
- **THEN** `Done` viene eseguito due volte

### Requirement: Errori in Done

Un errore in un `Done` automatico SHALL essere scritto su stderr come `<modulo>:<riga>: Done of <classe>: <messaggio>`; il programma SHALL continuare con lo stesso codice d'uscita. In una chiamata
`o.Done()` l'errore SHALL arrivare a chi chiama.

#### Scenario: errore automatico
- **WHEN** alla fine del programma `Done` di `m.C` esegue `1 div 0` alla riga 4
- **THEN** su stderr c'e' `m:4: Done of m.C: integer division by zero` e il codice d'uscita e' 0

### Requirement: Done e gli invarianti

All'uscita di `Done` gli invarianti della classe non SHALL essere controllati.

#### Scenario: risorsa lasciata
- **WHEN** la classe ha `invariant f <> nil` e `Done` esegue `f := nil`
- **THEN** `o.Done()` non da' errori

### Requirement: La forma di Done

`Done` SHALL essere una proc senza parametri, non generica: altrimenti la chiusura della classe SHALL fallire con `class <m>.C: Done must be a proc with no parameters` o `class <m>.C: Done cannot be generic`.
Dentro un `with` della classe SHALL essere l'errore di compilazione `Done cannot be inside a with`.

#### Scenario: con un parametro
- **WHEN** una classe `C` del modulo `m` dichiara `proc Done(int x)`
- **THEN** l'errore e' `class m.C: Done must be a proc with no parameters`

### Requirement: Nessun costo senza Done

Un programma senza classi con `Done` non SHALL eseguire istruzioni in piu' per riga, chiamata o assegnazione.

#### Scenario: misura
- **WHEN** si misura `fib(22)` con callgrind prima e dopo
- **THEN** la differenza e' solo quella dell'avvio
