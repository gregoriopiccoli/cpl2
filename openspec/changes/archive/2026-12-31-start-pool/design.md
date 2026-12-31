## Context
Il proprietario ha chiesto `start pool` accanto a `start max` (2026-12-31): `max` procede sul posto, `pool` accoda. Regole gia' discusse allora: chi calcola o aspetta qualcosa di esterno occupa un posto, chi aspetta un altro thread no; `Result()` su un lavoro in coda lo esegue sul posto; un pool per programma; primo arrivato, primo servito.

Da `start max` restano pronti: la chiamata sul posto (`sulPosto`, `testaSulPosto`), la parola contestuale, il numero sotto il chiamato, il `threadType` tenuto nella func. Creare un thread e aspettarlo costa circa 0,2 ms.

| | posti liberi | posti finiti |
|---|---|---|
| `start f(x)` | un thread | un thread |
| `start max n f(x)` | un thread | lo esegue chi lancia, subito |
| `start pool n f(x)` | un thread | in coda, chi lancia prosegue |

## Goals / Non-Goals
**Goals:** chi lancia non si ferma mai; nessuno stallo che `start` non avrebbe; le stesse regole di `start`; nessun costo per chi non usa il pool.
**Non-Goals:** lavori minuscoli senza soglia (la coda costa piu' di loro); decidere da soli quanti posti servono.

## Decisions

**D1. Che cosa si conta.** Solo i lavori del pool in esecuzione. Non contano il principale, i thread di `start` e di `start max`, e i lavori eseguiti da chi ha chiesto il risultato (D4). Alternativa scartata: contare tutti i thread vivi, come `max`; quattro thread lanciati con `start` che leggono una pipe per tutta la durata del programma terrebbero fermo il pool per sempre, senza un errore. Confermato dal proprietario (2026-12-31), pur essendo una differenza da `max`. Il conto inverso resta com'e': i thread del pool sono vivi, quindi `start max` li conta; i lavori in coda no.

**D2. Chi aspetta lascia il posto.** Un lavoro fermo in `Join`, `Result`, `JoinAny`, su un canale o all'ingresso di un `own` non occupa un posto, e il pool ne fa partire un altro. Senza questa regola quattro lavori che aspettano un lavoro in coda si bloccherebbero. Quando si sveglia prosegue subito, senza rimettersi in coda: per un momento possono essercene piu' di `n` in esecuzione, e il pool non ne fa partire altri finche' non si torna sotto. `n` limita quindi le partenze. Alternativa scartata: farlo aspettare un posto; chi ha appena preso un `own` lo terrebbe mentre aspetta. Il posto si lascia in `dormiInterno`: su canali e `own` ci si arriva dopo 20 ms (`PAZIENZA`), quindi le attese piu' brevi tengono il posto.

**D3. La coda.** Una per programma, in ordine di arrivo. Ogni lavoro porta il suo `n`: il primo della coda parte quando quelli in esecuzione sono meno del **suo** `n`; chi e' dietro aspetta lui, anche se il suo numero e' piu' grande. Con lo stesso `n` dappertutto, il caso normale, non si nota. Alternativa scartata: un pool per ogni numero diverso; `pool 4` e `pool 5` farebbero 9 thread. Confermato dal proprietario (2026-12-31). Si guarda la coda quando ci entra un lavoro, quando uno finisce e quando uno si mette ad aspettare. La coda non ha limite: chi legge un milione di righe usa un canale, che ferma chi scrive.

**D4. `Result` e `Join` su un lavoro in coda.** Chi chiede lo toglie dalla coda e lo esegue, con la macchina di `start max`. Non puo' creare stalli nuovi: chi chiede starebbe comunque fermo ad aspettare proprio quel lavoro. E una ricorsione non accumula thread fermi. Vale anche per il principale. `Join(tt)` lo fa per ogni elemento, nell'ordine dell'array. `JoinAny` no: aspetta e basta, perche' non sa quale finira' per primo. `Finished` guarda e basta. Se due chiedono lo stesso lavoro, il primo lo esegue e l'altro aspetta.

**D5. La testa si esegue allo `start`.** Il legame degli argomenti, i default e i `pre` li fa sempre chi lancia, sul posto, con i segni di un thread accesi; poi gli argomenti si cedono e i loro errori escono dallo `start`, come oggi. Del frame si salvano i valori: quando il lavoro parte, la chiamata si rifa' con quei valori al posto del legame e riprende dopo l'ultimo `pre`. Un'eccezione interna, non visibile a nessun `catch`, chiude la prima chiamata prima che i controlli all'uscita (invarianti, `post` ereditati) girino. Alternative scartate: tenere gli argomenti e legarli alla partenza, perche' un `pre` falso uscirebbe da `Result` e non dallo `start`; sospendere il frame come un generatore, perche' i controlli dei metodi stanno in funzioni C++ intorno alla chiamata.

**D6. A chi si cede.** Quando si accoda non si sa chi eseguira' il lavoro. La cessione e' come quella di un canale, a nessuno: il primo thread che usa un file ricevuto ne diventa padrone. Il messaggio per chi usa ancora l'oggetto e' quello di `start`.

**D7. Dentro `own`.** `start pool` si puo' usare, come `start`: chi lancia non esegue il corpo. Mentre gira la testa le variabili prese non sono visibili, come nel thread di uno `start`; un default che facesse un `own` e' un errore invece di un'attesa senza fine.

**D8. Generatori.** `start: pool cannot be used with a generator`. Un generatore nel pool avrebbe un senso (chi e' fermo a uno `yield` lascia il posto), ma un lavoro in coda dovrebbe avere gia' il suo canale, e il primo che legge non potrebbe eseguirlo sul posto. Si puo' aggiungere dopo senza cambiare il resto.

**D9. Il numero.** Un intero letterale o un nome, come per `max`. Meno di 1 e' un errore, `start: pool: the number of places must be at least 1`: con 0 posti un lavoro che nessuno chiede non partirebbe mai. Un valore non `int` e' `start: pool: value x is not compatible with type int!`.

**D10. I thread del sistema si riusano.** Un thread del pool che finisce un lavoro prende il prossimo della coda, se c'e' posto, invece di uscire. Il lavoro nuovo ha un'identita' nuova (`filo::id`, padrone dei file) e parte con pile e segni vuoti. A coda vuota il thread aspetta un lavoro per 20 ms e poi esce; intanto non conta per `start max`.

**D10b. Un lucchetto della coda.** La prima versione toccava la coda solo nel momento esclusivo: mille lavori da 0,45 ms con 4 posti in 500 ms, contro i 173 di un canale con 4 thread, perche' ogni fine di lavoro fermava gli altri. Ora coda, posti e thread senza lavoro hanno un lucchetto loro, e il momento esclusivo serve solo per creare un thread, per un errore, o se qualcuno aspetta quel lavoro: 185 ms. Per lo stesso motivo `Result`, `Join` e `Finished` su un lavoro finito senza niente da cedere non fermano nessuno.

**D11. La fine del programma.** Il principale che finisce bene aspetta anche i lavori in coda. Se si ferma per un errore, quelli in coda non partono. Un errore che nessuno ha chiesto si scrive alla fine, codice 1. `all threads are waiting` si guarda dopo la coda: se c'e' un lavoro da far partire non e' uno stallo.

**D12. Sintassi e p-code.** `pool` e' una parola solo dopo `start` e se sulla stessa riga segue un numero o un nome. `max` e `pool` insieme sono un errore di sintassi. `START "<n> C"`, con il numero sotto il chiamato. Niente versione nuova. In `native auto` resta un passo dell'interprete.

**D13. `verify`.** Gli stessi obblighi ed effetti di `start`, piu' `type of pool` e `pre of start pool` (almeno 1). Un generatore certo rende `start of f` `refuted`. Il corpo puo' girare dentro `Result` e `Join`: non cambia niente, perche' un thread tocca solo variabili `shared`, che fuori da `own` non sono mai note.

## Risks / Trade-offs
- [La chiamata rifatta con i valori salvati, D5] → e' il punto piu' delicato: metodi, metodi inoltrati, `post` ereditati, invarianti, `old`, variadici e nomi vanno provati uno per uno. Va fatto per primo.
- [Un posto perso o contato due volte] → il pool si ferma o supera `n`. Il conto cambia con il lucchetto della coda o nel momento esclusivo; programmi casuali con `pool` 1, 2 e 8 contro il modello di `start`, anche con la sosta a ogni riga.
- [Il ladro e il pool prendono lo stesso lavoro] → chi toglie un lavoro dalla coda lo fa con il lucchetto, e guarda di nuovo se c'e'.
- [Lavori minuscoli] → dieci microsecondi circa a lavoro. Il manuale consiglia la soglia, come per `max`.
- [Il principale esegue un lavoro lungo in `Result`] → intanto i `Timer` non scattano, come durante l'attesa di oggi.
