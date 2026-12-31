## Context
Il proprietario ha chiesto che `start max` sia velocissimo, con un contatore e un test minimo (2026-12-31). Un prototipo fuori dal progetto ha misurato le tre parti. Tempi in ms, 8 core:

| | senza `start` | oggi | prototipo |
|---|---|---|---|
| `f(25)` interpretata, uno `start max 0` per chiamata | 22 | 56 | 29 |
| `f(38)` tradotta, uno `start max 0` per chiamata | 151 | (`f(25)`: 62) | 232 |
| `f(25)` interpretata, `max 8`, senza soglia | 15 | 485-650 | 22 |
| `f(33)` interpretata, `max 8`, con soglia | 800 | 250-400 | 190 |
| `f(42)` tradotta, `max 8`, soglia 26 | 1036 | - | 220 |

Dopo l'implementazione: 30, 245, 21, 180 e 230 ms.

## Goals / Non-Goals
**Goals:** senza posto, il costo di una chiamata normale piu' un test; senza soglia, al peggio poco piu' lento che in fila; le stesse regole di oggi, interpretato e tradotto.
**Non-Goals:** guadagnare con lavori di pochi microsecondi; indovinare quanto e' grande un lavoro.

## Decisions

**D1. Il contatore.** Si tiene il numero dei posti occupati (`theQuanti`) e si confronta con il numero dello `start`. Alternativa scartata: partire dal massimo e scendere a zero; con `max 8` e `max 4` nello stesso programma non si sa da dove partire, e il confronto costa uguale. La lettura e' atomica rilassata, senza lucchetti; prima di dare davvero il posto si guarda di nuovo con il lucchetto. Il contatore sta da solo nella sua linea di cache: lo leggono tutti i thread a ogni chiamata.

**D2. La strada corta nell'interprete.** Vale per una func o proc del modulo (non un metodo), con tutti i parametri passati per posizione, senza `@` ne' variadici, e argomenti che non si cedono. Gira sulla pila di chi lancia: niente `interp` nuovo, niente cessione. Restano accesi i segni di un thread (`theSecondario`, `theGuardaModuli`) e `filo::posto`, quindi le variabili di modulo e gli errori hanno le regole di sempre. Il `threadObj` nasce dopo il corpo, con memoria riusata. Tutto il resto passa dalla strada di oggi.

**D3. I `pre`.** Il prototipo li esclude, ma sono comuni: la strada corta li esegue come `testaSulPosto`, e finche' non sono passati un errore e' dello `start`. In C++ la func con i contratti ha una seconda forma che segna dove finisce la testa.

**D4. `Result()` diretto.** `LOADX Result` seguito da `CALL 0`, su un thread finito senza errori e con un valore da non cedere, da' il valore e salta la `CALL`. Lo costruisce `makePCode` come per `Print`, quindi gli altri `LOADX` non pagano. In un corpo misto la `CALL` la esegue il C++ e il salto non si fa: il prototipo ci era cascato.

**D5. In C++.** Una variabile locale `thread[T]`, con `T` `int`, `float`, `bool` o `str`, assegnata solo da `start max` e usata solo per `Result()` e `Join()`, diventa un valore C++ (`cpl2::rt::filo<T>`): il risultato, l'errore, o il thread vero. Senza posto il codice generato e' `if (pieno) try {v = f(x);} catch ...`. La func resta pura per il traduttore, senza frame ne' pila dell'interprete. Fuori da questi casi si traduce come oggi, con i passi dell'interprete.

**D6. Le regole nel C++.** Un corpo puro non puo' toccare variabili di modulo, quindi i segni di un thread non servono. Due regole vanno rimesse, e il prototipo non le ha:
- *L'errore che nessuno ha chiesto.* L'errore di una chiamata sul posto si consegna subito all'interprete, che ne fa un thread finito male: lo scrive alla fine del programma se nessuno lo chiede, nello stesso ordine del corpo cpl2, e porta valore, modulo e riga.
- *Dentro `own`.* Provarlo a ogni `start` costerebbe quanto la chiamata. Si segna invece ogni func che puo' arrivare a uno `start max` tradotto, anche attraverso altre: chiamata mentre il thread ha un `own` aperto usa il corpo cpl2, che da' l'errore al punto giusto.

**D7. I thread si riusano.** Un lavoro di `start max` va a un thread del pool che non fa niente; se non ce n'e' se ne crea uno, nel momento esclusivo. La testa la esegue chi lancia, come per `start pool`, e gli argomenti si cedono a nessuno. Se intanto il posto l'ha preso un altro, il lavoro gira qui. Un thread lanciato dal C++ esegue la func C++ con i suoi contratti, non la chiamata cpl2: cosi' i controlli sono gli stessi con e senza posti. I lavori di `max` non contano fra quelli del pool; quelli del pool contano per `max`, come oggi.

**D8. Il posto che resta chiuso.** In una ricorsione il primo `start max` che trova un posto e' quasi sempre un lavoro minuscolo, e passarlo a un altro thread costa piu' che farlo. Un thread che ha finito un lavoro di `max` in meno di 0,1 ms tiene il posto occupato per altri 4 ms. Valori provati (soglia/chiusura, `f(38)` tradotta senza soglia con `max 8`): 0/0 700 ms, 30 us/0,3 ms 671, 100 us/1 ms 265-319, 100 us/4 ms 114, 300 us/4 ms 76. L'ultimo pero' rallenta i cicli di lavori da 0,27 ms (306 ms contro 201). Costo: un ciclo di lavori sotto 0,1 ms non guadagna niente, ma prima perdeva quindici volte. Alternativa scartata: guardare l'orologio a ogni `start`; costerebbe piu' della chiamata.

**D9. Aspettare un thread in corso.** `Result()` e `Join()` aspettano prima su un segnale, per 20 ms, senza fermare nessuno; poi passano alla strada di oggi, che riconosce gli stalli. Vale per tutti i thread. Come per i canali, un'attesa piu' breve di 20 ms puo' tenere il posto nel pool.

**D10. La versione dell'interfaccia.** `cpl2_stop` cresce (contatore, avvio, risultato, errore non chiesto) e la versione diventa 7. Le librerie da 2 a 6 si rifiutano con il messaggio che c'e' gia' e girano i corpi cpl2.

## Risks / Trade-offs
- Un default o un predicato `with` che chiama la stessa func mentre si legano gli argomenti → la strada corta deve riconoscere la chiamata giusta, come fa `frameDi` oggi; prova apposta.
- Con 8 posti su 8 core i tempi variano molto fra una prova e l'altra → si misura con mediane, e si confronta con quelli in fila.
- I due tempi (0,1 e 4 ms) sono scelti su questa macchina → costanti in un punto solo, da riprovare su un'altra.
- Gli attributi `noinline` attorno alla strada corta possono cambiare l'inlining di `run()` → callgrind prima e dopo, senza thread.
