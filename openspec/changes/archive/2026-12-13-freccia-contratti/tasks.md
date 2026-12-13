# Tasks

## 1. Misure di partenza

- [x] 1.1 Prima di toccare il codice salvare il p-code di tutte le fixture di `test/` e di `test/verifica/` (compilate in una copia), per il confronto byte per byte dopo la modifica

## 2. Scanner e token

- [x] 2.1 `TOK_FRECCIA`: lo scanner riconosce `>>` accanto a `>=` (`parser.c`), riga `[TOK_FRECCIA]="'>>'"` in `testiToken[]`, token dichiarato in `cpl2.gram`; verificare che `var bool b := 1 >> 2` dia `syntax error: unexpected '>>', ...`
- [x] 2.2 `passaToken` ricorda riga e byte di `>>` e la fine (byte) dell'ultimo token passato, dalla posizione dello scanner; verificare a mano su una riga con un commento `--` finale che la fine non includa il commento

## 3. Grammatica

- [x] 3.1 In `cpl2.gram` `firma_fine` (vuoto, `corpoApri`) e `freccia` al posto di `corpo_eol` in `funcdecl`/`procdecl` (D2), con `freccia_pre_apri`, `freccia_pre` e `freccia_dopo`; rigenerare `cpl2.c`/`cpl2.h` e verificare lemon con zero conflitti
- [x] 3.2 `begin_apri ::= begin_testa freccia EOL` con `begin_testa` (`BEGIN` / `BEGIN STR_CONST`, `beginApri`) e le precedenze di D3; rigenerare e verificare zero conflitti e che `begin "passo" x >= 0 >> x > 0` prenda `"passo"` come etichetta (`./asm`)
- [x] 3.3 Confrontare il p-code di tutte le fixture con quello salvato in 1.1: identico byte per byte

## 4. Azioni: pre, post e messaggi

- [x] 4.1 `freccia_pre_apri`/`freccia_pre`: `contrattoApri`, la condizione, il testo di `A` come `STR_CONST` e `PRE 2` (o `PRE 1` se `A` è su più righe), `contrattoChiudi` (D4); verificare con `./asm` su `func int r(int n) n >= 0 >> result >= 0` che il `PRE` venga dopo `STATE_PRE` e i salvataggi di `old`, prima dei `pre` del corpo
- [x] 4.2 `freccia_dopo` e la chiusura di `B`: `contrRiga` dalla posizione di `>>`, `contrattoApri`, `postApri`, la condizione, il testo come `STR_CONST`, `contrattoChiudi`, `postChiudi(2)` (o `1`); verificare con `./asm` che il post finisca in fondo al corpo prima dei `post` del corpo, con la sua `LINE`, e in un `begin` riscritto con i nomi nascosti delle var del blocco
- [x] 4.3 Verificare con `./asm` che le chiamate in `A` e `B` abbiano il flag `P` e che `old.x` in `A` sia `'old' can only be used in a post condition`

## 5. Test

- [x] 5.1 `test/freccia_contratti.cpl` + `.out`: le tre forme in func, proc, metodi e `begin` (con e senza etichetta, `A` tra parentesi che comincia con una stringa), `old` e `result` in `B`, ordine con i `pre`/`post` del corpo, un `begin` con `>> k = 5` e `var int k := 5`, una classe con stati (`proc Close() Opened >> Closed` dentro il `with`, `func bool Open(bool ok) >> iif(result, Opened, Closed)`), un commento in fondo alla riga della freccia; in fondo, sotto `-- errori a runtime`, in try/catch: pre e post della freccia violati (messaggio col testo e riga della firma), condizione su più righe (`pre failed`), chiamata non pura, condizione non bool, `Close()` fuori stato (messaggio del pre implicito); `./runtest` passa
- [x] 5.2 `test/freccia_contratti_err.cpl` (solo compilazione): errori attesi nei commenti, verificati a mano col codice d'uscita: freccia prima dei modificatori, freccia su `abstract`, `>>` in un'espressione, `old` in `A`
- [x] 5.3 `test/verifica/freccia_contratti.cpl` + `.ver`: una funzione con `A >> B` chiamata con un argomento che viola `A` (`pre of f` refuted) e una con `B` dimostrato; compilare in una copia, `./verify --all`, confrontare; se c'è un refuted aggiungere il caso a `controesempi.cpl`/`.out` e verificarlo
- [x] 5.4 `make` senza warning, `./runtest` tutto verde, tutti i `.ver` di `test/verifica/` invariati

## 6. Documentazione

- [x] 6.1 `AGENTS.md`: un paragrafo "Contract arrow" (forma, posizione, traduzione in `pre`/`post`, messaggio col testo, `begin` e precedenza dell'etichetta, fixture, spec e change) e il rimando nei paragrafi dei contratti e di `begin`
- [x] 6.2 `stati.cpl` sezione 10: da proposta a implementata (cosa è fatto, cosa resta fuori), più i rimandi in 5.1, 8.f e 9; verificare che il file compili
