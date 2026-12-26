# Design

## Decisioni
- **D1. Il post si eredita, il pre no.** Senza un `pre` la ridefinizione accetta di piu', ed e' giusto. Un `pre` piu' severo si puo' decidere solo con una dimostrazione: lo dice `verify`. (Confermato dal proprietario, 2026-12-26.)
- **D2. Sempre, anche senza `-c`**, come tutti i contratti. Un'opzione che li spegne tutti sara' un'altra change. (Confermato.)
- **D3. I valori sono quelli passati da chi chiama.** Se la ridefinizione assegna un parametro, il `post` della base vede quello di prima. Un parametro `@` nomina la variabile di chi chiama.
- **D4. Vale solo se all'ingresso valevano i pre della base** (regola di Eiffel, trovata durante la change): per i valori in piu' che la ridefinizione accetta la base non prometteva niente. Un `pre` che non si puo' valutare (nil) conta come falso, e cosi' lo stato di un metodo dentro un `with`.
- **D5. Non si ereditano** i `post` che nominano una variabile del corpo o un parametro (non `@`) assegnato dal corpo: parlano di valori che chi chiama non conosce. Il secondo caso l'hanno trovato le prove casuali: `verify` avrebbe dimostrato il falso.
- **D6. Chi promette.** Ogni classe non `not liskov` promette i post dei suoi metodi, anche di quelli che non ridefinisce; ogni classe passa quelli che ha ereditato. `Init` e `Done` sono fuori, i metodi generici anche. Una classe di un `.pcd` senza `LISKOV` non si controlla.
- **D7. Un segno nel p-code.** `POSTS` prima dei post di un metodo: senza, un `.pcd` di prima non promette niente e gira come girava. Non conta nelle impronte di librerie e domande.
- **D8. Costo zero per gli altri.** `calcolaPromesse` a `ENDCLASS`; solo un metodo con promesse da mantenere si lega con `methObjInv`, che chiama `chiamaPromesse`: un frame del metodo della base per i salvataggi di `old`, i `pre` e i `post`. Il corpo gira con `ciclo()`: nessuna nuova chiamata di `run()`.
- **D9. `verify`.** Alla ridefinizione: la testa della base rieseguita all'ingresso, i suoi post alla fine. Un `post of` si confuta anche con valori approssimati se il cammino e' certo e nessun valore possibile lo soddisfa (`Obbligo::sempre`). Su un ricevente non esatto `pre of C.m` non e' mai `refuted` e non diventa un'ipotesi: una derivata puo' accettare di piu'. Il contratto di una base di un altro modulo e' `not proved`, con il motivo.

## Rischi
- Un errore dentro un `post` ereditato ferma il programma come quello di un `post` scritto li'.
- La chiamata di un metodo con promesse costa la valutazione dei contratti della base.
