# Tasks

## 1. Riferimenti

- [x] 1.1 Copia di `interpreter.cpp` nello scratchpad prima di ogni modifica; callgrind di `fib(22)` e del ciclo di metodi; verifica: numeri e copia nello scratchpad

## 2. Interprete

- [x] 2.1 `controllaVincoli` chiamato da `pcodeGenericClass::exec` e `pcodeGenericFunc::exec` prima di dichiarare il nome (D1); verifica: gli scenari di "I vincoli si controllano alla dichiarazione" e "I vincoli delle funzioni si controllano alla dichiarazione", con riga e codice d'uscita
- [x] 2.2 Confronto dei template ridefiniti in `expandBaseClasses`: numero di parametri e vincoli (D2); verifica: gli scenari di "Una ridefinizione può allargare i vincoli, non restringerli" e "Una ridefinizione ha lo stesso numero di parametri di tipo", anche con due basi e in una classe generica (`[U<T>]`)

## 3. Test e prestazioni

- [x] 3.1 Casi positivi e `inherited` oltre il vincolo in `test/classi_generiche.cpl`, `test/funzioni_generiche.cpl`, `test/metodi_generici.cpl` (+ `.out`); errori di dichiarazione e di `ENDCLASS` nei commenti dei fixture `_err` (verificati a mano); verifica: `./runtest` passa, i casi nei commenti danno il messaggio scritto
- [x] 3.2 Callgrind: `fib(22)` e ciclo di metodi come in 1.1 (attesi uguali o differenza spiegata); verifica: numeri nel rapporto finale

## 4. Documentazione e chiusura

- [x] 4.1 `docs/generici in cpl2.md` (vincoli: controlli alla dichiarazione, ridefinizioni; tabella degli errori), `AGENTS.md` (paragrafi dei generici); verifica: gli esempi della documentazione girano come scritto
- [x] 4.2 `make`, `./runtest`, `./verify_test.sh`, `./repl_test.sh`, `jit_test`, `openspec validate --specs --strict`; verifica: tutto verde
