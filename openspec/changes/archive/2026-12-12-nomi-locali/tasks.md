# Tasks

## 1. Riferimenti

- [x] 1.1 Copia di `interpreter.cpp` nello scratchpad; callgrind di `fib(22)`, del ciclo metodo/campo e di un ciclo di `LOADX` (`o.x` su un'istanza, `q1.x` su un modulo) prima di ogni modifica; verifica: numeri annotati nello scratchpad

## 2. Compilatore

- [x] 2.1 `local ::= LOCAL` senza emissione: controllo della posizione (modulo senza blocchi aperti o classe) con l'errore contato `'local' is allowed only at module level and in a class body`, flag `localePendente`; verifica: gli scenari "local in una funzione" e "local in un blocco", codice d'uscita del compilatore 1
- [x] 2.2 Raccolta dei nomi di `var_list` e `LOCAL "a b"` nell'azione di `vardecl` (dopo `constChiudi` per `const`); `LOCAL f` dopo `ENDFUNC`/`ENDPROC`/`ABSTRACT`; nomi in `scope::locali`; rigenerare `cpl2.c`/`cpl2.h` con lemon (0 conflitti); verifica: `./asm` sul sorgente di prova mostra `LOCAL` con i nomi nei punti attesi, e `cmp` dei `.pcd` di tutte le fixture di `test/` prima/dopo e' identico
- [x] 2.3 Errore contato `'x' is local: use the bare name` per `this.x`/`thismodule.x` (lettura, scrittura, chiamata) quando il nome e' in `scope::locali`; verifica: gli scenari "this.x" e "thismodule.x", piu' `this.x` a livello di modulo

## 3. Interprete

- [x] 3.1 `layout::costante` -> `layout::flag` con `FLAG_COSTANTE`/`FLAG_LOCALE`; `localeSlot`/`marcaLocale`; azzeramento in `aggiungi`, copia in `expandBaseClasses`; verifica: `./runtest` invariato (nessun test di `const` cambia) e callgrind su `fib(22)` uguale a 1.1
- [x] 3.2 `pcodeLocal` (operando: nomi internati al caricamento, `case P_LOCAL` in `makePCode()`), che marca i nomi nel modulo o nella classe in costruzione, altrimenti `local is allowed only at module level and in a class body`; verifica: lo scenario "lista di nomi" e un programma con `local` che gira senza `pcode not implemented`
- [x] 3.3 Controllo su `LOADX`/`STOREX` (hit: `localeSlot`; `STOREX` col test unico sui flag; miss posizionale: bit prima di `load`/`store`), `erroreLocale` `noinline`/`cold` con `descriviLocale()`; verifica: gli scenari di "Un membro local non si raggiunge con il punto" e di "Un nome di modulo local si usa solo nel modulo"
- [x] 3.4 Verificare che dopo `ENDCLASS` nessun nome nudo arrivi a `classObj::load`/`store` (traccia o `assert` temporaneo su `./runtest`), poi il controllo li' per `C.x`; verifica: lo scenario "dalla classe" e `./runtest` verde
- [x] 3.5 `FROM` rifiuta un nome `local`; `NOMI` salta i nomi col bit; verifica: gli scenari di "from rifiuta i nomi local" e "Dict non elenca i nomi local"
- [x] 3.6 `inherited.m()`/`inherited()` su un metodo `local` della base; verifica: lo scenario "inherited.m su un metodo local"

## 4. verify

- [ ] 4.1 `LOCAL` no-op in `passo()` di `verify.cpp`; `test/verifica/nomi_locali.cpl` + `.ver` (un'unita' con `local` che non diventa `unsupported`); verifica: `./verify_test.sh` verde

## 5. Test, prestazioni e documentazione

- [x] 5.1 `test/nomi_locali.cpl` (+ `.out`) con i casi positivi e gli errori a runtime in `try`/`catch` (riga e messaggio), `test/nomi_locali_mod.cpl` (modulo, `.out` vuoto); `test/nomi_locali_err.cpl` compile-only con gli errori del compilatore nei commenti e il caso `from` non catturato (stderr e exit 1 attesi); verifica: `./runtest` verde, i casi nei commenti verificati a mano
- [x] 5.2 Callgrind come in 1.1; se `LOADX` sull'hit cresce oltre ~5 `Ir`, valutare il nome marcato (design); verifica: numeri prima/dopo nel rapporto finale, differenze spiegate
- [x] 5.3 `AGENTS.md`: paragrafo su `local` (regola, p-code, flag, costi misurati), `LOCAL` tolto dai pcode non implementati e conteggio aggiornato; `stati.cpl` 5.3 con il riferimento alla change; verifica: `grep` del conteggio contro i `case P_` di `makePCode()`
- [ ] 5.4 `make`, `./runtest`, `./verify_test.sh`, `./repl_test.sh`, `jit_test`, `openspec validate nomi-locali --strict`; verifica: tutto verde
