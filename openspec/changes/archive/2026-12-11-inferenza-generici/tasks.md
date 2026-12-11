# Tasks

## 1. Misure di riferimento

- [x] 1.1 Callgrind di `fib(22)` e del ciclo di metodi; una copia di `interpreter.cpp` nello scratchpad prima di ogni modifica; verifica: numeri e copia nello scratchpad

## 2. Schema e confronto

- [x] 2.1 `variabileTipo` e `modelloIstanza`; `istanzia` con un segnaposto (anche annidato) restituisce il modello prima di vincoli e cache (D2); verifica: lo schema di `func [T] T f(pila[array[T]] p)` si costruisce senza istanziare `pila` (la cache di `pila` resta vuota)
- [x] 2.2 Lo schema del template (D1): l'intestazione con i segnaposti, la `firmaType` conservata e tracciata, niente in cache; una firma che fallisce dà l'errore della dichiarazione; verifica: `proc [T] p(nonce x)` chiamata senza argomenti dà `nonce name not found`
- [x] 2.3 `deduci`/`deduciTipo` e l'unione dei legami (D3); verifica: gli scenari di "Il tipo dato da un valore", "Il confronto scende nella struttura del parametro", "I legami di un parametro devono coincidere"

## 3. Chiamate

- [x] 3.1 `templateObj::call`/`callPerNome` inferiscono (D4), la classe resta l'errore; verifica: gli scenari di "Un template chiamato senza argomenti di tipo li inferisce", "Un parametro senza informazione è un errore", "Il costruttore di una classe generica non inferisce"
- [x] 3.2 `templateLegato::call`/`callPerNome` e `inheritedObj` fuori da un metodo generico (D5); verifica: gli scenari di "Inferenza nei metodi" e `inherited(x)` in un metodo generico che riusa ancora gli argomenti correnti

## 4. Test e prestazioni

- [x] 4.1 Fixture `test/inferenza_generici.cpl` + `.out` (i requisiti di `generic-inference`, errori a runtime in fondo dentro `try`/`catch`); aggiornare i casi "is generic" di `test/funzioni_generiche.cpl` e `test/metodi_generici.cpl` e i loro `.out`; verifica: `./runtest` passa
- [x] 4.2 `verify` invariato su una chiamata inferita (D6); verifica: `./verify --all` su un programma con `primo([7])` non dà `unsupported`, `./verify_test.sh` passa
- [x] 4.3 Callgrind: `fib(22)` e ciclo di metodi come in 1.1 (attesi uguali); il costo di una chiamata inferita rispetto a una esplicita; verifica: numeri nel rapporto finale

## 5. Documentazione e chiusura

- [x] 5.1 `AGENTS.md` (paragrafo sull'inferenza, i "Not done: inference" dei generici), `docs/tipi in cpl2.md` (6.1 e "Cosa non c'è ancora"), `docs/classi in cpl2.md` (7.1); verifica: gli esempi della documentazione girano come scritto
- [x] 5.2 `make`, `./runtest`, `./verify_test.sh`, `./repl_test.sh`, `jit_test`, `openspec validate --specs --strict`; verifica: tutto verde
