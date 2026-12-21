# Tasks

## 1. A: aritmetica e confronti per genere

- [x] 1.1 La tabella dei generi in `aritmetica()` e nei confronti (D1), con il commento `verify ripete queste regole` nei `check_*` di `basetypes.cpp`; verifica: `func float! f(float! a, float! b)` con `result := math.Hypot(a - b, a + b)` non ha obblighi `not proved`; `a mod 2` è `operand refuted`; `s + 1` con `str! s` è `operand refuted`
- [x] 1.2 `test/verifica/aritmetica_generi.cpl` + `.ver`: ogni combinazione di genere per ogni operatore (float/int, str, date/datetime, clocktime, nil possibile), gli errori certi eseguiti in `controesempi.cpl`; verifica: `./verify --all` coincide con il `.ver`, `controesempi` dà i messaggi dell'interprete (`mod not implemented`, `str + with a non str`...)
- [x] 1.3 Confronto vecchio/nuovo `verify --all` su tutte le fixture dopo A; differenze spiegate e `.ver` rigenerati; verifica: `./verify_test.sh` tutto passato

## 2. B: il tipo degli attributi e l'ipotesi "non nil"

- [x] 2.1 `leggiClassi`/`tabellaClasse`: per attributo il tipo (p-code prima del `VAR`), valore iniziale, inizializzatore che esegue codice, `GUARD`; per la classe `CLASS_INVARIANT` (D2); verifica: `VERIFY_UNITA=1` stampa i nuovi campi per `purefunctions.cpl` e `test/verifica/classi.cpl`
- [x] 2.2 `LOADX x` su un'istanza di una classe del modulo con tabella certa: un valore del tipo dichiarato (ancora senza valori, D3 al gruppo 3); `LOAD`/`STORE` nudi di un attributo nei metodi (D8); verifica: lo scenario "un attributo float letto da un parametro" e "un attributo nudo in un metodo"
- [x] 2.3 `Ctx::ipotesiAttributi`, il fatto o l'ipotesi "non nil" (D9), `chiedi` con le ipotesi e le quattro query, gli esiti `proved assuming attributes`/`... laws and attributes`, il riepilogo (D10), `verify_test.sh`; verifica: lo scenario "euclidea" (`proved assuming attributes`), "un'istanza esatta" (`proved`), "senza valore iniziale" (`not proved`), e i `.ver` con leggi (`leggi_ipotesi.ver`) invariati
- [x] 2.4 `test/verifica/attributi_tipi.cpl` + `.ver` con gli scenari di B, casi refutati in `controesempi.cpl`; confronto vecchio/nuovo sulle fixture, `.ver` rigenerati dopo il controllo; verifica: `./verify_test.sh` tutto passato

## 3. C: i valori degli attributi

- [x] 3.1 Le funzioni `atK` e la catena delle versioni (D3, D4): letture, scritture di attributo, scritture di contenitore trasparenti, `lunghezza`/`haChiave` che risalgono le scritture di attributo; verifica: gli scenari "lettura dopo scrittura", "due letture", "un altro oggetto", e `indici_chiavi.ver` invariato
- [x] 3.2 Scritture precise e come chiamata (D5), gli oggetti nuovi (D6); verifica: gli scenari "un parametro scritto da fuori", "un'istanza esatta scritta da fuori", "attributo di un oggetto nuovo", "un oggetto nuovo non è un parametro", "attributo dopo una chiamata"
- [x] 3.3 Gli attributi come ingressi e la loro esattezza (D7); verifica: "un attributo nel controesempio" (`refuted` con `c.n = ...`), "una classe con un invariante" (non `refuted`)
- [x] 3.4 `test/verifica/attributi_valori.cpl` + `.ver` con gli scenari di C (anche aliasing fra due parametri, unione di rami con scritture diverse, ciclo che scrive un attributo), i `refuted` con ingressi eseguiti in `controesempi.cpl`; confronto vecchio/nuovo su tutte le fixture, `.ver` rigenerati dopo il controllo; verifica: `./verify_test.sh` tutto passato

## 4. Documentazione

- [x] 4.1 `docs/verify in cpl2.md`: gli esiti (sezione 4, `proved assuming attributes` e l'ipotesi che esclude), che cosa conosce dei valori (5.5: float, stringhe, date, attributi, l'aliasing nei controesempi), le scritture precise; esempi con l'output di `./verify`; sezione 8 aggiornata; verifica: gli esempi danno l'output scritto
- [x] 4.2 `verify.cpl` (le voci chiuse e quello che resta), `AGENTS.md` (sezione `verify`: D1-D10 in breve, il conteggio di `verify_test.sh`), il commento in `purefunctions.cpl` sull'esito di `verify` con `var float! x := 0.0, y := 0.0`; verifica: `./verify purefunctions` dà quello che dice il commento
- [x] 4.3 `openspec validate attributi-verify --strict`; verifica: valido

## 5. Integrazione

- [x] 5.1 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati
- [x] 5.2 Callgrind non serve (solo `verify`); tempo di `./verify_test.sh` prima e dopo, annotato in `AGENTS.md` se cresce molto; verifica: il tempo misurato

## Workflow follow-up

- Archiviare la change solo quando lo chiede il responsabile del progetto (`openspec archive attributi-verify --yes`), poi `openspec validate --specs --strict`.
