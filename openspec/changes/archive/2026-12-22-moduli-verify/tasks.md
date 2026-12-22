# Tasks

## 1. Il modulo come struttura (nessun cambiamento di comportamento)

- [x] 1.1 `struct Modulo` con le tabelle del programma, `M` corrente, la guardia RAII; la lettura del `.pcd` in una funzione (D1); verifica: ogni `.ver` di `test/verifica` identico, `verify --all` identico su tutte le fixture di `test/`

## 2. Lettura

- [x] 2.1 Trovare i moduli come l'interprete, ricorsivo, ognuno una volta; i casi `.pcd` assente, vecchio, con errori (D2); `VERIFY_UNITA=1` stampa i moduli letti; verifica: un programma con due moduli e un ciclo di import
- [x] 2.2 Il codice di modulo di ogni modulo letto eseguito in silenzio (tipi, costanti, alias, enum) (D2)
- [x] 2.3 L'obbligo `import q` (D2, D4); verifica: lo scenario "un modulo che non c'è"

## 3. Chiamate e nomi

- [x] 3.1 `q.f(x)` e i nomi presi con `from`, risolti cambiando `M` per testa e coda, `pre of q.f` (D3); verifica: gli scenari "un pre violato in un altro modulo" e "un post di un altro modulo come ipotesi"
- [x] 3.2 `q.C()` e i metodi su un'istanza esatta di `q.C` (D3)
- [x] 3.3 `q.x` letto e scritto, `from q import x`, l'obbligo `name x of q` (D4); verifica: gli scenari dei nomi

## 4. Tipi

- [x] 4.1 Alias, enum, classi di altri moduli in `valutaTipi`, `tipoDiModulo`, `derivaDa`, `class C` (D5); verifica: lo scenario "una classe di un altro modulo come tipo"

## 5. Fixture e confronto

- [x] 5.1 Fixture in `test/verifica/` (un modulo e un programma che lo usa), i `refuted` in `controesempi.cpl`; `verify_test.sh` deve compilare anche i moduli (oggi compila ogni `.cpl` della directory)
- [x] 5.2 Confronto vecchio/nuovo `verify --all` su `test/verifica` e `test/` (nessun `proved` perso, ogni `refuted` nuovo controllato con l'interprete); `.ver` rigenerati dopo il controllo; tempo misurato

## 6. Documentazione e integrazione

- [x] 6.1 `docs/verify in cpl2.md` (1, 3, 5.4, 8), `docs/moduli in cpl2.md`, `verify.cpl` (1.11, 2.3-2.5, 5.3, 6.3, 6.4, 6.6, 8.1), `AGENTS.md`
- [x] 6.2 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; `openspec validate moduli-verify --strict`
