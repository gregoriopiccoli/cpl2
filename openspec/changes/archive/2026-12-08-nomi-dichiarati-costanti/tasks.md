# Tasks

## 1. Riferimenti

- [x] 1.1 `make`; compilare ogni `test/*.cpl` in una directory temporanea e conservare i `.pcd`; misurare con callgrind `fib(22)`, un ciclo di sole chiamate di metodo e un ciclo che scrive un attributo in un metodo (`x := x + d`), con l'interprete attuale; verifica: tre numeri `Ir` annotati qui (prima: `fib(22)` 56.109.163, ciclo di chiamate di metodo `metodi.cpl` 125.632.362, ciclo con 4 scritture di attributo per chiamata `campi.cpl` 336.667.027; 130 `.pcd` di riferimento)

## 2. Interprete

- [x] 2.1 `marcaCostanteNome` dopo `add` in `makeProcOrFunc`, `pcodeClass`, `pcodeTypeDecl`, `pcodeEnum`, `pcodeImport` (design D1); verifica: `m.f := nil` da un altro modulo fallisce con `f: a constant cannot be assigned`
- [x] 2.2 `expandBaseClasses`: un membro ereditato copia il bit della base (D2); verifica: `m := nil` in un metodo di una derivata, con `m` ereditato, fallisce a runtime
- [x] 2.3 `instanceObj::storeDirect`: controllo del bit prima di `storeSlot` (D3); verifica: `o.m := nil` (anche dopo una lettura di `o.m`) e `c().stato := nil` falliscono, un attributo resta assegnabile

## 3. Compilatore

- [x] 3.1 `parser.c`/`cpl2.gram`: `funcname`, `procname`, `classname`, `emitTipoAlias`, `emitEnum`, `importid_list` aggiungono il nome a `scope::cost` dello scope in cima (D4), senza emettere p-code; verifica: gli scenari di compilazione della spec (func, alias, import, for, `@c`) danno il messaggio atteso
- [x] 3.2 `controllaAssegnabile`: in un metodo, un nome non locale che è nella `cost` della classe è un errore (D4); verifica: `m := nil` nel metodo della stessa classe è un errore di compilazione, `x := x + 1` su un attributo no

## 4. Test e documentazione

- [x] 4.1 `test/nomi_costanti.cpl` + `.out` (con `test/nomi_costanti_mod.cpl`, `.out` vuoto): casi che girano (attributo assegnabile, `o.m()` dopo il tentativo, `f()` dopo `from`) e in coda, in `try`/`catch` con riga e messaggio, i casi a runtime della spec (`m.f :=`, uso prima della dichiarazione, enum per nome, `from`, `o.m :=` prima e dopo una lettura, metodo ereditato in una derivata, enum di classe); verifica: `./runtest` la passa
- [x] 4.2 `test/nomi_costanti_err.cpl` compile-only con, in commento, gli errori di compilazione della spec verificati a mano e un caso non catturato; verifica: compila con exit 0 e i casi a mano danno i messaggi annotati
- [x] 4.3 ricompilare tutte le fixture e confrontare con 1.1; verifica: `.pcd` identici
- [x] 4.4 callgrind come in 1.1; verifica: `fib(22)` e chiamate di metodo invariati entro il rumore, differenza della scrittura di attributo annotata qui (dopo: `fib(22)` 56.109.879, +716 solo all'avvio; `metodi.cpl` 125.634.069, +1.707; `campi.cpl` 338.668.744, +2.001.717 su 400.000 scritture = +5 `Ir` per scrittura di attributo da un metodo)
- [x] 4.5 `AGENTS.md`: nel paragrafo delle costanti i nomi dichiarati (D1-D4, costo misurato di `storeDirect`); nel paragrafo di `type` togliere "the name stays reassignable"; verifica: `grep -n "stays reassignable" AGENTS.md` non trova niente
- [x] 4.6 `make && ./runtest` e `./repl_test.sh`; verifica: exit 0 per entrambi

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare la change dopo la revisione (`openspec archive nomi-dichiarati-costanti`).
