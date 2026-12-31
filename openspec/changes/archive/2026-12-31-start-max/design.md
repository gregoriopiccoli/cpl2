## Context
Decisioni del proprietario (2026-12-31): niente coda e niente pool; quando i thread bastano si procede come con una chiamata normale. `pool` sara' un'altra change.

Stima in C++ con la stessa regola (`fib(32)`, lavoro per chiamata simile a quello dell'interprete, 0,1 ms in piu' a thread): seriale 347 ms, `max 4` 136, `max 8` 156, `max 8` con thread solo da `n >= 18` 88. La chiamata sul posto li' costa quasi niente: in cpl2 c'e' in piu' il valore `thread[T]`.

## Goals / Non-Goals
**Goals:** lo stesso risultato con qualunque `max`; una chiamata sul posto senza momento esclusivo ne' lucchetti; nessun costo per `start` e per le chiamate normali.
**Non-Goals:** scegliere da soli quando il lavoro e' troppo piccolo; far dialogare chi lancia e chi e' lanciato.

## Decisions

**D1. Che cosa si conta.** I thread vivi di tutto il programma, tranne il principale: anche quelli lanciati senza `max` e quelli che aspettano. Un contatore atomico, letto senza fermare nessuno. Se c'e' posto si entra nel momento esclusivo, come ogni `start`, e si riguarda: due thread insieme non superano il massimo. Alternativa scartata: contare solo chi lavora; piu' thread al lavoro, ma il numero non direbbe piu' quanti ce ne sono.

**D2. Sul posto valgono le regole di un thread.** Durante la chiamata `theSecondario` e `theGuardaModuli` sono accesi, anche nel principale, e tornano com'erano all'uscita. Quindi sono errori, come in un thread: variabili di modulo non `shared`, `import`, `term`, `ipc`. Gli argomenti si cedono alla fine della testa della func, da un thread a se stesso: gli oggetti si spostano, chi li aveva resta con i gusci. Il messaggio e' quello di sempre. File, pipe e socket restano dello stesso thread.

**D3. Gli errori.** Quelli del legame degli argomenti e dei `pre` escono dallo `start`, quelli del corpo restano nel valore e li rilancia `Result` o `Join`; se nessuno li chiede si scrivono alla fine, codice 1. `filoFermato` attraversa la chiamata.

**D4. Dove non si puo'.** Un generatore da' un canale, e sul posto si riempirebbe senza lettori: `start: max cannot be used with a generator`. Dentro `own` la func non potrebbe prendere altre variabili: `start: max cannot be used inside own`, anche quando `own` e' in una func chiamante. Tutti e due si controllano prima di guardare i posti.

**D5. Chi deve dialogare.** `start max 8 produci(c)` e poi leggere `c` si puo' fermare quando non c'e' posto. E' il significato di `max`, non un difetto: *puo' essere eseguita subito, qui*. L'errore e' `all threads are waiting`, e lo dice il manuale.

**D6. Sintassi.** `max` e' una parola solo dopo `start` e solo se sulla stessa riga segue un numero o un nome; `start max(3)` e `start max.f()` restano quelli di prima. Il numero e' un letterale o un nome con i punti: un'espressione qualunque renderebbe ambiguo `max n (e).f()`. Un valore non `int` e' `start: max: value x is not compatible with type int!`; un numero negativo vale come 0.

**D7. P-code.** Il valore di `max` si emette prima del chiamato; `START <n> M` lo trova sotto. La lettera vale solo per `START`. Niente versione nuova.

**D8. Costo.** Sul posto servono il `threadObj`, la testa della func e la chiamata. Il `threadType` si tiene nella func invece di crearlo ogni volta; se tra gli argomenti non c'e' niente da cedere la cessione non si fa. Da misurare: `fibt` con `max 0` contro la stessa func con chiamate normali, interpretata e tradotta.

**D9. `native auto`.** `START` resta un passo dell'interprete. Una ricorsione minuscola tradotta (`fib` in C++ fa una chiamata in pochi nanosecondi) con `start max` a ogni livello sara' molto piu' lenta di quella senza: serve una soglia nel programma.

**D10. `verify`.** Gli stessi obblighi di `start`, piu' `type of max`. Gli effetti non cambiano: quello che la func puo' toccare e' gia' solo `shared`. Un `start max` su un generatore certo e' `refuted`.

## Risks / Trade-offs
- [Un programma che va solo quando c'e' posto] → programmi casuali eseguiti con `max` 0, 1, 3, 8 e con chiamate normali: la stessa uscita.
- [Lavori minuscoli] → appena si libera un posto lo prende una chiamata qualunque, spesso piccola, e un lancio costa circa 0,2 ms. Il manuale consiglia la soglia e di lanciare solo il primo dei due rami.
- [`theSecondario` acceso nel principale] → e' usato in una ventina di punti: vanno riletti tutti, e con loro i `Done` e i `Timer`, che restano del principale.
