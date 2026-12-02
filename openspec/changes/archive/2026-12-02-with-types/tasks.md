# Tasks

## 1. I due p-code nuovi

- [x] 1.1 In `pcodes.h`, aggiungere `#define P_WITH_TYPE 127` e `#define P_ENDWITH 128`, con un commento che spiega l'operando assente e il salto; portare `MAX_PCODE` da 126 a 128 — verifica: `make` compila, `asm.c` vede i nuovi codici (`FindPCode` usa `MAX_PCODE`)
- [x] 1.2 In `pcodes.c`, aggiungere `pcodetxt[P_WITH_TYPE]="WITH_TYPE"` e `pcodetxt[P_ENDWITH]="ENDWITH"` in coda a `initpcodetxt()` — verifica: `touch asm.c && make`; `./asm` di un `.pcd` con i nuovi p-code li stampa con il nome giusto invece di `pcode 0`

## 2. La grammatica

- [x] 2.1 In `cpl2.gram`, cambiare le azioni in
  `with_apri ::= WITH. {sState->inWithTipo++; emit(P_WITH_TYPE);}` e
  `with_type ::= with_apri lexpr. {emit(P_ENDWITH); sState->inWithTipo--;}`, e introdurre
  `not_tipo ::= NOT. {emit(P_NOT_TYPE);}` usato da `type ::= btype not_tipo` e
  `type ::= btype not_tipo with_type` (prima `int not` riduceva a un tipo e `with` restava fuori posto)
  — verifica: `lemon cpl2.gram` esce 0 senza conflitti nuovi e riscrive `cpl2.c`/`cpl2.h`
- [x] 2.2 Rigenerare e committare `cpl2.c`, `cpl2.h` e `cpl2.out` cosi' come li produce il `lemon` installato, senza riconciliare a mano il boilerplate — verifica: `make compiler` compila
- [x] 2.3 Controllare il p-code emesso da `type int with this>0 positivo`: `INT_TYPE`, `WITH_TYPE`, `LOAD this`, `INT_CONST 0`, `GT`, `ENDWITH`, `TYPEDECL positivo` — verifica: `./compiler` su un sorgente di prova e `./asm` sul `.pcd`
- [x] 2.4 Controllare che `type int NOT with this>0 positivo` metta `NOT_TYPE` prima di `WITH_TYPE` e che un predicato con un `with` annidato produca due `WITH_TYPE`/`ENDWITH` bilanciati — verifica: `./asm` del `.pcd`

## 3. L'oggetto `withType` e il contesto dedicato

- [x] 3.1 In `interpreter.cpp`, accanto agli altri tipi composti, dichiarare `class withType : public obj` con `obj* base`, `int start,end`, `pcodeProgram* prg`, `contextObj* modulo`, `trace()` che traccia solo `base`, `print()` che restituisce `<base> with(...)`, e il prototipo `bool valuta(interp& i, const obj* valore) const;` — verifica: `make interpreter` compila (la definizione di `valuta` arriva dopo `interp`)
- [x] 3.2 Dichiarare `class withContext : public contextObj` con `superlevel = modulo` e gli override di `add(int,obj*)`, `add(int,obj*,obj*)` e `store(int,obj*)` che lanciano `domain_error("with: this non e' assegnabile")` — verifica: `make interpreter` compila
- [x] 3.3 Definire `withType::valuta` dopo la classe `interp`: guardia RAII che salva e ripristina `pc`/`prg`/`context`/`stop`, `lockgc_ptr<withContext>` con `this` legato al valore tramite `aggiungi` (niente adattamento ne' check), `i.prg=prg`, `i.pc=start`, `i.run()`, risultato preso e tolto dallo stack, errore se non e' `theTrue`/`theFalse` — verifica: `make interpreter` compila

## 4. I p-code del runtime

- [x] 4.1 Implementare `pcodeWithType::exec`: consuma il tipo base in cima, calcola `start=pc+1`, cerca l'`ENDWITH` con una scansione a profondita' (`WITH_TYPE` +1, `ENDWITH` -1), costruisce `withType(base,start,end,interpreter.prg,interpreter.prg->modulo)`, lo lascia sullo stack e mette `pc=end`; se manca l'`ENDWITH` lancia `domain_error("WITH_TYPE without ENDWITH")` — verifica: il p-code generato compila ed esegue la dichiarazione senza eseguire il predicato
- [x] 4.2 Implementare `pcodeEndWith::exec` con `interpreter.stop=true` e nessun effetto sullo stack — verifica: la valutazione del predicato si ferma e lascia il risultato in cima
- [x] 4.3 Aggiungere i `case P_WITH_TYPE` e `case P_ENDWITH` in `makePCode()` — verifica: eseguire un programma con un tipo con `with` non produce `pcode not implemented`

## 5. Aggancio all'interprete e al controllo di tipo

- [x] 5.1 Aggiungere il prototipo `class interp;` e `static interp* interpCorrente=nullptr;` prima di `contextObj`; in `interp::run()` impostarlo a `this` e ripristinare il precedente all'uscita, anche sulle eccezioni (RAII) — verifica: `make interpreter` compila; una chiamata annidata non lascia il puntatore su un interprete diverso
- [x] 5.2 Portare `tipoCompatibile` a `tipoCompatibile(const obj* tipo, const obj* valore, interp* i=nullptr)` e aggiornare il prototipo; aggiungere il ramo `withType` prima dell'accettazione di `nil`: base con lo stesso `i`, poi `i==nullptr` -> `true` (sonda), altrimenti `t->valuta(*i,valore)` — verifica: `make interpreter` compila
- [x] 5.3 In `checkTipoLento`, chiamare `tipoCompatibile(tipo,valore,interpCorrente)` — verifica: con `--typecheck` un tipo con `with` valuta il predicato; senza `--typecheck` non lo valuta
- [x] 5.4 Verificare che `adattaTipo`/`tipoAdattabile` usino il default `nullptr` e non eseguano mai il predicato, anche quando il `with` e' dentro un `not` o un'unione — verifica: `var float with this>0 f := 1` stampa `1.0` e il predicato vede `1.0`
- [x] 5.5 Passare `interp&` a `tipoIs` (e a `tipoIsDentro`) e aggiungere il ramo `withType`: base con le regole di `is`, poi `t->valuta(i,valore)` — verifica: `pcodeIs::exec` compila e `? (5 is positivo)` da' `true`, `? (-1 is positivo)` da' `false`

## 6. Test

- [x] 6.1 Scrivere `test/with_types.cpl` + `.out` con: dichiarazione e stampa del tipo, assegnazione accettata e rifiutata, parametro, `result`, `is` vero/falso, `nil` accettato dal base e `not` che lo rifiuta, `this` in sola lettura — verifica: `./runtest` esce 0
- [x] 6.2 Scrivere `test/with_types_stato.cpl` + `.out` per la rivalutazione a ogni verifica (una variabile del modulo cambiata fra due assegnazioni) e per un predicato con effetto collaterale eseguito una sola volta per verifica — verifica: `./runtest` esce 0
- [x] 6.3 Scrivere un fixture compile-only per i rifiuti che `runtest` non puo' confrontare (assegnazione rifiutata dal predicato, predicato non booleano, predicato su `nil` che lancia), con le attese nei commenti come `test/type_check_err.cpl` — verifica: `./runtest` esce 0 e il collaudo a mano con `-c` riproduce i messaggi
- [x] 6.4 Controllare che i fixture esistenti con `with` (`test/this_kw.cpl` e gli altri compile-only) restino verdi e che i loro `.out` non cambino — verifica: `./runtest > /dev/null` esce 0

## 7. Documenti

- [x] 7.1 `AGENTS.md`: aggiornare la sezione sui tipi dipendenti (voce 4 di `todo.md`) descrivendo `withType`, i due p-code, il contesto dedicato, la visibilita' dei nomi nel modulo, il legame con `--typecheck` e il fatto che `adattaTipo` non esegue il predicato; aggiungere `WITH_TYPE`/`ENDWITH` all'elenco dei p-code — verifica: la sezione letta da sola descrive il comportamento implementato
- [x] 7.2 `todo.md`: spostare la voce 4 ("la sintassi per i tipi dipendenti") fra le cose fatte, precisando cosa resta fuori (closure nel predicato, guardia alla ricorsione, `require`/`ensure`) — verifica: nessuna voce dichiara ancora che `with` non ha un runtime

## 8. Integrazione

- [x] 8.1 `touch asm.c && make` completo e `./runtest`: tutti i test verdi — verifica: `./runtest > /dev/null` esce 0
- [x] 8.2 Collaudo a mano: `./compiler test/with_types.cpl && ./interpreter -c test/with_types.pcd` e lo stesso `.pcd` senza `-c`, per vedere rispettivamente il rifiuto del predicato e l'assegnazione senza check — verifica: output ed exit code coerenti con le spec delta
- [x] 8.3 Verificare la compatibilita': un `.pcd` compilato prima della change gira ancora; un `.pcd` nuovo con `with` su un interprete vecchio si ferma su `pcode not implemented: WITH_TYPE` — verifica: prova con i due binari

## Workflow follow-up

- Archivio della change quando i requisiti di revisione del progetto sono soddisfatti (la spec `with-types` diventa una capability stabile e `type-checking`/`is-operator`/`interpreter-pcodes` valgono come modificate).
- Verificare il risultato archiviato.
