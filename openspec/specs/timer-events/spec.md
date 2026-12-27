# timer-events Specification

## Purpose
La classe `time.Timer`, che emette l'evento `elapsed` a tempo: quando scatta, come si accende e si spegne, quanto vive.

## Requirements

### Requirement: Un timer emette elapsed

`time.Timer(interval)` SHALL creare un timer acceso, che emette l'evento `elapsed()` ogni `interval` millisecondi. Assegnare `interval` SHALL far ripartire il conto, e 0 SHALL spegnerlo. Un valore negativo SHALL essere un errore a runtime.

#### Scenario: scatti ripetuti
- **WHEN** un oggetto osserva `t.elapsed` con `t := time.Timer(100)` e il programma esegue `time.Sleep(350)`
- **THEN** l'osservatore gira 3 volte

#### Scenario: spento
- **WHEN** il programma esegue `t.interval := 0` e poi `time.Sleep(300)`
- **THEN** l'osservatore non gira e `t.Active()` e' `false`

### Requirement: Si scatta solo durante le attese

Un timer SHALL scattare solo durante `time.Sleep`, `term.Key` e `ipc.Serve`, mai fra due istruzioni qualunque. Gli scatti persi SHALL diventare uno solo.

#### Scenario: un calcolo lungo
- **WHEN** con un timer da 100 millisecondi un ciclo di calcolo dura un secondo, e poi si esegue `time.Sleep(10)`
- **THEN** l'osservatore non gira durante il ciclo, e gira una volta in `Sleep`

### Requirement: Piu' timer insieme

I timer scaduti SHALL scattare nell'ordine delle scadenze. Finche' un suo osservatore lavora un timer SHALL NOT scattare di nuovo, mentre gli altri continuano se l'osservatore aspetta.

#### Scenario: due timer
- **WHEN** due timer da 100 e 250 millisecondi partono insieme e si esegue `time.Sleep(320)`
- **THEN** scattano nell'ordine: primo, primo, secondo, primo

#### Scenario: un osservatore che aspetta
- **WHEN** l'osservatore di un timer da 100 millisecondi esegue `time.Sleep(350)`
- **THEN** quel timer non scatta durante l'attesa, un altro timer si'

### Requirement: Scattare una volta sola

Con `once := true` il timer SHALL scattare una volta e spegnersi. Quando l'osservatore gira il timer SHALL essere gia' spento, e l'osservatore SHALL poterlo riaccendere.

#### Scenario: un solo scatto
- **WHEN** `t := time.Timer(100, once := true)` e il programma esegue `time.Sleep(500)`
- **THEN** l'osservatore gira una volta e `t.Active()` e' `false`

### Requirement: Scattare a un'ora

`time.Timer(at := ora)` SHALL scattare la prima volta all'ora locale data, `clocktime` o `datetime`, e poi ogni `interval` se e' maggiore di 0. Un `clocktime` gia' passato SHALL valere per il giorno dopo; un `datetime` gia' passato SHALL scattare alla prima attesa.

#### Scenario: fra un secondo
- **WHEN** `t := time.Timer(at := time.DateTime().AddSeconds(1))` e il programma esegue `time.Sleep(1500)`
- **THEN** l'osservatore gira una volta

#### Scenario: un istante passato
- **WHEN** `t := time.Timer(at := #2020-01-01 10:00#)` e il programma esegue `time.Sleep(0)`
- **THEN** l'osservatore gira una volta

### Requirement: Un timer acceso resta vivo

Un timer acceso SHALL continuare a scattare anche se nessuna variabile lo tiene, finche' non si spegne. Alla fine del programma i timer accesi SHALL NOT farlo aspettare.

#### Scenario: nessuna variabile
- **WHEN** una func crea un oggetto con un timer acceso e ritorna senza conservarlo, e il programma esegue `time.Sleep(500)`
- **THEN** l'osservatore continua a girare

#### Scenario: fine del programma
- **WHEN** un programma crea `time.Timer(1000)` e finisce
- **THEN** l'interprete esce subito

### Requirement: Un errore nell'osservatore di un timer

Un errore non preso in un osservatore di `elapsed` SHALL arrivare a chi stava aspettando. Il timer SHALL restare acceso.

#### Scenario: try attorno a Sleep
- **WHEN** l'osservatore esegue `raise("no")` e `time.Sleep(500)` sta in un `try` con `catch (error e)`
- **THEN** il `catch` riceve l'errore, e una `Sleep` successiva fa scattare di nuovo il timer

### Requirement: Provare un timer

`t.Fire()` SHALL emettere `elapsed` subito, senza aspettare e senza cambiare la prossima scadenza. Una copia fatta con `Clone`, e un timer riletto con `Retrieve`, SHALL essere spenti.

#### Scenario: senza aspettare
- **WHEN** il programma esegue `t.Fire()` su un timer da un'ora
- **THEN** l'osservatore gira subito

#### Scenario: copia
- **WHEN** il programma esegue `u := t.Clone()` su un timer acceso
- **THEN** `u.interval` e' 0 e `t` resta acceso
