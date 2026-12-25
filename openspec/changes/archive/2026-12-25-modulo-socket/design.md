## Context

Letti il 2026-12-25 `socketcpl.cpp`, `socket.cpp` e `cplbuiltin.cpp` del vecchio cpl e la guida. Il protocollo: `Send` spedisce il testo UTF-8 piu' un byte 0; `Recv` legge finche' l'ultimo byte ricevuto e' 0,
poi taglia a `len`. `Bind`, `Listen`, `Connect` e `Send` tornano un `bool`. Nessun tempo massimo. Solo IPv4.

## Decisions

### Struttura

- **D1. Un file a parte, compilato a parte.** `rete.cpp` contiene le chiamate di sistema e lavora solo su byte; `rete.h` dichiara le sue funzioni senza includere intestazioni di sistema. Due motivi: le macro di
  `winsock2.h` non entrano in `interpreter.cpp`, e il codice nuovo non cambia le scelte di inlining su `run()`. Non tocca oggetti cpl2, quindi il futuro thread della rete (`parllelism.cpl` 12.4, passo 1) lo
  potra' usare cosi' com'e'. I comandi che compilano `interpreter.cpp` (`Makefile`, `verify_test.sh`, i commenti dei programmi casuali, `AGENTS.md`) aggiungono `rete.cpp`.
- **D2. Il tipo.** `socket.Socket` e' costruito come `file.File`: `socketObj` con i metodi `NATIVE_METHODS(Socket)`, creato chiuso da `socket.Socket()`. Il distruttore chiude il socket, quindi il GC lo libera;
  per chiuderlo in un momento preciso c'e' `Close()`. `Clone` lo condivide, `Save` lo rifiuta. Si stampa `<Socket closed>`, `<Socket bound 127.0.0.1:50001>`, `<Socket listening 127.0.0.1:50001>`,
  `<Socket connected 127.0.0.1:50001>`.
- **D3. Non puro.** Funzioni e metodi non sono puri, come quelli di `file`.

### Stati ed errori

- **D4. Gli stati.** `Closed` (appena creato, o dopo `Close`), `Bound`, `Listening`, `Connected`: sempre uno solo. Sono accessori e tipi, come quelli di un `File`. Se l'altro lato chiude, il socket resta
  `Connected` fino a `Close()`: ci possono essere ancora dati da leggere. Lo stato cambia solo con `Bind`, `Listen`, `Connect` e `Close`: anche una connessione interrotta (D12, D13) resta `Connected` finche' non la si chiude.
- **D5. Due generi di errore.** Uso sbagliato (un metodo nello stato sbagliato, una porta fuori da 0-65535) e' un errore a runtime: `Accept: the socket is not listening`. Cio' che dipende dalla rete no: `bool`
  `false` o `nil`, come nel vecchio cpl, e il motivo si legge in `s.Error` (il testo del sistema operativo, `""` se l'ultima operazione e' riuscita). Dopo un `Bind` o un `Connect` non riuscito il socket e' `Closed`,
  quindi chi non guarda il risultato si ferma al metodo dopo, con un messaggio chiaro.

### Metodi

- **D6. `Bind(int! port := 50001, str! address := "127.0.0.1")`** -> `bool`, da `Closed`. `"0.0.0.0"` ascolta su tutte le reti: bisogna scriverlo. Porta 0: la sceglie il sistema e si legge in `s.Port`. Su Linux
  `SO_REUSEADDR`, su Windows `SO_EXCLUSIVEADDRUSE` (li' `SO_REUSEADDR` lascerebbe prendere la porta a un altro programma).
- **D7. `Listen(int! conn := 1)`** -> `bool`, da `Bound`. **`Accept()`** -> `Socket` connesso o `nil`, da `Listening`; il nuovo socket eredita il tempo massimo.
- **D8. `Connect(str! server, int! port := 50001)`** -> `bool`, da `Closed`.
- **D9. Messaggi.** `Send(str! data)` -> `bool`: tutti i byte piu' uno 0; un testo che contiene un carattere 0 e' un errore (`Send: the text contains a 0 character`). `Recv(int len)` -> `str` o `nil`: un messaggio
  solo; quello che arriva dopo resta per la lettura seguente. Con `len` il testo si taglia a `len` caratteri, come nel vecchio cpl.
- **D10. Testo e byte.** `Write(str! text)` -> `bool`; `ReadLine()` -> la riga senza `\n` e senza un `\r` prima; `Read(int! count)` aspetta `count` **byte** (i protocolli contano in byte), o meno se la connessione
  finisce; `ReadAll()` fino alla chiusura. `nil` se non c'e' piu' niente. `Read` puo' tagliare un carattere a meta': lo dice il manuale.
- **D11. La fine a meta'.** Un messaggio o una riga senza il suo terminatore quando l'altro lato chiude: `ReadLine` la da' (come l'ultima riga di un file); `Recv` da' `nil` e scrive `Error`, perche' il messaggio e'
  incompleto.
- **D12. Limite.** Un messaggio o una riga oltre 16 MB sono un errore (`Recv: the message is too long`) e la connessione si interrompe: chi sta dall'altra parte non deve poter riempire la memoria.
  `Read` ha gia' il limite scritto da chi la chiama; `ReadAll` non ne ha, e il manuale lo dice.
- **D13. `SetTimeout(int! milliseconds)`**: il tempo massimo di ogni operazione, 0 = nessuno (il default, come nel vecchio cpl). Allo scadere: `false` o `nil`, e `s.TimedOut` e' `true`. Una lettura scaduta non perde
  i byte gia' arrivati. Un `Send` o un `Write` scaduto interrompe la connessione, perche' l'altro lato avrebbe mezzo messaggio: le scritture seguenti danno `false`, le letture `nil`. La ricerca del nome di un server non rispetta il tempo massimo.
- **D14. `Addr` e `Port`.** `Addr`: l'indirizzo dell'altro lato, `""` se non connesso. `Port`: la porta locale, 0 se chiuso.
- **D15. Dettagli di sistema.** Un'interruzione (`EINTR`) si riprova; scrivere a chi ha chiuso non ferma il processo (`MSG_NOSIGNAL`); i socket non passano ai processi figli (`--jit` lancia il compilatore); `TCP_NODELAY`
  acceso, perche' `ipc` scambiera' messaggi piccoli; `WSAStartup` alla prima operazione.

### Il resto

- **D16. Funzioni.** `GetHost()`, `GetHostByName(str! name)`, `GetHostByAddr(str! addr)` -> `str` o `nil`. Solo IPv4, come prima.
- **D17. `verify`.** Le firme in `testiFirme`. Lo stato e' la funzione `modo(id, versione)` usata per i `File`, con valori suoi. `Bind` e `Connect` legano lo stato nuovo al loro risultato: dopo `if s.Bind(1234)` il socket
  e' `Bound`, nell'`else` e' `Closed`. Obblighi `pre of Socket.Accept` e simili. Letture e scritture non cambiano lo stato (D4). Non si controllano il
  carattere 0 di `Send` ne' i messaggi troppo lunghi.
- **D18. `elaborate`.** Un programma che importa `socket` non si esegue senza `--run`, come uno che usa `file`: `not run: the program uses the module socket (--run to run it)`.
- **D19. `native auto`.** I metodi restano passi dell'interprete: niente da tradurre.

## Non compreso

IPv6, UDP, cifratura, `Ping`, il numero di byte di un testo (serve per l'intestazione `Content-Length` di HTTP), attendere piu' socket insieme, i thread.

## Prove

- Un solo programma basta per quasi tutto: `Connect` riesce appena l'altro socket ascolta, anche prima di `Accept`. Porta 0, cosi' due suite insieme non si disturbano.
- Due processi, in uno script a parte: messaggi grandi (con un solo programma si bloccherebbe), chiusura a meta', messaggi spezzati e attaccati scritti da un piccolo programma Python, tempi scaduti.
- La fixture con il GC a ogni allocazione; quanti socket restano aperti dopo un ciclo che non li chiude; callgrind su `fib` e sul ciclo di metodi: solo avvio.
- Windows: non provabile qui. Resta un compito aperto.

## Confermato dal proprietario del progetto (2026-12-25)

- L'ascolto solo locale per default (D6), diverso dal vecchio cpl.
- Un modulo dell'utente chiamato `socket` non si importerebbe piu' (vedi la proposta).
