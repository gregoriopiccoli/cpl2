## Decisions
- **D1. Tre passi al posto di un'istruzione.** `OWN` interpretata esegue da se' condizione e corpo. Eseguita con `step` prende solo le variabili; `OWN_WHEN` guarda la condizione: falsa, lascia le variabili, aspetta che cambino, le riprende e "salta" all'inizio della condizione; `ENDOWN` chiude.
- **D2. Gli errori.** Il C++ mette condizione e corpo in un `try`; un'eccezione qualunque chiama `step(-1-k)`, con k l'`ENDOWN`, che chiude senza toccare l'errore in volo, e poi prosegue. `OWN` sta fuori dal `try`: se fallisce (own annidati, nessuno puo' andare avanti) non ha preso niente. Chiudere due volte non fa niente.
- **D3. Lo stato sta nel thread** (`filo::own`), non nel corpo tradotto: un thread ha al massimo un `own` aperto. L'interprete usa le stesse funzioni.
- **D4. `when` e' un ciclo** per il traduttore, con un'etichetta all'inizio della condizione, come un `while`.
- **D5. L'interfaccia non cambia versione**: nessuna struttura cambia, e un numero negativo in `step` lo usano solo le func con `own`, che prima non si traducevano.
