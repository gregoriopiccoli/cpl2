# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; copia del binario `interpreter` attuale e tempo di `fib(32)` (copia di prova di `fib.cpl`, 7 esecuzioni) come riferimento

## 2. Layout e sentinella in `contextObj`

- [x] 2.1 `struct layout` (D1), `proprio` + `forma` in `contextObj` al posto di `nomi`/`posizioni`, copia e assegnamento cancellati; tutti i metodi esistenti passano da `forma`; `make` e `./runtest` verdi senza ancora condividere niente
- [x] 2.2 `theUninit` (oggetto globale bloccato) e le regole D2: `posizioneDi` solo per i dichiarati, `aggiungi` che dichiara uno slot `theUninit` o rifiuta il doppio, `slotDichiarato`, `printNomi` che salta i non dichiarati; `LOAD_LOCAL`/`STORE_LOCAL` (exec e percorso veloce) con il controllo sullo slot dichiarato; `./runtest` verde
- [x] 2.3 `prepara(layout*)`, `dichiaraSlot(pos,tipo,valore)` con adattamento e check, `svuota()` che torna a `&proprio`, copia privata del layout per i nomi fuori layout (D4)

## 3. Layout delle funzioni e chiamate

- [x] 3.1 `shared_ptr<layout>` in `procObj`, costruito in `makeProcOrFunc` (parametri, poi `P_VAR`/`P_VAR_STORE` del corpo, D3) e copiato in `methObj`, `methFuncObj`, `unboundMethObj`, `unboundMethFuncObj`; verificare con una stampa temporanea (poi tolta) il layout di `fib`, di una proc con `var` in un ramo `if` e di un metodo
- [x] 3.2 `procObj::call` prepara il frame sul layout; `initParms` dichiara i parametri per posizione (D5), anche quelli con default; `./runtest` verde con `--typecheck`

## 4. Test

- [x] 4.1 `test/frame_layout.cpl` + `.out`: lettura prima del `var` che trova il nome del modulo, `var` in un ramo non eseguito seguito da lettura e assegnamento, frame riusato tra due proc diverse alternate e ricorsione, metodo con locali e campo, default che legge un parametro precedente; output identico a quello del binario di riferimento
- [x] 4.2 Casi che terminano il programma, verificati a mano contro il binario di riferimento (stesso messaggio): `var` eseguito due volte in un `while`, `for` prima del `var` della sua variabile, default che legge un parametro successivo; aggiunti come forme compile-only a `test/type_check_err.cpl` o a un nuovo `test/frame_layout_err.cpl` con le attese nei commenti
- [x] 4.3 Con `./asm` e un `.pcd` modificato a mano (un `var` rinominato solo nel corpo, cioe' fuori layout): l'output resta corretto (copia privata, D4)

## 5. Verifica complessiva e documentazione

- [x] 5.1 `make && ./runtest` verde; `./interpreter --gc` su `test/q2.pcd` senza oggetti persi rispetto al riferimento
- [x] 5.2 `fib(32)` con il nuovo binario contro il riferimento (7 esecuzioni ciascuno, stessa `.pcd`); riportare i numeri
- [x] 5.3 `AGENTS.md` ("Wiring"): layout condiviso dei frame, `theUninit` e la regola "non dichiarato = invisibile", copia privata, il vincolo sul ciclo di vita (frame che sopravvivono alla chiamata richiederanno uno `shared_ptr`)

## Workflow follow-up

- Commit (in italiano) con soli i sorgenti toccati.
- Archiviare il change dopo la revisione.
- Passi successivi possibili: layout per classe delle istanze (e inline cache su `LOADX`), errore "non ancora inizializzata" in lettura.
