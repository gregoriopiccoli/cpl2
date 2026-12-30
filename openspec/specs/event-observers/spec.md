# event-observers Specification

## Purpose
Le proc che osservano un evento: la dichiarazione con `observer`, il collegamento che segue la variabile osservata, la firma, la durata, le derivate e le interfacce.

## Requirements

### Requirement: La dichiarazione di un osservatore

`observer x.evento`, dopo i modificatori della firma di una proc, SHALL farne un osservatore. In un metodo `x` SHALL essere un attributo della classe, proprio
o ereditato; in una proc del modulo una variabile del modulo o un modulo importato, anche con i punti (`observer geo.base.cambiato`). Una func, `observer` senza nome e un altro genere di nome SHALL essere
errori.

#### Scenario: un metodo
- **WHEN** `class Pannello` ha `var Termometro! t` e `proc aggiorna(int! v) observer t.cambiato`
- **THEN** la classe si dichiara senza errori

#### Scenario: una variabile del modulo in un metodo
- **WHEN** un metodo ha `observer m.cambiato`, con `m` variabile del modulo e non attributo
- **THEN** c'e' un errore che nomina `m`

### Requirement: Il tipo della variabile osservata

Il tipo dichiarato della variabile SHALL essere una classe, con o senza `!`, che ha un evento con quel nome. Altrimenti la dichiarazione SHALL fallire, anche
senza `-c`.

#### Scenario: un evento che non c'e'
- **WHEN** `Termometro` non ha `cambiata` e un metodo ha `observer t.cambiata`
- **THEN** la dichiarazione della classe fallisce con un errore che nomina `cambiata`

#### Scenario: un any
- **WHEN** l'attributo e' `var any t`
- **THEN** la dichiarazione della classe fallisce

### Requirement: Il collegamento segue la variabile

Assegnare la variabile osservata, in qualunque modo, SHALL scollegare l'osservatore dall'oggetto di prima e collegarlo al nuovo. Con `nil` SHALL non essere
collegato a niente. Riassegnare lo stesso oggetto SHALL non collegarlo due volte.

#### Scenario: un altro oggetto
- **WHEN** `p.t` passa da `a` a `b`, poi `a` e `b` emettono
- **THEN** il metodo di `p` gira solo per `b`

#### Scenario: assegnata da fuori
- **WHEN** il programma, fuori dalla classe, esegue `p.t := b`
- **THEN** `p` osserva `b`

### Requirement: Una variabile osservata non si passa per riferimento

`@x` con `x` osservata, un `for` che la usa come variabile e la scrittura di un attributo osservato attraverso la classe (`C.x := v`) SHALL essere errori.

#### Scenario: passata con @
- **WHEN** una proc del modulo osserva `t.cambiato` e il modulo chiama `p(@t)`
- **THEN** c'e' un errore che nomina `t`

### Requirement: La firma di un osservatore

I parametri dell'osservatore SHALL corrispondere per posizione a quelli dell'evento, con un tipo uguale o piu' largo e `@` dove l'evento ha `@`. SHALL poterne
tralasciare gli ultimi; quelli in piu' SHALL avere un default. Altrimenti la dichiarazione SHALL fallire.

#### Scenario: senza parametri
- **WHEN** `event chiusura(bool!@ annulla)` e un metodo e' `proc registra() observer w.chiusura`
- **THEN** la classe si dichiara e `registra` gira a ogni emissione

#### Scenario: un tipo diverso
- **WHEN** `event cambiato(int! nuovo)` e un metodo e' `proc aggiorna(str! v) observer t.cambiato`
- **THEN** la dichiarazione della classe fallisce

### Requirement: Un osservatore collegato resta vivo

Finche' un osservatore e' collegato e l'oggetto osservato e' raggiungibile, l'osservatore SHALL non essere rilasciato.

#### Scenario: nessun altro riferimento
- **WHEN** il programma crea `Pannello(t)` senza tenerlo, il GC passa, e poi `t` emette
- **THEN** il metodo del pannello gira

### Requirement: Eventi, derivate e interfacce

Una derivata SHALL ereditare eventi e osservatori. Ridefinito, un osservatore SHALL restare collegato con il corpo nuovo. Un evento SHALL non potersi
ridefinire. Una classe che dichiara `<I>` SHALL dichiarare gli eventi esposti di `I`, che un delegato non inoltra.

#### Scenario: un osservatore ridefinito
- **WHEN** `class Grande(Pannello)` ridefinisce `aggiorna` e il termometro di un `Grande` emette
- **THEN** gira l'`aggiorna` di `Grande`, una volta

#### Scenario: un decoratore
- **WHEN** `class Cornice <Finestra>` ha `var Finestra! f delegate` e non dichiara l'evento `chiusura` di `Finestra`
- **THEN** la dichiarazione della classe fallisce con un errore che nomina `chiusura`
