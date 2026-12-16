# Tasks

## 1. Riferimento

- [x] 1.1 Compilare tutti i `.cpl` di `test/` (e `test/verifica/`) in una copia scratch con il compilatore attuale e conservare i `.pcd` come riferimento; verifica: un `.pcd` per ogni sorgente che compila

## 2. Buffer di emissione

- [x] 2.1 `emit.c`: `emit_inserisci(pos, pcode, operando)` (emette in fondo e ruota con `emit_rotate`; sposta `emit_ultimaLinea` se `>= pos`) e `emit_cambiaPcode(pos, pcode)` (sostituisce il carattere del pcode sul posto, `assert` sul formato binario); verifica: `make` compila `compiler`, `interpreter`, `asm` senza warning nuovi
- [x] 2.2 Ricontrollare ogni posizione del buffer che `parser.c` conserva (`grep emit_pos`, `initInt`, cornici, blocchi, `intMinPendente`, marche delle comprehension, catene) e annotare in un commento di `varChiudi` quali possono seguire un punto di inserimento alla riduzione di `vardecl` (attesi: solo `initInt` della lista e `emit_ultimaLinea`); verifica: l'elenco è nel commento

## 3. Grammatica e azioni

- [x] 3.1 `cpl2.gram`: `var_apri ::= VAR`, `modif_var` (vuoto, `modif_var LOCAL`, `modif_var CONST`) al posto di `local` in entrambe le `vardecl`, azione `varChiudi`; togliere il nonterminale `local`; rigenerare `cpl2.c`/`cpl2.h`; verifica: lemon esce con 0, nessun conflitto, `make` ricompila
- [x] 3.2 `parser.c`: `constRiga`/`constColonna`/`constByte` registrati in `passaToken` per `TOK_CONST`; `modificatoreVar` con `'const' is repeated` (anche con `inConst`) e `'local' is repeated`; verifica: `const int k := 1 const` e `var int k := 1 local const local` danno l'errore alla posizione del secondo modificatore, codice d'uscita 1
- [x] 3.3 `parser.c`: `varApri`, registro `declVar` riempito da `varSenzaValore`/`varInitChiudi` quando la lista non è `inConst` (nome o nome nascosto, scope, valore sì/no, posizione del nome, `ins`, `store`); `varChiudi` che con `const` in coda riscrive `STORE` -> `STORE_INIT`, inserisce i `CONST` a ritroso aggiornando `initInt`, aggiunge i nomi al `cost` (`nomeCostante` per gli attributi), poi `constChiudi` e `varLocaleChiudi(L&1)`; verifica: `var int a := 1, b := a + 1 const` e `const int a := 1, b := a + 1` danno `.pcd` identici (`cmp`)
- [x] 3.4 `parser.c`: errori rimandati (D3): `constant '<nome>' needs a value`; l'errore del `with` di classe registrato in `varInitApri` e stampato in `varChiudi` con il testo giusto; le scritture registrate da `controllaAssegnabile` mentre la lista è aperta e confrontate con i nomi già dichiarati; verifica: `var int a := 1, b const` -> `constant 'b' needs a value` alla colonna di `b`; `var int a := 1, b := (a := 2) const` -> `'a' is a constant and cannot be assigned` alla seconda `a`; `var int a := (a := 1) const` con una `var int a` esterna in una func compila come la forma con `const`; in un `with` di classe `var int k := 1 const` -> `a constant attribute cannot be inside a with`, `var int k := 1` -> il messaggio di oggi

## 4. Test e documentazione

- [x] 4.1 Confronti di identità del p-code (script nella scratch, non in `test/`): coppie `const ...` / `var ... const` al modulo, in una proc, in un blocco `if`, nel corpo di un `for`, in una classe con due attributi costanti e uno `var` intercalato, con `local` nei due ordini, con una comprehension nell'inizializzatore, in una func con `pre`/`post`/`old`; verifica: tutte le coppie `cmp` uguali
- [x] 4.2 `test/costanti.cpl` + `.out`: casi in coda (lettura, lista, nel ciclo, in una proc) e, sotto `-- errori a runtime`, un `try` che assegna per nome una costante dichiarata in coda; `test/costanti_classe.cpl` + `.out`: attributo `var ... const` scritto da fuori in un `try`; `test/nomi_locali.cpl` (o il suo modulo): `const local` e `local const`; verifica: `./runtest` passa
- [x] 4.3 `test/costanti_err.cpl`: sostituire il caso `var int k := 10 const -> syntax error` con i casi di compilazione nuovi nei commenti (valore mancante, assegnazione nella lista, `const` ripetuto, `local` ripetuto, `with`), verificati a mano con le posizioni; verifica: il file compila con codice 0 e ogni caso commentato dà il messaggio scritto
- [x] 4.4 Ricompilare tutto `test/` e `test/verifica/` e confrontare con il riferimento di 1.1; verifica: `.pcd` identici
- [x] 4.5 `AGENTS.md`: nel paragrafo delle costanti, `var ... const` torna come sinonimo esatto di `const` (stesso p-code, con `local` in qualunque ordine, `'const' is repeated`/`'local' is repeated`), e come lo fa il compilatore (D2/D3: inserimento a ritroso, `STORE_INIT` sul posto, errori rimandati); togliere "the old `var ... const` is a syntax error"; aggiungere in "Adding a p-code"/Wiring che una nuova posizione del buffer conservata durante una lista `var` va aggiornata in `varChiudi`; verifica: `grep -n "var ... const" AGENTS.md` mostra solo il testo nuovo

## Workflow follow-up

- Archiviare la change dopo la revisione (`openspec archive const-in-coda`), aggiornando le spec `constant-variables` e `local-names`.
