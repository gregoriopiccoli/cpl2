# ipc-module Specification

## Purpose
Definisce il modulo nativo `ipc`: un programma offre i metodi dei suoi oggetti agli altri programmi dello stesso utente
sulla stessa macchina, con nomi e gruppi; come si chiamano, che cosa passa e come, quando le chiamate si eseguono, gli
errori del metodo e quelli della comunicazione, e che cosa succede quando un programma finisce.

## Requirements

### Requirement: Registrare un oggetto

`ipc.Register(name, obj, group := "")` SHALL offrire i metodi dell'istanza `obj` agli altri programmi dello stesso utente e dare un `ipc.Server`, o `nil` se il nome e' gia' usato da un server attivo, in qualunque gruppo. L'oggetto SHALL
restare registrato fino a `Unregister()` o alla fine del programma, anche se il `Server` non si conserva. Un valore che non e' un'istanza di una classe SHALL essere un errore.

#### Scenario: nome gia' usato
- **WHEN** si registra `conto` nel gruppo `a` e poi un altro oggetto con il nome `conto` nel gruppo `b`
- **THEN** la seconda `Register` da' `nil`

#### Scenario: non un'istanza
- **WHEN** si esegue `ipc.Register("x", 5)`
- **THEN** l'errore e' `Register: 5 is not an instance of a class`

### Requirement: Elenco dei server e gruppi

`ipc.Servers()` SHALL dare in ordine alfabetico i nomi dei server attivi dell'utente su questa macchina. Con `group` SHALL dare solo quelli registrati con quel gruppo; `group := ""` quelli senza gruppo.

#### Scenario: un gruppo
- **WHEN** sono registrati `conto` senza gruppo, `calc2` e `calc1` nel gruppo `calcoli`
- **THEN** `ipc.Servers()` e' `[calc1,calc2,conto]`, `ipc.Servers(group := "calcoli")` e' `[calc1,calc2]` e `ipc.Servers(group := "")` e' `[conto]`

#### Scenario: gruppo inesistente
- **WHEN** nessun server ha il gruppo `altro`
- **THEN** `ipc.Servers(group := "altro")` e' `[]`

### Requirement: Un programma finito non lascia server

I server di un programma finito SHALL sparire dall'elenco comunque sia finito, e il loro nome SHALL potersi registrare di nuovo.

#### Scenario: programma ucciso
- **WHEN** il programma che offre `conto` viene ucciso
- **THEN** `ipc.Servers()` non contiene `conto`, e un altro programma puo' registrarlo

### Requirement: Usare un oggetto remoto

`ipc.Object(name)` SHALL dare un `ipc.Proxy` collegato al server, o `nil` se non c'e'. Una chiamata `c.m(...)` SHALL eseguire il metodo `m` dell'oggetto registrato, anche ereditato, con argomenti per posizione, per nome e con `!`, e darne il
risultato.

#### Scenario: una chiamata
- **WHEN** un programma registra un conto con saldo 10 e un altro esegue `ipc.Object("conto").versa(50)`, dove `versa` da' il saldo
- **THEN** il risultato e' `60`

#### Scenario: server assente
- **WHEN** nessuno ha registrato `manca`
- **THEN** `ipc.Object("manca")` e' `nil`

### Requirement: Che cosa non si raggiunge da fuori

I metodi `local`, `Init` e `Done` SHALL non essere chiamabili da un `Proxy`, e i suoi attributi SHALL non essere assegnabili.

#### Scenario: metodo local
- **WHEN** si chiama con un `Proxy` di `conto` un metodo `local` di nome `x`
- **THEN** l'errore e' `ipc: conto: method 'x' not found`

### Requirement: Solo questa macchina

Un parametro `server` diverso da `nil`, `localhost` e `127.0.0.1` SHALL essere un errore. Un server SHALL accettare connessioni solo da questa macchina e solo da chi puo' leggere la cartella privata dell'utente.

#### Scenario: altra macchina
- **WHEN** si esegue `ipc.Servers("10.0.0.1")`
- **THEN** l'errore e' `Servers: only this machine is supported`

#### Scenario: chiave sbagliata
- **WHEN** un programma si collega alla porta di un server senza la sua chiave
- **THEN** la connessione viene chiusa e nessun metodo si esegue

### Requirement: Argomenti e risultati sono copie

Argomenti e risultati SHALL passare come copie, nel formato di `Save`. Due argomenti che sono lo stesso oggetto SHALL restarlo per il metodo. Un valore che non si puo' salvare e un argomento `@x` SHALL essere un errore per chi chiama.

#### Scenario: argomento modificato
- **WHEN** il metodo aggiunge un elemento all'array ricevuto
- **THEN** l'array di chi ha chiamato non cambia

#### Scenario: una referenza
- **WHEN** si chiama `c.versa(@x)`
- **THEN** l'errore e' `versa: a remote method cannot take a reference`

### Requirement: Un messaggio non carica moduli

Un'istanza ricevuta SHALL essere accettata solo se il modulo della sua classe e' gia' caricato; il modulo SHALL non essere caricato ne' eseguito a causa del messaggio.

#### Scenario: modulo non caricato
- **WHEN** un cliente passa un'istanza di `geo.punto` a un server che non ha importato `geo`
- **THEN** il cliente riceve un errore che contiene `module geo is not loaded`, e `geo` non viene eseguito dal server

### Requirement: Errori del metodo remoto

Un errore nel metodo remoto SHALL ripresentarsi a chi ha chiamato, sulla riga della chiamata, con lo stesso messaggio e, quando si puo' salvare, lo stesso valore. Il server SHALL continuare a servire.

#### Scenario: errore con un valore
- **WHEN** il metodo esegue `raise(fondi(3), "fondi insufficienti")` e la classe `fondi` e' nota ai due programmi
- **THEN** `catch (fondi e)` lo prende, con lo stesso messaggio

### Requirement: Errori di comunicazione

Una chiamata a un server chiuso, o che non risponde entro il `timeout` in millisecondi dato a `Object` (0 = nessun limite), SHALL essere un errore a runtime che comincia con `ipc: `. Dopo un tempo scaduto il `Proxy` SHALL restare usabile, e
la risposta arrivata tardi SHALL essere ignorata.

#### Scenario: server chiuso
- **WHEN** il server `conto` finisce e poi si chiama un suo metodo
- **THEN** l'errore e' `ipc: conto: the server is closed`

#### Scenario: tempo scaduto
- **WHEN** `versa` dura piu' del `timeout`
- **THEN** l'errore e' `ipc: conto.versa: timed out`, e la chiamata seguente riceve la propria risposta

### Requirement: ipc.Serve

`ipc.Serve()` SHALL servire le chiamate a tutti gli oggetti registrati, una alla volta, e finire quando non ne resta nessuno. `ipc.Serve(n)` SHALL finire anche dopo n millisecondi; `ipc.Serve(0)` SHALL servire quelle gia' arrivate e tornare. Il
risultato SHALL essere il numero di chiamate servite.

#### Scenario: due server nello stesso programma
- **WHEN** un programma registra `a` e `b` ed esegue una `ipc.Serve()`
- **THEN** le chiamate a tutti e due ricevono risposta

#### Scenario: fine
- **WHEN** un metodo fa `Unregister()` dell'ultimo server
- **THEN** chi ha chiamato riceve la risposta, e `ipc.Serve()` finisce

#### Scenario: niente di registrato
- **WHEN** si esegue `ipc.Serve()` senza server
- **THEN** torna subito `0`

### Requirement: Un cliente lento non ferma gli altri

Un cliente che spedisce una richiesta a meta', o che non legge la risposta, SHALL non impedire di servire gli altri.

#### Scenario: richiesta a meta'
- **WHEN** un cliente spedisce mezza richiesta e si ferma
- **THEN** le chiamate di un altro cliente ricevono risposta

### Requirement: Punti di attesa

Le chiamate SHALL essere servite solo durante `ipc.Serve` e durante l'attesa della risposta di una chiamata `ipc`, mai fra due istruzioni qualunque. `ipc.Serve` dentro un metodo che si sta servendo SHALL essere l'errore `Serve: already serving`.

#### Scenario: due programmi che si chiamano a vicenda
- **WHEN** il metodo `a.f` chiama `b.g` in un altro programma, e `b.g` chiama `a.h`
- **THEN** tutte e tre le chiamate finiscono

#### Scenario: il proprio oggetto
- **WHEN** un programma registra `conto` e chiama `ipc.Object("conto").versa(5)` senza `Serve`
- **THEN** la chiamata riceve risposta

#### Scenario: Serve dentro un metodo
- **WHEN** un metodo servito chiama `ipc.Serve(0)`
- **THEN** l'errore `Serve: already serving` arriva a chi ha chiamato il metodo

### Requirement: I timer durante ipc.Serve

Mentre `ipc.Serve` aspetta le chiamate, i timer scaduti SHALL scattare, fra una chiamata e l'altra. Non SHALL contare nel numero di chiamate servite.

#### Scenario: un server con un timer
- **WHEN** un programma con un timer da 100 millisecondi e un server registrato esegue `ipc.Serve(350)` e nessuno chiama
- **THEN** l'osservatore gira 3 volte e il risultato e' `0`
