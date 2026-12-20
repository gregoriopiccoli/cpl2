# Tasks

## 0. P-code con errori

- [x] 0.1 In `verify.cpp` accettare solo `PCODEEND 0` (oggi basta che `PCODEEND` ci sia); verifica: `./verify t` dopo `./compiler t.cpl` stampa `verify: t.pcd has errors` ed esce con 2, e un caso in `verify_test.sh`

## 1. La tabella delle classi

- [x] 1.1 In `dividiInUnita` leggere per ogni classe del modulo attributi, metodi (genere, parametri, pure, protetto, generico con parametri di tipo e valore, tipi di risultato e parametri), enum, stati con nome, `CLASSUSE`, basi e interfacce separate; verifica: `VERIFY_UNITA=1 ./verify c3` stampa la tabella delle classi di `c3`
- [x] 1.2 Un commento in `pcodeEndClass::exec` (interpreter.cpp) che rimanda alle regole duplicate in `verify.cpp`; verifica: rilettura

## 2. Le regole

- [x] 2.1 Espansione delle basi con attributi ripetuti, metodo ridefinito come attributo, attributo/metodo da due basi, ridefinizioni pure, protette e generiche; verifica: casi in `test/verifica/dichiarazioni_classi.cpl` con i messaggi dell'interprete
- [x] 2.2 Nomi bloccati (propri e delle basi) contro i membri; verifica: `./verify c3` confuta `class cattura` con il messaggio dell'interprete
- [x] 2.3 Metodi speciali e accessori (tipi confrontati solo se modellati); verifica: casi nel test
- [x] 2.4 Conformita' a un'interfaccia del modulo; verifica: caso nel test
- [x] 2.5 Basi e interfacce di altri moduli o generiche: `not proved` salvo violazioni certe; verifica: caso con un modulo importato nel test

## 3. L'obbligo e il rapporto

- [x] 3.1 L'obbligo `class <Nome>` all'`ENDCLASS` nell'unita' del modulo, errore certo quando confutato, riga `  error:` nel rapporto; verifica: `verify --all` sul test
- [x] 3.2 Rigenerare i `.ver` con classi dopo aver controllato che le righe nuove siano tutte `proved`; verifica: `./verify_test.sh` passa
- [x] 3.3 Confronto dei messaggi `error:` con l'interprete (un programma per regola); verifica: messaggi identici

## 4. Documentazione e controllo finale

- [x] 4.1 `docs/verify in cpl2.md`: l'obbligo `class`, la riga `error:`, "Cosa non c'e' ancora" che rimanda a `verify.cpl`; verifica: gli esempi danno l'output scritto
- [x] 4.2 `verify.cpl`: segnare come fatte le voci 1.1-1.7; `AGENTS.md`, `todo.md`; verifica: rilettura
- [x] 4.3 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati
