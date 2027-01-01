## MODIFIED Requirements

### Requirement: Registrare un oggetto

`ipc.Register(name, obj, group := "", multithread, threads)` SHALL offrire i metodi dell'istanza `obj` agli altri programmi dello stesso utente e dare un `ipc.Server`, o `nil` se il nome e' gia' usato da un server attivo, in qualunque gruppo. L'oggetto SHALL
restare registrato fino a `Unregister()` o alla fine del programma, anche se il `Server` non si conserva. Un valore che non e' un'istanza di una classe SHALL essere un errore.

#### Scenario: nome gia' usato
- **WHEN** si registra `conto` nel gruppo `a` e poi un altro oggetto con il nome `conto` nel gruppo `b`
- **THEN** la seconda `Register` da' `nil`

#### Scenario: non un'istanza
- **WHEN** si esegue `ipc.Register("x", 5)`
- **THEN** l'errore e' `Register: 5 is not an instance of a class`

### Requirement: ipc.Serve

`ipc.Serve()` SHALL servire le chiamate a tutti gli oggetti registrati e finire quando non ne resta nessuno. Le chiamate agli oggetti registrati senza thread SHALL eseguirsi una alla volta. `ipc.Serve(n)` SHALL finire anche dopo n millisecondi;
`ipc.Serve(0)` SHALL servire quelle gia' arrivate e tornare. Il risultato SHALL essere il numero di chiamate servite.

#### Scenario: due server nello stesso programma
- **WHEN** un programma registra `a` e `b` ed esegue una `ipc.Serve()`
- **THEN** le chiamate a tutti e due ricevono risposta

#### Scenario: fine
- **WHEN** un metodo fa `Unregister()` dell'ultimo server
- **THEN** chi ha chiamato riceve la risposta, e `ipc.Serve()` finisce

#### Scenario: niente di registrato
- **WHEN** si esegue `ipc.Serve()` senza server
- **THEN** torna subito `0`

### Requirement: Punti di attesa

Le chiamate SHALL partire solo durante `ipc.Serve` e durante l'attesa della risposta di una chiamata `ipc`, mai fra due istruzioni qualunque; quelle partite in un thread proseguono da sole. `ipc.Serve` dentro un metodo servito nel thread principale SHALL essere l'errore `Serve: already serving`.

#### Scenario: due programmi che si chiamano a vicenda
- **WHEN** il metodo `a.f` chiama `b.g` in un altro programma, e `b.g` chiama `a.h`
- **THEN** tutte e tre le chiamate finiscono

#### Scenario: il proprio oggetto
- **WHEN** un programma registra `conto` e chiama `ipc.Object("conto").versa(5)` senza `Serve`
- **THEN** la chiamata riceve risposta

#### Scenario: Serve dentro un metodo
- **WHEN** un metodo servito chiama `ipc.Serve(0)`
- **THEN** l'errore `Serve: already serving` arriva a chi ha chiamato il metodo

## ADDED Requirements

### Requirement: Una chiamata, un thread

Con `multithread := true` ogni chiamata all'oggetto SHALL eseguirsi in un thread, senza un massimo. Il metodo SHALL seguire le regole dei thread: del modulo vede le costanti e, dentro `own`, le variabili `shared`.

#### Scenario: due chiamate lente
- **WHEN** due clienti chiamano insieme un metodo che dura 300 millisecondi, di un oggetto registrato con `multithread := true`
- **THEN** tutti e due hanno la risposta in meno di 600 millisecondi

#### Scenario: una variabile normale
- **WHEN** il metodo usa una variabile del modulo che non e' ne' costante ne' `shared`
- **THEN** il cliente riceve l'errore che ha un thread, e il server continua a servire

### Requirement: Il massimo di chiamate insieme

Con `threads := n` le chiamate a quel server SHALL eseguirsi in thread, al massimo `n` insieme; le altre SHALL aspettare in ordine di arrivo. Il massimo SHALL valere per il singolo server. `threads` SHALL bastare senza `multithread`.

#### Scenario: piu' clienti che posti
- **WHEN** sei clienti chiamano insieme un metodo di un oggetto registrato con `threads := 2`
- **THEN** ricevono tutti la risposta, e non girano mai piu' di due chiamate insieme

#### Scenario: due server
- **WHEN** `a` e `b` sono registrati con `threads := 1` e una chiamata ad `a` e' in corso
- **THEN** una chiamata a `b` parte subito

### Requirement: Valori sbagliati di threads

`threads` minore di 1 SHALL essere l'errore `Register: threads must be at least 1`. `threads` insieme a `multithread := false` SHALL essere l'errore `Register: threads needs multithread`.

#### Scenario: zero
- **WHEN** si esegue `ipc.Register("x", o, threads := 0)`
- **THEN** l'errore e' `Register: threads must be at least 1`

#### Scenario: in contraddizione
- **WHEN** si esegue `ipc.Register("x", o, multithread := false, threads := 4)`
- **THEN** l'errore e' `Register: threads needs multithread`

### Requirement: Un oggetto const per i thread

Con `multithread := true` o con `threads` l'oggetto SHALL essere `const`; altrimenti `Register` SHALL dare l'errore `Register: with multithread the object must be const` e non registrare niente.

#### Scenario: oggetto modificabile
- **WHEN** un programma ha `var Conto! c := Conto()` ed esegue `ipc.Register("conto", c, multithread := true)`
- **THEN** l'errore e' `Register: with multithread the object must be const`

#### Scenario: oggetto costante
- **WHEN** la dichiarazione e' `const Conto! c := Conto()`
- **THEN** `Register` da' un `ipc.Server`

### Requirement: Serve aspetta le chiamate partite

Allo scadere del tempo `ipc.Serve` SHALL non far partire altre chiamate, e SHALL tornare quando quelle gia' partite nei thread hanno finito e risposto.

#### Scenario: tempo scaduto durante una chiamata
- **WHEN** `ipc.Serve(100)` ha fatto partire in un thread una chiamata che dura 300 millisecondi
- **THEN** il cliente riceve la risposta e `ipc.Serve` da' `1`

### Requirement: Unregister con chiamate nei thread

`Unregister()` SHALL potersi chiamare anche da un thread. Le chiamate gia' partite SHALL finire e rispondere; quelle che aspettano un posto SHALL dare al cliente `ipc: <nome>: the server is closed`.

#### Scenario: un metodo ferma il server
- **WHEN** un metodo servito in un thread fa `Unregister()` dell'unico server
- **THEN** chi ha chiamato riceve la risposta, e `ipc.Serve()` finisce

### Requirement: Fine del programma con chiamate in corso

Un programma che finisce bene SHALL aspettare le chiamate partite nei thread e spedirne le risposte. Se si ferma per un errore, quelle chiamate SHALL essere fermate e i clienti SHALL ricevere `ipc: <nome>: the server is closed`.

#### Scenario: fine normale
- **WHEN** il programma arriva in fondo mentre una chiamata gira in un thread
- **THEN** il cliente riceve la risposta
