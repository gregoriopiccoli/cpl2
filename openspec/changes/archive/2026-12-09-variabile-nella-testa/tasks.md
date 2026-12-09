# Tasks

## 1. Preparazione

- [x] 1.1 Salvare il p-code di riferimento: compilare ogni `test/*.cpl` e `test/verifica/*.cpl` con il `compiler` attuale in una directory temporanea (fuori da `test/`). Verifica: un `.pcd` per ogni sorgente che compila
- [x] 1.2 Prova della grammatica (D5): aggiungere a `cpl2.gram` le sole regole nuove di `for_var`, `foreach_in` (con il marcatore `for_each ::= FOR EACH`), `dcompr_in`, `dcompr_zip`, comprese le forme miste, con azioni vuote, e rigenerare con `lemon`. Verifica: lemon esce con 0 e senza conflitti; con un sorgente di prova compilano le teste con `int`, `int!`, `int|str`, `array[int]`, `int with this > 0`, una classe, `modulo.Tipo`. Se ci sono conflitti, fermarsi e tornare al design

## 2. Riserva e attivazione nel compilatore

- [x] 2.1 `parser.c`: dividere `variabileDiBlocco` in riserva (conflitti, anche fra i due nomi della stessa testa; nome nascosto; `scopeDichiara`) e attivazione (coppia `vis`/`nas` nel blocco aperto), lasciando invariato il comportamento delle chiamate esistenti (`var` nei blocchi, `catchApri`). Verifica: `make && ./runtest` passa e il p-code di tutti i fixture è identico al riferimento di 1.1 (`cmp`)
- [x] 2.2 Blocco di testa: apertura e chiusura di un blocco che avvolge testa e corpo (D1), usato solo dalle forme con il tipo. Verifica: come 2.1, nessun cambiamento del p-code esistente

## 3. `for` con il tipo

- [x] 3.1 `cpl2.gram`/`parser.c`: `for_var ::= FOR type ID ASSIGN` apre il blocco di testa, riserva ed emette `BLOCK_VAR i.<n>` (D2); `for_init` attiva dopo inizio/fine/passo e usa il nome nascosto per `FOR_TO`/`FOR_DOWNTO`/`FOR_NEXT`; la chiusura del `for` chiude anche il blocco di testa. Rigenerare `cpl2.c`/`cpl2.h`. Verifica: `./compiler` + `./asm` su `for int i := 1 to 3` mostra `INT_TYPE`, `BLOCK_VAR i.1`, ..., `FOR_TO i.1`
- [x] 3.2 `test/variabile_testa.cpl` + `.out` (nuovo), parte `for`: `to`, `downto`, `step`, cicli annidati con nomi diversi, due cicli successivi con lo stesso nome, un nome del modulo dentro una proc, l'espressione di inizio che legge un nome esterno; in fondo, tra gli errori runtime in `try`/`catch`: `? i` dopo il ciclo (`name not found`) e `for float x := 1 to 3`. Verifica: `make && ./runtest` passa
- [x] 3.3 `test/variabile_testa_err.cpl` (nuovo, compile-only): in commento, con il messaggio atteso verificato a mano, `var int i` seguito da `for int i := ...` e due `for int i` annidati (`name 'i' is already declared outside this block`). Verifica: le prove a mano danno i messaggi scritti e `./runtest` passa
- [x] 3.4 `AGENTS.md`, paragrafo del `for`: la forma con il tipo, il blocco di testa, la variabile che non esiste dopo il ciclo. Verifica: rilettura del paragrafo contro le specs

## 4. `for each` con il tipo

- [x] 4.1 `cpl2.gram`/`parser.c`: azioni di `foreach_in` con il tipo (blocco di testa, riserva, `BLOCK_VAR` per ogni variabile, nomi nascosti in `foreachloop`), attivazione in `foreach_src` dopo la collezione, chiusura del blocco di testa alla fine del ciclo; `controllaForeach` solo per le forme senza tipo. Rigenerare. Verifica: `./asm` mostra `BLOCK_VAR` prima della collezione e `FOREACH_VAR v.<n>`/`FOREACH_KEY k.<n>`
- [x] 4.2 Forme miste: l'azione stampa `declare both 'v' and 'k' in the loop head, or neither` alla posizione del nome senza tipo (con `diagPos` + riga e `^`), conta l'errore e prosegue. Verifica: `for each int v, k in [1]` e `for each v, int k in [1]` danno il messaggio e il codice d'uscita 1
- [x] 4.3 Fixture, parte `for each`: valore e chiave su array e dict, la tupla con una variabile, `with` che usa la variabile, la collezione che vede un nome del modulo dentro una func, promozione `float`, `var v` nel corpo; in `try`/`catch`: `? v` dopo il ciclo e, con `--typecheck` (`runtest` lo passa), `for each int v in [1, "a"]` con il messaggio che nomina `v` e non `v.<n>`; in `_err.cpl`, in commento, le due forme miste e `var v` nel corpo (`already declared outside this block`). Verifica: `./runtest` passa e le prove a mano danno i messaggi scritti
- [x] 4.4 `AGENTS.md`, paragrafo del `for each` e "Block scopes": la forma con il tipo, la regola delle due variabili, il blocco di testa. Verifica: rilettura contro le specs

## 5. Comprehension con il tipo

- [x] 5.1 `cpl2.gram`: `compr_in`, `dcompr_in` e `dcompr_zip` prendono la fine dell'espressione dal marcatore `for_each` invece di `emit_pos()` (D3). Verifica: p-code di tutti i fixture identico al riferimento (`cmp`)
- [x] 5.2 `parser.c`: la riscrittura dell'espressione in `array_compr`/`dict_compr` (copia, rotazione, troncamento, riemissione riga per riga con la sostituzione nei soli pcode elencati in D3), applicata solo se la testa ha dichiarato delle variabili; chiusura del blocco di testa. Verifica: `./asm` su `[v * 2 for each int v in a]` mostra `LOAD_LOCAL v.<n> <pos>` dentro il ciclo e nessun accesso a `v`
- [x] 5.3 `usati` (D4): salvare la lunghezza in `lsq`/`lbr` e togliere alla riscrittura le voci del nome dichiarato aggiunte dopo. Verifica: in un metodo, una comprehension `[v for each int v in a]` con un `var v` nel modulo non produce `CLASSUSE v` (`./asm`)
- [x] 5.4 Fixture, parte comprehension: array con una e due variabili, `with`, dict con `v,k` e parallela `v:w`, comprehension annidate (interna con il tipo e stesso nome, interna senza tipo che usa la variabile esterna, interna con il tipo dentro l'espressione di una con il tipo), `@v` in una chiamata nell'espressione, dentro un metodo, una comprehension con il tipo dentro un `post`; in `try`/`catch`: `? v` dopo l'espressione. In `_err.cpl`, in commento: `[v for each v, int k in [1]]`. Verifica: `./runtest` passa
- [x] 5.5 `AGENTS.md`, paragrafi delle comprehension: la forma con il tipo, la riscrittura dell'espressione e l'elenco dei pcode sostituiti; nella sezione "Adding a p-code" una riga: un pcode nuovo che porta un nome di variabile va aggiunto a quell'elenco; il limite noto dell'assegnabilità (Risks). Verifica: rilettura contro design e specs

## 6. verify

- [x] 6.1 `verify.cpp` (D7): una variabile scritta da `FOREACH_VAR`/`FOREACH_KEY` è un valore qualunque del suo tipo dichiarato. Verifica: un caso nuovo in `test/verifica/` con `for each int! v in a` e un'operazione su `v` dà `operand proved` (aggiornare il `.ver`), e `./verify_test.sh` passa
- [x] 6.2 `AGENTS.md`, sezione `verify`: le variabili di `for each` hanno il tipo dichiarato. Verifica: rilettura

## 7. Integrazione

- [x] 7.1 `make && ./runtest`, `./repl_test.sh`, `./verify_test.sh`. Verifica: tutti escono con 0
- [x] 7.2 `cmp` del p-code di tutti i fixture esistenti con il riferimento di 1.1. Verifica: nessuna differenza; i fixture nuovi sono esclusi
- [x] 7.3 Le specs della change contro i fixture: ogni scenario di `loop-variable-declaration` e degli scenari nuovi delle quattro capability modificate è coperto da una riga del fixture o da una prova a mano annotata in `_err.cpl`. Verifica: elenco scenario -> riga, controllato

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare la change (`openspec archive variabile-nella-testa`) dopo la revisione.
