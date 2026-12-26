# Design

## Decisioni
- **D1. Il default e' niente** (confermato). I tipi lo sono gia'; `verify` e' il controllo principale e quelli a runtime il ripiego. Si prova con `-c`, si usa senza. Prezzo: un `assert` falso in un programma lanciato senza opzioni passa in silenzio. L'alternativa e' lasciare i contratti accesi e aggiungere `--no-checks`.
- **D2. Nessuna opzione per spegnere.** Con D1 basta non scrivere niente.
- **D3. Che cosa resta sempre**: gli errori delle operazioni (`integer overflow`, indici, `nil`, divisione per zero), gli argomenti dei built-in, le regole delle classi a `ENDCLASS`, `name is not pure`, le condizioni di file, socket, zip. Una condizione non valutata non puo' dare nemmeno questi errori.
- **D4. Si salta anche la valutazione**, non solo il risultato, con i salvataggi di `old`. Le condizioni sono pure, quindi un programma corretto da' la stessa uscita. Fa eccezione chi cattura con `catch` l'errore di un contratto e ci conta.
- **D5. Un pcode nuovo** `CHECK` (180), senza operando, prima di ogni pezzo di contratto. Il pezzo finisce al primo `PRE`, `POST`, `ASSERT`, `ASSUME`, `INVARIANT`, `STATE`, `STATE_PRE`, `GUARD`, `CLASS_INVARIANT` o `POSTS`, oppure al `POP` dopo il salvataggio di `old.x`: non servono etichette. `sistemaControlli`, alla fine di `loadPcd`, toglie il segno a contratti accesi e tutto il pezzo a contratti spenti, quindi `run()` non cambia. Due eccezioni: `STATE_PRE` resta, spento, perche' una regola delle classi lo guarda; nel corpo di una func `native` il pezzo si salta senza toglierlo, perche' la libreria conta le istruzioni. Un `.pcd` senza `CHECK` controlla i contratti come quando e' stato compilato.
- **D6. `CHECK` non conta** nelle impronte di librerie e domande; `verify` lo ignora e verifica sempre tutto.
- **D7. Librerie native**: un corpo tradotto in C++ controlla sempre tipi e contratti, come oggi per i tipi.
- **D8. `-c` con `-b` e `-i`**: tipi e contratti, senza i test. `-l` scritto con `-b` o `-i` resta un errore.
- **D9. `-c` esegue i test**: un test fallito da' codice d'uscita 1, e il riepilogo va su stderr; un programma senza `test` non stampa niente in piu'.
- **D10. `typecheck()`** da sorgente resta com'e': accende e spegne solo i tipi.

## Rischi
- Chi lancia senza opzioni un programma che si affida a un `pre` per fermarsi non si ferma piu': va detto nei manuali, e gli esempi che mostrano un contratto violato vanno lanciati con `-c`.
- `invariant` in un ciclo sta nella testa, e `until` ne ha una copia: `copiaConLabel` copia anche `CHECK`, che non ha etichette.
