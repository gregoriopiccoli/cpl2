## Decisions
- **D1. Spedire e' cedere** (deciso, 2026-12-31). La stessa regola di `start`, con lo stesso codice (`cessione`): si cede tutto cio' che si puo' modificare e che il valore raggiunge. Vietare solo le modifiche avrebbe lasciato leggere un oggetto mentre un altro lo cambia, e sarebbe stata una seconda regola. Il messaggio dice dove: `the value was sent to a channel at m:12`.
- **D2. Il valore si cede quando entra**, non quando `Send` comincia ad aspettare. Un `Send` che fallisce (canale chiuso, tipo sbagliato, un valore che non si puo' cedere) non ha ceduto niente.
- **D3. In viaggio non e' di nessuno**: file e pipe dentro un canale non hanno un thread proprietario, come in una variabile `shared`; lo diventa chi li riceve.
- **D4. Il canale e' di tutti**, come un `thread`: passarlo a `start`, metterlo in un oggetto ceduto o in un altro canale non lo toglie a nessuno. `Clone` lo condivide, `const` non lo congela, `Save` lo rifiuta.
- **D5. Il limite e' obbligatorio** e almeno 1. Un canale senza limite nasconde un produttore piu' veloce di chi legge finche' non finisce la memoria.
- **D6. Si legge come un generatore**, con gli stessi nomi, e vale come `Iterable[T]`: una func che riceve `Iterable[T]!` va bene con un file, un generatore o un canale. Metodi e non `<-`: niente sintassi nuova.
- **D7. `Eof()` tiene da parte l'elemento.** Con piu' lettori, fra un `Eof()` falso e il `Next()` un altro potrebbe prenderlo. `Eof()` quindi lo assegna al thread che lo chiede, e il suo `Next()` o `for each` seguente lo da' per primo. Se quel thread finisce senza prenderlo, torna in testa. Finche' e' tenuto, il canale chiuso non e' finito per gli altri, che aspettano: meglio un'attesa, e nel caso `all threads are waiting`, di un valore perso in silenzio. `for each` prende direttamente e non ha il problema.
- **D8. `Close()` e' uno solo**, per chi scrive e per chi legge. Chi legge e vuole smettere lo chiama, e chi scrive ha l'errore al prossimo `Send` invece di restare fermo su un canale pieno (deciso, 2026-12-31). Quello che resta dentro lo libera il GC. Chiudere due volte non fa niente.
- **D9. Piu' scrittori**: chiude chi sa che hanno finito tutti, cioe' chi li aspetta con `Join(tt)`; se il principale legge, lo fa un thread apposta. Contare gli scrittori nel canale avrebbe voluto un'altra regola.
- **D10. Chi scrive si ferma per un errore** senza chiudere: chi legge aspetta, e se nessun altro puo' andare avanti ha `all threads are waiting`. Il rimedio e' `Close()` in un `finally`. Lo risolve del tutto `start` su un generatore, nella change dopo.
- **D11. Tipi come per i container**: `int` diventa `float`, un `[]` prende il tipo dell'elemento, un tipo sbagliato si controlla con `-c`, sempre contro il tipo con cui il canale e' nato. `channel[S]` va dove serve `channel[T]` se `S` sta in `T`.
- **D12. Le attese sono interne**, come `Join`: lasciano il turno, entrano nel controllo `all threads are waiting`, non sono ammesse dentro `own` e non fanno scattare i `Timer`. `Len` non aspetta.
- **D13. `channel` e' un nome predefinito**, non una parola riservata come `thread`: `channel[T]` usa la forma dei tipi generici e non chiede ne' grammatica ne' pcode. In `native auto` lavora l'interprete, come per `Join`.
- **D14. `verify`**: aspettare su un canale non cambia niente di visibile, perche' cio' che gli altri thread possono toccare sta gia' dietro `own`. `Send` e `Next` quindi non fanno dimenticare le variabili; del valore ricevuto si conosce solo il tipo, di quello spedito si dimentica il contenuto.

## Risks
- `Len` e' gia' vecchio appena letto, se altri thread usano il canale: il manuale lo dice.
- Cedere un oggetto costa quanto visitarlo: un `array[int]` niente, un albero di istanze un passo per istanza. Va misurato.
