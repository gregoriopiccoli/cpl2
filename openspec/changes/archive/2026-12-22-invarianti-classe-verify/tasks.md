# Tasks

## 1. Valutazione

- [x] 1.1 `invarianteDi(cls, r)`: l'ordine di `calcolaInvarianti` (basi senza ripetizioni, poi i propri), ogni `C.invariant.<k>` con `condizione`, `and`, effetti e approssimazione come per gli stati (D1); `VERIFY_UNITA=1` stampa gli invarianti della gerarchia; verifica: la stampa su `test/verifica/invarianti.cpl`

## 2. Obblighi

- [x] 2.1 Fine dei metodi non `local` e di `Init` (D2); verifica: lo scenario "un metodo che rompe l'invariante" (`refuted`) e "un metodo che lo conserva"
- [x] 2.2 `C()` con `costruzioneNota` e con inizializzatori opachi (D2); verifica: lo scenario "valori iniziali che violano l'invariante"
- [x] 2.3 `STOREX` da fuori, con la scrittura precisa (D2, D4); verifica: lo scenario "una scrittura che rompe l'invariante"

## 3. Ipotesi

- [x] 3.1 All'ingresso dei metodi e alla prima lettura di un attributo di un'istanza da fuori, in `Ctx::ipotesiAttributi` (D3); verifica: lo scenario "un overflow escluso dall'invariante"

## 4. Fixture e confronto

- [x] 4.1 `test/verifica/invarianti_classe.cpl` + `.ver` con gli scenari; i `refuted` in `controesempi.cpl` (D5); verifica: `./verify_test.sh`
- [x] 4.2 Confronto vecchio/nuovo `verify --all` su `test/verifica` e `test/` (nessun `proved` perso, ogni `refuted` nuovo controllato con l'interprete); `.ver` rigenerati dopo il controllo; tempo misurato

## 5. Documentazione e integrazione

- [x] 5.1 `docs/verify in cpl2.md` (obbligo nella tabella, ipotesi), `docs/classi in cpl2.md` 10, `docs/esempi di leggi.cpl` (la nota su `Conto` e l'output finale), `verify.cpl` 7.1, `AGENTS.md`
- [x] 5.2 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; `openspec validate invarianti-classe-verify --strict`
