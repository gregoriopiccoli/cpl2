# Disegno: il modulo nativo `ipc`

Le note di partenza sono in `parllelism.cpl` 12. Qui si realizza tutto in un solo thread.

## Uso

### D1. Le firme

| firma | |
|---|---|
| `func Server Register(str! name, any! obj, str! group := "")` | `nil` se il nome e' gia' usato |
| `func Proxy Object(str! name, str server, int! timeout := 0)` | `nil` se non c'e' |
| `func array[str] Servers(str server, str group)` | i nomi, in ordine alfabetico |
| `func int Serve(int milliseconds)` | quante chiamate ha servito |
| `Server`: `Unregister()`, accessori `Name`, `Group` | |

`Object` e `Servers` conservano `server` al suo posto di allora. Per ora vale solo `nil`, `"localhost"` o `"127.0.0.1"`: un altro valore e' un errore (`Object: only this machine is supported`), non una lista vuota. Cosi' la change
per le altre macchine non cambia le firme.

### D2. I gruppi

- Il gruppo e' **un'etichetta**: serve a ritrovare i server. Il nome resta unico fra tutti i gruppi, quindi `Object` non ha bisogno del gruppo.
- `Servers()` li da' tutti; `Servers(group := "calcoli")` solo quelli del gruppo; `Servers(group := "")` quelli senza gruppo.
- Alternativa scartata: il gruppo come cartella di nomi (`conto` in `prova` e `conto` in `vero`). `Object("conto")` diventerebbe ambiguo e ogni cliente dovrebbe conoscere il gruppo.
- L'uso tipico: tanti programmi uguali che calcolano, `calc1`, `calc2`... nel gruppo `calcoli`, e un cliente che divide il lavoro con un `for each` su `Servers`.

### D3. Che cosa si puo' registrare e chiamare

- Solo un'istanza di una classe (`Register: 5 is not an instance of a class`). Il run-time la tiene viva fino a `Unregister`. La stessa istanza si puo' registrare con piu' nomi.
- Si chiamano i metodi, anche ereditati, con argomenti per posizione, per nome e con `!`. Non `Init`, `Done`, ne' i metodi `local`: `ipc: conto: method 'x' not found`.
- Gli attributi non si leggono ne' si scrivono (`Proxy: attributes cannot be assigned`). Per leggerne uno si chiama il suo accessore, `c.get_saldo()`.
- Un `Proxy` non ha metodi suoi, che nasconderebbero quelli dell'oggetto: il tempo massimo e' un parametro di `Object`, e la connessione si chiude quando il `Proxy` non e' piu' raggiungibile. Fa eccezione `Print`, che c'e' su
  ogni valore: `<ipc.Proxy conto>`.

### D4. Argomenti e risultati sono copie

- Passano nel formato di `Save`, tutti in un solo valore: due argomenti che sono lo stesso oggetto lo restano dall'altra parte. Quello che non si salva non si passa (`versa: cannot serialize ...`), e nemmeno `@x`
  (`versa: a remote method cannot take a reference`).
- Le modifiche fatte dal metodo a un argomento non tornano indietro.
- La classe di un'istanza deve stare in un modulo che tutti e due i programmi **hanno gia' caricato**. `Retrieve` caricherebbe ed eseguirebbe il modulo nominato nel testo; un messaggio non deve poterlo fare:
  `module geo is not loaded`.

### D5. Gli errori

- Un errore nel metodo arriva a chi ha chiamato, sulla riga della chiamata, con lo stesso messaggio. Se il valore di `raise(v)` si puo' salvare arriva anche quello, quindi `catch (mioErrore e)` funziona. Il server continua.
- Un problema di comunicazione e' un errore a runtime che comincia con `ipc: `: `ipc: conto: the server is closed`, `ipc: conto.versa: timed out`. Non `nil` come in `socket`, perche' `nil` puo' essere il risultato del metodo.
- Dopo un tempo scaduto il metodo puo' essere stato eseguito lo stesso. Il `Proxy` si puo' ancora usare: ogni richiesta ha un numero, e la risposta arrivata tardi si butta.

### D6. Quando si servono le chiamate

Solo nei **punti di attesa**: dentro `Serve`, e mentre si aspetta la risposta di una chiamata `ipc`. Mai fra una riga e l'altra.

- Il secondo caso serve perche' due programmi che si chiamano a vicenda non si blocchino. Permette anche a un programma di usare con `Object` un oggetto registrato da lui.
- La conseguenza: un metodo che chiama un altro server puo' essere **richiamato prima di aver finito**. E' come una funzione che ne chiama una sconosciuta: `verify` lo sa gia'. Al massimo 100 chiamate una dentro l'altra, poi l'errore
  `ipc: too many nested calls`, che arriva a chi ha chiamato.
- `Serve` chiamata da un metodo che si sta servendo e' un errore: `Serve: already serving`.
- `Serve()` torna subito, con 0, se non c'e' niente di registrato. Un metodo che fa l'ultimo `Unregister` la fa finire dopo aver spedito la risposta.

### D7. La fine del programma

Alla fine, anche per un errore, i server si tolgono prima dei `Done` finali. Con `-b`, alla fine di ogni giro. Un programma interrotto con Ctrl-C o caduto non lascia server fantasma (D8).

## Realizzazione

### D8. Trovare i server

- Una cartella privata dell'utente: `$XDG_RUNTIME_DIR/cpl2-ipc`, o `/tmp/cpl2-ipc-<uid>`; su Windows `%LOCALAPPDATA%\cpl2\ipc`. `CPL2_IPC_DIR` la cambia, per i test o per tenere separati dei programmi. Si rifiuta una cartella che
  non e' dell'utente o che altri possono leggere.
- Un file per server, con il nome codificato: versione, nome, gruppo, porta, chiave casuale di 32 byte.
- **Chi e' vivo**: il server tiene bloccato il suo file (`flock`) finche' esiste. Quando il processo muore, comunque muoia, il sistema toglie il blocco: chi trova un file non bloccato lo cancella. Dopo aver preso il blocco si controlla
  che il percorso indichi ancora lo stesso file, per due `Register` contemporanee. Su Windows il file si cancella da solo alla chiusura (`FILE_FLAG_DELETE_ON_CLOSE`).
- Alternativa scartata: provare a collegarsi a ogni server della lista. E' piu' lento, e una porta puo' essere stata ripresa da un altro programma.

### D9. La connessione

- Una porta sola per processo, scelta dal sistema, su 127.0.0.1, aperta alla prima `Register`.
- Il primo messaggio porta la versione del protocollo e la chiave, che dice anche quale server si vuole. Chiave sbagliata, o niente entro 5 secondi: chiusa. Prima della chiave si accettano al massimo 1000 byte.
- Messaggi: la lunghezza in byte, a capo, il testo. Non il byte 0 di `Send`, perche' una stringa puo' contenerlo.
- Un `Proxy` tiene una connessione. `Object` si collega subito, quindi `nil` vuol dire che ora il server non c'e'.

### D10. Un solo ciclo di attesa

Ricevere, spedire e accettare stanno in **un ciclo solo**, che guarda tutte le connessioni e non si blocca su nessuna: un cliente lento o fermo non ferma gli altri, e due programmi che si spediscono molti dati insieme non si aspettano per
sempre. Lo usano `Serve` e l'attesa di una risposta, con condizioni di fine diverse. Le richieste complete vanno in una coda e si eseguono una alla volta, nell'ordine d'arrivo.

La parte sui byte sta in `rete.cpp` e non tocca oggetti cpl2: e' quella che potra' passare a un thread (12.4 passo 1). `ipc.cpp` ha il registro, i messaggi, la chiamata.

### D11. L'esecuzione di un metodo

Il contesto e' quello del modulo principale, non quello di chi sta aspettando: cosi' gli invarianti della classe si controllano come in una chiamata dall'esterno. Pila, contesto e programma si rimettono a posto anche con un errore, come in
`TRY`. Argomenti e oggetto restano raggiungibili per il GC.

### D12. `verify`

- `Serve`, e ogni chiamata su un `Proxy`, sono codice sconosciuto: variabili, attributi, stati di file e socket si dimenticano. Per `reads`/`modifies` contano come una chiamata che `verify` non segue.
- `Register` rende l'oggetto modificabile da fuori, ma solo in quei punti: non serve altro.
- `ipc.Server` e `ipc.Proxy` sono generi conosciuti; `Register` e `Object` possono dare `nil`, quindi `var ipc.Proxy! c := ipc.Object("conto")` e' `not proved`. I metodi remoti non si controllano: la classe sta nell'altro programma.

### D13. Il resto

Niente e' puro. `Clone` condivide un `Server` o un `Proxy`, `Save` li rifiuta. `elaborate` vuole `--run`. In `native auto` sono passi dell'interprete.

## Costo previsto

Circa 65 microsecondi a chiamata su questa macchina (62 di rete, 3 per copiare ed eseguire). Conviene per metodi che durano di piu'. I programmi senza `ipc` pagano solo la registrazione dei nomi all'avvio.

## Fuori da questa change

- Le altre macchine: vogliono una porta fissa, una parola d'ordine e un modo di non farla passare in chiaro.
- I thread: `Serve` in un thread, e come si scrive che l'oggetto e' ceduto (D19 delle note).
- Un server qualunque di un gruppo, il primo libero (`Object` con il gruppo), e l'elenco dei gruppi.
- Server senza nome e `Proxy` come argomenti e risultati, che nel vecchio cpl si potevano.
- Chiamate che non aspettano la risposta.

## Confermato dal proprietario del progetto (2026-12-25)

- D2: il gruppo e' un'etichetta e il nome resta unico fra i gruppi.
- D6: un metodo che aspetta un altro server puo' essere richiamato prima di aver finito (domanda D18 delle note).
- Un modulo dell'utente chiamato `ipc` non si importa piu'.

## Precisato durante la realizzazione
- Il nome di un server non puo' essere vuoto ne' superare 60 byte (diventa il nome di un file): `Register: the name is empty`, `Register: the name is too long`.
- Un argomento non salvabile si indica con la sua posizione o il suo nome: `versa: cannot serialize ... at argument 1`.
- Un lavoro alla volta sulla cartella dei server (file `turno`, bloccato): guardare se un file e' ancora tenuto non disturba chi lo sta creando.
- Con troppi file aperti si raccoglie la memoria, che chiude i `Proxy` dimenticati, e si riprova.
