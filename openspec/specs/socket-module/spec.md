# socket-module Specification

## Purpose
Definisce il modulo nativo `socket`: connessioni TCP fra programmi, sulla stessa macchina o in rete, con il tipo
`Socket` e i suoi quattro stati, lo scambio di messaggi e di testo libero, i tempi massimi, la differenza fra gli
errori del programma e quelli della rete, e la ricerca dei nomi delle macchine.

## Requirements

### Requirement: Il modulo socket e il tipo Socket

`import socket` SHALL dare il tipo `socket.Socket` e le funzioni `GetHost`, `GetHostByName` e `GetHostByAddr`. `socket.Socket()` SHALL creare un socket chiuso. Un socket non piu' raggiungibile SHALL essere
chiuso quando il GC lo libera.

#### Scenario: appena creato
- **WHEN** il programma esegue `? socket.Socket()`
- **THEN** stampa `<Socket closed>`

### Requirement: Gli stati di un Socket

Un `Socket` SHALL essere sempre in uno solo degli stati `Closed`, `Bound`, `Listening` e `Connected`, che si leggono come `bool`, si usano in `state` e `switch state` e sono tipi (`socket.Socket.Connected`).

#### Scenario: da chiuso ad ascolto
- **WHEN** `s.Bind(0)` e poi `s.Listen()` riescono
- **THEN** `s.Listening` e' `true` e gli altri tre stati sono `false`

### Requirement: Un metodo nello stato sbagliato

Un metodo chiamato in uno stato che non lo ammette SHALL dare un errore a runtime che nomina il metodo e lo stato mancante.

#### Scenario: Accept senza Listen
- **WHEN** il programma chiama `Accept()` su un socket chiuso
- **THEN** l'errore e' `Accept: the socket is not listening`

### Requirement: Errori della rete

Un'operazione non riuscita per colpa della rete SHALL dare `false` o `nil`, senza errore a runtime, e il motivo SHALL stare in `Error`. Dopo un `Bind` o un `Connect` non riuscito il socket SHALL essere `Closed`.

#### Scenario: nessuno ascolta
- **WHEN** `s.Connect("127.0.0.1", p)` e nessun programma ascolta sulla porta `p`
- **THEN** il risultato e' `false`, `s.Closed` e' `true` e `s.Error` non e' vuoto

### Requirement: Bind

`Bind(port := 50001, address := "127.0.0.1")` SHALL associare il socket a una porta, per default raggiungibile solo dallo stesso computer. Con la porta 0 il sistema SHALL sceglierne una libera, che si legge in `Port`.

#### Scenario: porta scelta dal sistema
- **WHEN** `s.Bind(0)` riesce
- **THEN** `s.Port` e' maggiore di 0

#### Scenario: porta occupata
- **WHEN** due socket chiamano `Bind` sulla stessa porta e il primo e' in ascolto
- **THEN** il secondo `Bind` da' `false`

### Requirement: Listen, Accept e Connect

`Listen(conn := 1)` SHALL mettere in ascolto un socket `Bound`. `Accept()` SHALL aspettare una connessione e dare un nuovo `Socket` `Connected`, il cui `Addr` e' l'indirizzo di chi chiama. `Connect(server, port := 50001)`
SHALL collegare un socket chiuso a un server.

#### Scenario: client e server nello stesso programma
- **WHEN** `s` ascolta, `c.Connect("127.0.0.1", s.Port)` riesce e poi il programma esegue `a := s.Accept()`
- **THEN** `a` e `c` sono `Connected` e `a.Addr` e' `127.0.0.1`

### Requirement: Messaggi con Send e Recv

`Send(data)` SHALL spedire il testo seguito da un byte 0. `Recv()` SHALL dare un messaggio alla volta, comunque i byte siano arrivati, e `nil` quando la connessione e' finita.

#### Scenario: due messaggi arrivati insieme
- **WHEN** un lato esegue `Send("uno")` e `Send("due")` e l'altro chiama due volte `Recv()`
- **THEN** riceve `uno` e poi `due`

#### Scenario: messaggio tagliato
- **WHEN** arriva `abcdef` e il programma chiama `Recv(3)`
- **THEN** il risultato e' `abc`, e il `Recv` seguente da' il messaggio dopo

#### Scenario: carattere 0 nel testo
- **WHEN** il programma chiama `Send(Chr(0))` su un socket connesso
- **THEN** l'errore e' `Send: the text contains a 0 character`

#### Scenario: connessione chiusa a meta' messaggio
- **WHEN** l'altro lato chiude dopo una parte di messaggio senza il byte 0
- **THEN** `Recv()` da' `nil` e `Error` non e' vuoto

### Requirement: Testo senza byte 0

`Write(text := "", newline := true)` SHALL spedire il testo seguito da `\n`, e solo il testo se `newline` e' `false`. `ReadLine()` SHALL dare la riga seguente senza l'a capo, `Read(count)` fino a `count` byte, `ReadAll()` tutto fino alla chiusura; ognuno `nil` se la connessione e' finita e non
c'e' piu' niente da leggere.

#### Scenario: righe
- **WHEN** arrivano `GET / HTTP/1.0`, `\r\n` e una riga vuota
- **THEN** `ReadLine()` da' `GET / HTTP/1.0` e poi `""`

#### Scenario: a capo
- **WHEN** un lato esegue `Write("a", false)`, `Write("b")` e `Write("c")`
- **THEN** l'altro legge con `ReadLine()` `ab` e poi `c`

### Requirement: Messaggi troppo lunghi

Una riga o un messaggio oltre 16 MB SHALL dare un errore a runtime e interrompere la connessione; il socket resta `Connected` fino a `Close()`.

#### Scenario: niente terminatore
- **WHEN** arrivano piu' di 16 MB senza un byte 0 e il programma chiama `Recv()`
- **THEN** l'errore e' `Recv: the message is too long`, e il `Recv()` seguente da' `nil`

### Requirement: Tempo massimo

`SetTimeout(milliseconds)` SHALL limitare la durata di ogni operazione seguente; 0, il default, SHALL togliere il limite. Allo scadere il risultato SHALL essere `false` o `nil` e `TimedOut` `true`.

#### Scenario: nessuno chiama
- **WHEN** dopo `s.SetTimeout(50)` il programma chiama `s.Accept()` e non arriva nessuno
- **THEN** il risultato e' `nil`, `s.TimedOut` e' `true` e `s` ascolta ancora

#### Scenario: messaggio in ritardo
- **WHEN** un `Recv()` scade con mezzo messaggio arrivato, e poi arriva il resto
- **THEN** il `Recv()` seguente da' il messaggio intero

#### Scenario: scrittura scaduta
- **WHEN** un `Send` scade prima di aver spedito tutto
- **THEN** il risultato e' `false`, e lo e' anche quello del `Send` seguente

### Requirement: Nomi e indirizzi

`GetHost()` SHALL dare il nome del computer, `GetHostByName(name)` l'indirizzo IPv4 di un nome, `GetHostByAddr(addr)` il nome di un indirizzo; `nil` se non si trova.

#### Scenario: indirizzo gia' scritto
- **WHEN** il programma chiama `socket.GetHostByName("127.0.0.1")`
- **THEN** il risultato e' `127.0.0.1`

### Requirement: Un Socket non si salva

`Save` di un valore che contiene un `Socket` SHALL dare un errore e non scrivere niente. `Clone` SHALL condividere il socket.

#### Scenario: Save
- **WHEN** il programma salva un array che contiene un socket
- **THEN** l'errore comincia con `Save: cannot serialize <Socket`
