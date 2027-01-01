## Context
Il proprietario ha chiesto due parametri (2027-01-01): `multithread`, un bool che lascia libero il numero di thread, e `threads`, un int che ne fissa il massimo; e ha confermato l'obbligo di un oggetto `const`.

Oggi tutto `ipc` sta nel thread principale: `smistaIpc` divide i messaggi, `serviUna` esegue una richiesta con `eseguiRichiesta`, in un `interp` suo, e spedisce la risposta. Argomenti e risultati sono gia' testo, nel formato di `Save`.

Provato prima di scrivere: quattro thread chiamano insieme un metodo dello stesso oggetto `const`, che aggiorna una variabile `shared` con `own`. Il risultato e' giusto e i quattro metodi girano insieme.

## Goals / Non-Goals
**Goals:** una chiamata lenta non ferma le altre; nessuna regola nuova per i thread; nessun costo e nessuna differenza per chi non usa i due parametri.
**Non-Goals:** servire mentre il principale calcola; chiamate `ipc` da un thread.

## Decisions

**D1. I due parametri.** In fondo, `bool multithread, int threads`, tutti e due `nil` se non si passano.

| `multithread` | `threads` | |
|---|---|---|
| non dato o `false` | non dato | una alla volta nel principale, come oggi |
| `true` | non dato | un thread per chiamata, senza massimo |
| non dato o `true` | `n` | al massimo `n` insieme |
| `false` | `n` | errore `Register: threads needs multithread` |

`threads` meno di 1 e' l'errore `Register: threads must be at least 1`. Con `threads := 1` le chiamate restano una alla volta, ma `Serve` intanto e' libero: fa scattare i timer e serve gli altri oggetti. Alternativa scartata: pretendere sempre `multithread := true` accanto a `threads`; direbbe due volte la stessa cosa.

**D2. L'oggetto e' `const`.** Un'istanza normale e' di un thread solo; una congelata e' di tutti (`cessione()` da' `COMUNE`). Altrimenti `Register: with multithread the object must be const`, subito e non alla prima chiamata. Si guarda l'oggetto, non il nome: va bene anche `o` preso da un array `const`. Alternativa scartata: cedere l'oggetto a ogni chiamata; le chiamate tornerebbero in fila, e il principale perderebbe il suo oggetto.

**D3. Chi fa che cosa.** Il principale e' l'unico che tocca le connessioni (`nodo`, `theClienti`). Passa al thread il testo della richiesta; il thread ricostruisce gli argomenti, chiama il metodo, scrive il risultato come testo e lo mette in una coda di risposte, con un lucchetto suo. Gli oggetti nascono e muoiono nel thread, quindi non c'e' niente da cedere. La spedizione la fa il principale.

**D4. Svegliare `Serve`.** Il principale aspetta in `nodo::gira`, che guarda solo i socket. `nodo` riceve un campanello, `sveglia()`, che si puo' chiamare da ogni thread: una presa UDP su 127.0.0.1 collegata a se stessa, quindi riceve solo quello che manda lei. E' la stessa su ogni sistema, cosi' il codice per Windows e' quello provato qui (la prima idea era una pipe su Unix e due socket in Windows). Si crea alla prima `Register`, perche' anche un `Unregister` da un thread deve svegliare il principale. Alternativa scartata: guardare ogni pochi millisecondi; aggiungerebbe quel ritardo a ogni chiamata.

**D5. I posti sono del server.** Ogni `serverIpc` conta le sue chiamate in corso e tiene in coda le richieste che aspettano, in ordine di arrivo. Due oggetti non si tolgono i posti, e non li tolgono a `start pool`: con una coda sola un server lento fermerebbe i lavori del programma. Un metodo che aspetta (un `own`, un canale) tiene il posto, a differenza di `start pool`: chi scrive `threads := 8` di solito protegge qualcosa, per esempio le connessioni a un database. Non nascono stalli nuovi, salvo un metodo che aspetti una chiamata ancora in coda: lo dice il manuale.

**D6. I thread si riusano.** Si usano i thread senza lavoro del pool, che aspettano 20 ms prima di finire: crearne uno richiede il momento esclusivo e costa circa 0,2 ms, piu' di una chiamata `ipc` (70 us). Contano come vivi per `start max`. Se il sistema non da' un altro thread, la richiesta resta in coda finche' uno del server si libera; se il server non ne ha nessuno, il cliente riceve l'errore.

**D7. Quando partono.** Le richieste partono nei punti di attesa di oggi: `Serve`, e l'attesa della risposta di una chiamata `ipc`. Quelle partite proseguono da sole. La regola "un oggetto non cambia mai fra due istruzioni qualunque" resta vera: l'oggetto e' `const`, e le variabili `shared` si vedono solo dentro `own`.

**D8. Quando `Serve` torna.** Allo scadere del tempo non fa partire altre richieste, e aspetta la fine di quelle gia' partite, come oggi aspetta la chiamata in corso. Cosi' ogni chiamata partita ha la sua risposta e il conto che `Serve` restituisce resta giusto. `Serve(0)` fa partire quelle gia' arrivate e le aspetta tutte, anche quelle che devono attendere un posto. Le richieste mai partite restano per la prossima volta. Alternativa scartata: tornare subito; le risposte pronte resterebbero ferme fino al prossimo punto di attesa.

**D9. `Unregister`.** Le chiamate partite finiscono e rispondono; quelle in coda ricevono `the server is closed`. Si puo' chiamare anche da un thread, altrimenti un metodo non potrebbe piu' fermare il server come fa oggi: il thread segna il server come chiuso e sveglia il principale, che chiude il resto. `ipc.Server` diventa un valore di tutti (`COMUNE`), cosi' una costante del modulo che lo tiene si legge da un thread. Le altre funzioni di `ipc` restano del principale.

**D10. Errori.** Un errore del metodo va al cliente, come oggi, e non conta fra quelli che nessuno ha chiesto. Anche `'x' is not shared`, per una variabile di modulo normale, arriva al cliente alla prima chiamata. `filoFermato` deve passare dal `catch (...)` di `eseguiRichiesta`.

**D11. Fine del programma.** Se finisce bene, le chiamate partite finiscono e rispondono, poi si chiudono le connessioni: `aspettaThread` viene prima di `finisciFili`, cosi' le risposte non aspettano gli altri thread del programma. Se si ferma per un errore i thread si fermano e i clienti ricevono `the server is closed`.

**D12. Chiamate annidate.** `theAnnidate` e `Serve: already serving` riguardano solo il principale. In un thread `ipc.Serve` e' gia' un errore, perche' `ipc` e' del principale.

**D13. `verify`.** `pre of ipc.Register`: `threads` almeno 1, la coppia di D1, e l'oggetto `const` quando uno dei due parametri e' dato. `refuted` solo se l'oggetto e' certamente costruito li' e non congelato; una costante del modulo e' `proved`. Senza i due parametri nessun obbligo. Gli effetti di `Serve` restano quelli di codice sconosciuto. Non si controlla che i metodi usino solo variabili `shared`.

## Risks / Trade-offs
- [Un risveglio perso] → `Serve` resterebbe fermo con una risposta pronta. La risposta entra in coda prima del segnale, e il principale svuota la presa prima di guardare la coda. Prova: migliaia di chiamate brevissime, con sosta a ogni riga.
- [`serverIpc` tolto mentre un thread lo usa] → il lavoro lo tiene vivo.
- [`multithread := true` con moltissimi clienti] → tanti thread quante le chiamate insieme. Un cliente ne ha di solito una; il manuale consiglia `threads`.
- [Il cliente ha un `timeout`] → la chiamata scaduta prosegue nel server e tiene il suo posto; la risposta tardiva si ignora, come oggi.
