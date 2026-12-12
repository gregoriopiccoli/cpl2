# Tasks

## 1. Preparazione

- [x] 1.1 Salvare il p-code di riferimento: compilare ogni `test/*.cpl` e `test/verifica/*.cpl` con il `compiler` attuale in una directory temporanea (fuori da `test/`). Verifica: un `.pcd` per ogni sorgente che compila

## 2. Grammatica e parole riservate

- [x] 2.1 `parser.c`: `all`, `exists` in `getTokenCodeFromString` e `testiToken[]`. Verifica: `var int all := 1` dà l'errore di sintassi con l'hint della parola riservata
- [x] 2.2 `cpl2.gram`: le regole di D1 con le azioni di D2 (blocco di testa in `quant_q`, riserva in `testa_var`, attivazione in `quant_testa`, esito e chiusura in `lexpr ::= quant_testa lexpr`), funzioni di appoggio in `parser.c`; rigenerare `cpl2.c`/`cpl2.h`. Verifica: lemon esce con 0 senza conflitti; `./asm` su `? all int v in [1] : v > 0` mostra lo schema di D2; `cmp` del p-code dei fixture esistenti con il riferimento di 1.1: nessuna differenza

## 3. Test

- [x] 3.1 `test/quantificatori.cpl` + `.out` (nuovo): `all`/`exists` vero e falso su array, dict (valore e chiave), tupla, enum; intervalli `to`/`downto`/`step`; cortocircuito con una func che stampa; `implies` come protezione; domini vuoti; annidati; la collezione che vede il nome del modulo in una func; il predicato fino in fondo e fra parentesi; uso in `pre`, `post` con `old`, `assert`, `if`, assegnazione, un `begin` con `post`, un metodo; in fondo, in `try`/`catch`: `? v` dopo il quantificatore, predicato non bool, `all int v in [1, "a"] : true` (con `--typecheck`, messaggio con `v`), indice fuori range non protetto. Verifica: `make && ./runtest` passa
- [x] 3.2 `test/quantificatori_err.cpl` (nuovo, compile-only): in commento, con il messaggio verificato a mano, testa senza tipo, forma mista, nome già dichiarato, `all`/`exists` come nome, quantificatore come operando di `and` senza parentesi. Verifica: le prove a mano danno i messaggi scritti e `./runtest` passa

## 4. verify

- [x] 4.1 Caso di prova con `verify --all` su un `post` con `all` sulla collezione e uno sull'intervallo; aggiungere il modello di un pcode solo se l'unità si ferma con `unsupported` o la pila non torna (D3). Verifica: nessun `unsupported`, gli obblighi che dipendono dall'esito non sono né `proved` né `refuted`
- [x] 4.2 `test/verifica/quantificatori.cpl` + `.ver` (nuovo): gli scenari di `contract-verifier`. Verifica: `./verify_test.sh` passa

## 5. Documentazione

- [x] 5.1 `AGENTS.md`: paragrafo sui quantificatori (grammatica, precedenza, p-code, variabili, cortocircuito, `verify`). Verifica: rilettura contro le specs
- [x] 5.2 `purefunctions.cpl` §15.1: il tipo della variabile ora è obbligatorio (regola della testa), riferimento alla change. Verifica: `./compiler purefunctions.cpl` esce con 0

## 6. Integrazione

- [x] 6.1 `make && ./runtest`, `./repl_test.sh`, `./verify_test.sh`. Verifica: tutti escono con 0
- [x] 6.2 `cmp` finale del p-code dei fixture esistenti con il riferimento di 1.1. Verifica: nessuna differenza
- [x] 6.3 Ogni scenario delle specs ha una riga di fixture, un caso di `test/verifica/` o una prova a mano annotata. Verifica: elenco scenario -> riga, controllato

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare la change (`openspec archive quantificatori`) dopo la revisione.
