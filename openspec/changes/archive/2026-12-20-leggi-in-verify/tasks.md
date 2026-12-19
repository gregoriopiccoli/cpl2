# Tasks

## 1. Coerenza funzionale (D1, D2)

- [x] 1.1 Controllare che ogni valore opaco nuovo abbia un `i` proprio (identita' degli oggetti)
- [x] 1.2 Simboli `declare-fun` per le func pure e le astratte pure del modulo con risultato `int`/`bool`; la versione dello stato aggiornata da `effetti()`
- [x] 1.3 `chiamataRisolta` e la chiamata di un valore `@a`: il risultato e' l'applicazione; registro delle applicazioni dell'unita'
- [x] 1.4 Rieseguire tutti i `.ver`: annotare ogni esito cambiato (atteso solo `not proved` -> `proved`)

## 2. Leggi (D3)

- [x] 2.1 Le leggi utilizzabili per soggetto (a una riga, soggetto puro, tipi dei parametri ammessi) e i loro schemi; `VERIFY_UNITA=1` elenca le escluse con il motivo
- [x] 2.2 Istanziazione: legare i parametri dagli argomenti delle applicazioni, eseguire `law.s.n` in modo ipotesi (`ok -> risultato`), due giri al massimo
- [x] 2.3 Appartenenza degli argomenti ai tipi dei parametri della legge nella condizione dell'istanza

## 3. Esito (D4)

- [x] 3.1 Seconda query con le ipotesi di legge; `proved assuming laws`; riepilogo `(<l> assuming laws)`; `--all`
- [x] 3.2 `test/verifica/leggi_ipotesi.cpl` + `.ver` (simmetria di un'astratta, coerenza di una func pura, stato cambiato, legge con il corpo non usata, legge con overflow nella condizione); `verify_test.sh`

## 4. Documentazione

- [x] 4.1 `docs/verify in cpl2.md` (esiti, sezione sulle leggi, "Cosa non c'è ancora"), `docs/leggi in cpl2.md` ("Cosa non c'è ancora"); esempi eseguiti
- [x] 4.2 `AGENTS.md` (sezione `verify`), `todo.md` (voce 44)
