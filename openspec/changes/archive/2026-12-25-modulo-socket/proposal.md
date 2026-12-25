# Proposta: il modulo nativo `socket`

## Why

cpl2 non puo' comunicare con altri programmi. Il vecchio cpl aveva il modulo `socket`, e il suo modulo `ipc` ci si appoggiava. Serve ora per tre motivi: tenere simili i due linguaggi, fare da base al
futuro modulo `ipc`, e avere esempi veri su cui provare i thread (`parllelism.cpl` 12).

## What Changes

- **Modulo nativo `socket`**: il tipo `socket.Socket` e le funzioni `GetHost`, `GetHostByName`, `GetHostByAddr`.
- **I metodi del vecchio cpl**, con gli stessi nomi: `Bind`, `Listen`, `Accept`, `Connect`, `Send`, `Recv`, `Close`, `Addr`. `Send` e `Recv` scambiano messaggi chiusi da un byte 0, come allora.
- **Metodi per gli altri protocolli**: `Write`, `ReadLine`, `Read`, `ReadAll`, senza il byte 0.
- **Novita'**: `SetTimeout`, `TimedOut`, `Error`, `Port`, e gli stati `Closed`, `Bound`, `Listening`, `Connected` per `state`, `switch state` e i tipi.
- **`verify`** segue lo stato di un socket come quello di un file. **`elaborate`** non esegue da solo un programma che usa la rete.

## Differenze dal vecchio cpl

- `Bind` ascolta solo dal proprio computer, se non si scrive un altro indirizzo: prima ascoltava su tutta la rete.
- Due messaggi arrivati insieme si leggono uno alla volta: prima il secondo andava perso.
- `Init` non serve: il socket si apre da solo con `Bind` o `Connect`.
- `Ping` non c'e': di solito vuole i permessi di amministratore.

## Impact

- File nuovi `rete.h` e `rete.cpp` (il codice di rete, senza dipendenze dall'interprete); `interpreter.cpp`, `verify.cpp`, `elaborate.cpp`, `parser.c` (nome del modulo), `Makefile`, `nativi/socket.cpl`,
  test, manuali. Nessun pcode nuovo, nessuna grammatica nuova.
- **Il comando di compilazione dell'interprete cambia**: `c++ -g -O2 interpreter.cpp rete.cpp`; su Windows si aggiunge `-lws2_32`.
- **P-code gia' compilato**: un modulo nativo vince su un file con lo stesso nome, quindi un programma che importa un proprio `socket.cpl` troverebbe il modulo nuovo. E' un'eccezione alla regola sui `.pcd`
  precedenti, da confermare con il proprietario del progetto.
