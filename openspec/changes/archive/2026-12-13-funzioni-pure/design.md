# Design

## Context

- `local` dopo i parametri è il nonterminale `local(L)` di `funcdecl`/`procdecl` (`cpl2.gram`
  65-69), che `funzioneLocaleChiudi` trasforma in `LOCAL f` dopo `ENDFUNC`/`ENDPROC`. Il corpo
  comincia con `corpo_eol` → `corpoApri`, che già emette `STATE_PRE` (stati-classi) come primo
  pcode del corpo; `makeProcOrFunc` lo vede mentre salta il corpo e pone `procObj::protetto`.
- `emitCall(int v)` (`parser.c`) scrive `CALL <n> [N][S]` senza conoscere lo stato del parser;
  `leggiOperandoCall` (`pcodeinterp.h`) legge le lettere `N S V`; `makePCode` sceglie
  `pcodeCallRibalta`, `pcodeCallNamed` o `pcodeCall`. `pcodeCall::exec` è nel percorso caldo e non
  deve cambiare. I costruttori tipizzati emettono `CALL` con `emit_i` direttamente.
- Il compilatore ha già tutto quello che serve per i controlli sui nomi: la pila di scope con i
  parametri per referenza (`scope::rif`), le costanti (`scope::cost`), i membri della classe,
  `controllaAssegnabile` (unico punto per le scritture di nomi nudi), `emitAccessoNome` (letture
  e scritture), `fineThis`/`fineThismodule`, e un meccanismo di controllo a fine sorgente
  (`inserisciClassUse`).
- `pre`/`assert`/`assume` sono regole `PRE expr` ecc. senza un nonterminale di apertura; `post`
  ha già `post_apri`. La condizione di un `with` di classe è compilata in uno scope di funzione
  aperto da `withClasseApri`.
- I built-in si registrano con macro che leggono lessicalmente `bi_modulo`/`bi_metodi`
  (`NATIVE_MODULE`, `NATIVE_METHODS`).

## Goals / Non-Goals

**Goals:**
- `pure` su func/proc/metodi (anche generici), controllato dal compilatore sul corpo.
- Il flag `P` sulle `CALL` nei contesti puri e il controllo del chiamato a runtime, che copre anche
  i chiamati ignoti al compilatore.
- Zero costo per le chiamate senza `P`; nessun cambio di versione del p-code.

**Non-Goals:**
- Controllare la modifica di oggetti (`a[i] :=`, `o.x :=` su oggetti non `this`, `Append`...).
- Le chiamate implicite: accessori `get_X`/`set_X`, `Slice`/`Storeslice`, i predicati dei tipi
  `with`, il pre implicito degli stati, gli inizializzatori degli attributi: in un contesto puro
  non hanno il controllo (restano come oggi).
- La lettura di variabili di un altro modulo con `q.x`, i nomi presi con `from` (copie
  assegnabili: si leggono come i nomi costanti), `pure` nei tipi funzione scritti, `reads`/
  `modifies`/`uses`, la deduzione degli effetti, le obbligazioni di `verify` sulla purezza.
- `pure` su una func `abstract`: accettato e ignorato (`ABSTRACT` non è implementato).

## Decisions

### D1. Sintassi: un nonterminale di modificatori per le funzioni
`funcdecl`/`procdecl` usano `modif_funz(M)` al posto di `local(L)`: vuoto, oppure una lista di
`LOCAL` e `PURE` (bit 1 e 2); un bit già presente è l'errore contato `'pure' is repeated` (`'local'
is repeated`). `vardecl` continua a usare `local`. L'azione di `PURE` (`funzionePura`) segna lo
scope della funzione in cima (`scope::pura`), riduce prima del `corpo_eol` (il lookahead è l'EOL),
quindi i controlli valgono dalla prima istruzione del corpo e per i `pre`/`post` della testa; lì
stesso controlla `scope::rif` (parametri per referenza già dichiarati). `TOK_PURE` con la sua riga
in `testiToken[]`. Alternativa scartata: regole duplicate `local PURE`/`PURE local` (più regole,
stesso risultato). Lemon deve restare senza conflitti.

### D2. La testata: il pcode `PURE` in testa al corpo
`corpoApri` emette `PURE` (152, nessun operando, non in `pcodejump[]`) come **primo** pcode del
corpo, prima di `STATE_PRE`. `makeProcOrFunc`, che già scorre il corpo, pone `procObj::pura`;
`methObj`/`methFuncObj`/`unbound*` lo copiano come `protetto`. `pcodePure::exec` non fa nulla.
`pcodeGenericFunc` cerca `PURE` fra il `FUNC`/`PROC` e il suo `ENDFUNC`/`ENDPROC` e lo ricorda nel
`templateObj` (puro senza istanziare). Alternativa scartata: un flag nell'operando di `FUNC`/`PROC`
(cambia il formato di un pcode esistente: versione nuova e traduzione dei vecchi `.pcd`).

### D3. Il flag `P` della `CALL` e `emitCall` con lo stato
`emitCall(parserState*, int)` aggiunge `P` quando la chiamata è in un **contesto puro**: lo scope
di funzione più interno è `pura`, o è lo scope di una condizione di `with` di classe
(`scope::chiamatePure`, posto da `withClasseApri`), oppure `parserState::inContratto > 0`.
`inContratto` sale nei nonterminali di apertura `pre_apri ::= PRE`, `assert_apri ::= ASSERT`,
`assume_apri ::= ASSUME` e nel `post_apri` esistente, e scende nell'azione della regola, quindi
copre condizione e messaggio. I costruttori tipizzati restano `CALL <n>` (sono sempre puri). Le
lettere si scrivono in ordine fisso `N S P` (`CALL 3 NP`).

### D4. Il controllo a runtime: `pcodeCallPura` che avvolge la `CALL` di sempre
`leggiOperandoCall` riconosce `P` (`CALL_PURA=8`). In `makePCode`, con `P`, si costruisce la
`CALL` che si avrebbe senza `P` (ribalta, per nome o normale) e la si avvolge in `pcodeCallPura`
(codice interno `P_CALL_PURA` 252, mai emesso, come `P_CALL_NAMED` 250: con `P_CALL` il percorso
veloce di `run()` per `pcodejump[]` salterebbe il controllo; stampa `CALL <operando>`): `exec` guarda il chiamato in `stack[sp-n]` (prima
dello spread e del legame degli argomenti), chiede la virtuale `obj::chiamataPura()` (default
`false`) e, se vera, esegue la `CALL` interna; altrimenti chiama `erroreNonPuro(obj*)`
(`noinline`/`cold`) che lancia `<nome> is not pure`. Risposte di `chiamataPura`:
- `procObj` e derivate: `pura`;
- `cppFunc`: `pura` della registrazione; `metodoLegato`: quella del suo `cppFunc`;
- `arrayType`/`dictType`: `true` (costruttori tipizzati, anche via alias);
- `classObj`: nessun `Init` e nessun inizializzatore, oppure `Init` puro;
- `templateObj`/`templateLegato`: il flag di D2; `inheritedObj`: il metodo che chiamerebbe;
- tutto il resto (`fileType`, valori non chiamabili): `false`.
`pcodeCall`, `pcodeCallNamed`, `pcodeCallRibalta` e `procObj::call` non cambiano. Alternativa
scartata: un test di un bit in `pcodeCall::exec` (tocca il percorso caldo).

### D5. Built-in puri per default
Una costante lessicale `bi_puro` (`true` a file scope) letta dalle macro di registrazione come
`bi_modulo`; `NATIVE_MODULE(time)`, `NATIVE_MODULE(file)` e `NATIVE_METHODS(File)` la ridichiarano
`false`; `typecheck` si registra in un namespace con `bi_puro=false` (o con una variante della
macro). La fabbrica scritta a mano di `file.File` dà `fileType`, non puro per default.

### D6. I controlli del compilatore sui nomi
Solo quando lo scope di funzione più interno è `pura` (non nelle condizioni dei `with` né nei
contratti di una funzione non pura):
- **lettura** (`emitAccessoNome` con un pcode di lettura, `LOADREF` escluso perché `@v` è già un
  errore): locale della funzione → ok; in un metodo, membro della classe → ok; dichiarato dal
  modulo: in `cost` o in `est` → ok, altrimenti `'x' is a module variable: a pure func cannot read
  it`; non dichiarato → **differito**: nome, riga e colonna in `parserState::puriDifferiti`,
  controllato a fine sorgente accanto a `inserisciClassUse` (errore se il modulo lo dichiara poi
  come variabile; senza la riga di testo, che non è più disponibile);
- **scrittura** (`controllaAssegnabile`, che copre `:=`, teste di `for`/`for each`; e
  `controllaStoreX` per `this.x :=`): un nome non locale alla funzione → `'x' cannot be assigned in
  a pure func`;
- `@v` (`par_expr ::= AT ID`) → errore; `?` (`print_stm`) → errore; `THISMODULE` e il `this` che
  diventa `THISMODULE` → errore.
Limite noto: in un metodo puro un campo ereditato con lo stesso nome di una variabile del modulo è
segnalato come variabile del modulo (il compilatore non vede i membri ereditati). Nella sessione
interattiva i nomi dei pezzi precedenti non sono noti: si accettano.

### D7. Ridefinizioni
In `expandBaseClasses`, accanto al controllo di `protetto`: un membro proprio `procObj` non `pura`
che sostituisce un ereditato `pura` è `class <m>.<C>: <f> redefines a pure method and must be
pure`; per i metodi generici il flag del `templateObj`.

### D8. Nessun cambio di versione
`PURE` è un pcode nuovo e `P` una lettera nuova: un `.pcd` 0.0.2 già scritto non li contiene e si
esegue come prima (senza controlli di purezza), che è esattamente il vincolo di AGENTS.md
("Constraint: the interpreter runs p-code of every earlier version"). Non cambia il significato di
nessun operando esistente, quindi non serve alzare `PCODE_VERSIONE`; un interprete vecchio
rifiuta un `.pcd` nuovo (`pcode not implemented` / `has errors!`), come per ogni pcode aggiunto.

### D9. verify
`PURE`: riga in `effetto()` (0/0) e no-op in `passo()`; `dividiInUnita` lo salta nel calcolo della
testa come `STATE_PRE`. `P` non impedisce di risolvere una chiamata (come `V`).

## Risks / Trade-offs

- [Fixture e programmi esistenti con chiamate non pure negli `assert`/`pre`/condizioni di `with`
  falliscono a runtime] → si aggiornano le fixture (4 `assert` in `test/verifica/`, i test degli
  stati); i `.pcd` già compilati non cambiano comportamento finché non si ricompilano.
- [Buchi nella purezza: modifica di oggetti, chiamate implicite, `q.x`] → dichiarati nei
  Non-Goals e in AGENTS.md; il nome `pure` promette più di quanto si controlli oggi.
- [Inlining fragile nel percorso di chiamata] → `pcodeCallPura` chiama la `exec` della `CALL`
  interna (nessun nuovo sito di `interp::run` né di `procObj::call` fuori dalle classi esistenti);
  callgrind su `fib(22)` e sul ciclo di metodi prima e dopo, e controllo che `procObj::call` non
  cambi nel disassemblato.
- [Il costo di una chiamata `P`: una chiamata virtuale in più] → solo nei contesti puri, che oggi
  sono i contratti.
