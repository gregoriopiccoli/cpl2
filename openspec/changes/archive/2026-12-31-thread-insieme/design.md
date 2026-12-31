## Context
Le regole del passo a turno (cessione, `shared`, proprietari) sono state scritte per questo passo: un oggetto che si puo' modificare lo usa un thread solo. Resta condiviso lo stato **dell'interprete**. Il prototipo in `prototipo.patch` (da applicare al commit `4436141`) copre D1-D6; e' un riferimento, non il codice finale: contiene stampe di prova.

Misure del prototipo, secondi, macchina a 8 core:

| | senza thread | a turno, 8 | insieme 1 | 2 | 4 | 8 |
|---|---|---|---|---|---|---|
| calcoli | 0,54 | 0,66 | 0,58 | 0,29 | 0,15 | 0,10 |
| oggetti e array | 1,06 | 1,51 | 1,23 | 0,74 | 0,42 | 0,30 |
| stringhe e dict | 0,62 | 0,81 | 0,69 | 0,42 | 0,26 | 0,18 |
| `own` ogni 1.000 giri | 0,16 | 0,18 | 0,20 | 0,11 | 0,06 | 0,06 |
| `own` ogni 10 giri | 0,16 | 5,27 | 0,17 | 0,10 | 0,26 | 0,41 |

## Goals / Non-Goals
**Goals:** piu' core per il codice cpl2; gli stessi risultati di prima per ogni programma il cui risultato non dipende dall'ordine dei thread; niente crash, qualunque cosa scriva il programma; nessun costo sensibile senza thread.
**Non-Goals:** ordine ripetibile fra thread indipendenti; GC senza pause; due modi fra cui scegliere.

## Decisions

**D1. Libero o esclusivo.** Un thread gira *libero*, insieme agli altri, o ha il *momento esclusivo*: tutti gli altri sono fermi a una riga, in un'attesa o in un'allocazione, cioe' dove il GC puo' gia' passare. E' il turno di oggi, usato solo per le cose rare: GC, `start`, fine di un thread, `Join`, attese lunghe, tabelle da creare. Chi lo vuole arma la voce di `P_LINE` nella tabella dei salti, come oggi: senza richieste il ciclo non guarda niente. Alternativa scartata: un lucchetto per ogni struttura dell'interprete; piu' veloce solo dove non serve, e molto piu' facile da sbagliare.

**D2. Lo stato del thread e' `thread_local`.** Le variabili di `statoFilo::scambia` diventano una per thread, e `scambia` sparisce. Una variabile globale nuova che resta impostata mentre gira p-code deve essere `thread_local`.

**D3. Il GC.** Ogni thread ha la sua lista di oggetti, la sua soglia e i suoi `int` riciclati. La raccolta e' un momento esclusivo solo per la marcatura; ogni thread spazza la propria lista quando riparte, **prima di creare qualunque oggetto**. I conteggi di `lock` sono atomici. Con piu' thread la soglia minima e' 100.000 oggetti per thread: con 5.000 (quella di oggi) i programmi con molti oggetti non guadagnano niente. Da rimisurare anche la memoria. Alternativa scartata per ora: un heap per thread raccolto da solo; ogni cessione dovrebbe spostare gli oggetti fra heap.

**D4. `own`.** Un lucchetto breve protegge le liste di possessi e attese. Chi trova libero prende senza fermare nessuno. Chi trova occupato prova un istante, poi dorme su un segnale della variabile. Dopo 20 ms passa alla strada di oggi, nel momento esclusivo, che riconosce `all threads are waiting`; quindi quell'errore puo' arrivare con qualche decina di millisecondi di ritardo.

**D5. Canali.** Un lucchetto per canale. `Send` prenota il posto, cede il valore **senza** il lucchetto (la cessione alloca, e il GC aspetterebbe chi aspetta il lucchetto), poi lo mette in coda. Chi legge sveglia chi scrive dopo aver lasciato il lucchetto, e solo a canale mezzo vuoto: senza, otto coppie non andavano piu' veloci di una. Un canale chiuso con posti prenotati non e' ancora finito.

**D6. Tabelle create al primo uso.** Metodi dei tipi, `Compare`/`Iterable`, istanziazioni dei generici, schemi dell'inferenza, dichiarazioni a livello di modulo: momento esclusivo. I nomi internati e le cessioni: un lucchetto proprio, perche' nascono anche dentro una `static` locale, e li' il momento esclusivo si blocca. Le cache nelle istruzioni si leggono e scrivono in modo atomico: contengono solo suggerimenti, ricontrollati ogni volta.

**D7. Oggetti `const` letti insieme.** Oggi un'istanza lega metodi e attributi alla prima lettura, cioe' scrive. Una congelata e' condivisa: la lettura di uno slot non ancora legato restituisce il valore senza salvarlo. Lo stesso per ogni altra cosa che una lettura ricorda (`inStampa` di `Print` diventa del thread).

**D8. Stampe.** Il testo di un `?` si costruisce prima (un `Print` puo' eseguire codice) e si scrive in una volta. Fra due `?` di thread diversi non c'e' ordine.

**D9. Pipe.** Le pipe di uno stesso `Exec` leggono l'una per l'altra: un lucchetto per gruppo, lasciato mentre si aspetta. Senza, `thread_processi` va in crash (visto nel prototipo). Anche la lista dei programmi lanciati ne vuole uno. File, socket e zip hanno gia' un thread proprietario.

**D10. Codice C++.** Tre casi:
- *Corpo tradotto*, con o senza oggetti: guarda se qualcuno chiede il momento esclusivo a ogni salto all'indietro, all'ingresso dei corpi che ne chiamano altri e a ogni chiamata all'interprete. Serve un campo in piu' nell'interfaccia (versione 6). Le librerie tradotte prima si rifiutano: si ricompilano. Misurato: niente nei cicli, circa mezzo nanosecondo a chiamata in una ricorsione minuscola.
- *Corpo scritto a mano*: un lucchetto per libreria. L'autore non ha mai dovuto pensare ai thread (`lib/sqlite.cpp` usa tabelle globali). Chi aspetta il lucchetto conta come fermo.

Le liste globali degli oggetti passati al C++ (`theContenitoriNativi`, `theOggettiNativi`) diventano del thread.

**D11. Solo nel principale.** `import`, `term`, `ipc`, `Timer` e i `Done` restano li'. `Retrieve` in un thread puo' caricare un modulo: momento esclusivo per tutto il caricamento.

**D12. Come si confronta.** Niente doppio modo, nemmeno durante lo sviluppo: i risultati si confrontano con l'interprete di prima, tenuto da parte. Resta una macro per le prove, `-DSOSTA_A_OGNI_RIGA`: ogni thread si ferma a ogni riga, per tempi casuali.

**D13. Quando passa il GC.** Entrare nel momento esclusivo e' un punto in cui il GC puo' passare, come un'allocazione; uscirne no. Quindi chi restituisce un oggetto appena creato la' dentro non deve bloccarlo. E' piu' semplice della regola del prototipo.

## Risks / Trade-offs
- [Una struttura condivisa dimenticata] → ThreadSanitizer su tutte le fixture e tutti i programmi casuali, zero segnalazioni; nel prototipo ha trovato subito le corse vere. Anche quelle innocue si sistemano, o coprono le altre.
- [Un oggetto creato e non ancora raggiungibile quando si entra nel momento esclusivo] → va bloccato, come prima di ogni allocazione (D13). Prove con una raccolta ogni 50 oggetti.
- [Attese con un lucchetto preso mentre qualcuno vuole il momento esclusivo] → con un lucchetto proprio preso non si alloca e non si aspetta altro.
- [`own` molto frequente] → con uno ogni 10 giri 8 thread sono piu' lenti di uno. Lo dice il manuale, con l'alternativa: accumulare in locale.
- [Programmi che contavano sull'ordine del turno] → non era promesso, ma si vedeva. Le fixture che stampano da piu' thread vanno riscritte.

## Open Questions
- Un modo per dire che una libreria scritta a mano sopporta piu' thread insieme: non in questa change, a meno che serva.
