# Tasks

Le parti 1-3 si possono usare da sole, scrivendo domande ed esiti a mano.

## 1. Compilatore

- [x] 1.1 Token `=?` e impronta nello scanner; nessuna fixture cambia `.pcd`
- [x] 1.2 `=?` in testa a corpi, corpi separati e `begin`, prima di `pre`/`post`; errori di posizione, doppio, esito sconosciuto
- [x] 1.3 `QUESTION` con frase, esito e impronta calcolata (D3)

## 2. Interprete e traduzione

- [x] 2.1 `QUESTION` senza effetto; `callgrind` di `fib` e del ciclo di metodi: solo avvio
- [x] 2.2 `native auto`: stesso C++ e stessa impronta della libreria con e senza `=?`

## 3. verify

- [x] 3.1 Elenco delle domande, riga di riepilogo, codice d'uscita invariato

## 4. elaborate

- [x] 4.1 Opzioni, `--list`, `--dry-run`, assistente mancante
- [x] 4.2 Richieste e lettura della risposta (D6, D7)
- [x] 4.3 Inserimento delle voci; `-?` nel corpo e nel `begin` (D8)
- [x] 4.4 Controlli, tentativi, regole degli esiti (D2, D9)
- [x] 4.5 Esecuzione con limite di tempo, `file` e `--run` (D10)
- [x] 4.6 Scrittura unica e file cambiato nel frattempo; rapporto

## 5. Test

- [x] 5.1 Fixture di `=?` in `test/` e `test/verifica/`; che cosa fa scadere l'impronta e che cosa no
- [x] 5.2 `elaborate_test.sh` con assistenti finti: `trovaMax` smentito, corretto e `ok`; `ask`; risposte malformate; `assume`; codice cambiato; ciclo infinito; `file`
- [x] 5.3 Una prova vera con un assistente, solo con il consenso dell'utente sul comando e sul sorgente da mandare
- [x] 5.4 Tutte le suite

## 6. Documentazione

- [x] 6.1 `docs/elaborazione in cpl2.md`, con le istruzioni per l'assistente
- [x] 6.2 `docs/cpl2 per LLM.md`, `docs/verify in cpl2.md`, `AGENTS.md`, nota in `typedhole.cpl`
