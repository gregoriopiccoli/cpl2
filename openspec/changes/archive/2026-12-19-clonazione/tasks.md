# Tasks

## 1. Interprete

- [x] 1.1 `cloneProfondo` con la mappa dei gia' copiati (condivisioni e cicli), contenitori con lo stesso marchio e non congelati; protezione dal GC durante la copia (D1)
- [x] 1.2 `BUILTIN_FUNC(any, Clone, ())` in `NATIVE_METHODS(array)`, `(dict)`, `(tuple)`
- [x] 1.3 Copia di default di un'istanza: slot materializzati non metodi, niente `Init` ne' inizializzatori, invarianti controllati (D2)
- [x] 1.4 `classObj::posClone` in `checkMetodiSpeciali()` (`Clone must be a func with no parameters`, `Clone cannot be generic`); chiamata dentro la copia profonda e controllo del risultato (D3)
- [x] 1.5 `o.Clone()` senza il metodo: il ramo "nome non membro" di `instanceObj::load` (D4); `v.Dict` non lo elenca
- [x] 1.6 D6 deciso dal proprietario: un `Clone` di forma sbagliata si rifiuta anche nel p-code vecchio
- [x] 1.7 Callgrind: `fib(22)`, il ciclo di metodi, un ciclo di `o.x :=` prima e dopo

## 2. verify

- [x] 2.1 Controllare che `Clone` resti una chiamata opaca (nessuna riga nuova in `effetto()`); un `.ver` invariato

## 3. Fixture

- [x] 3.1 `test/clonazione.cpl` + `.out`: array/dict/tuple annidati, marchio, condivisioni, cicli, costante clonata, istanza con e senza `Clone`, `Clone` ereditato, istanze dentro contenitori, invarianti; errori a runtime nei `try`
- [x] 3.2 `test/clonazione_err.cpl`: `Clone` di forma sbagliata e generico (dichiarazioni in commento, verificate a mano)
- [x] 3.3 `runtest`, `verify_test.sh`, `repl_test.sh`

## 4. Documentazione

- [x] 4.1 `docs/classi in cpl2.md` (metodi speciali), `docs/tipi in cpl2.md` (metodi dei contenitori), `docs/moduli in cpl2.md` (la copia di una costante; togliere `Copy()` da "Cosa non c'e' ancora"); esempi eseguiti
- [x] 4.2 `AGENTS.md` (metodi speciali, metodi built-in, const profondo), `todo.md`
