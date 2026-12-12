# Tasks

## 1. Misura di riferimento

- [x] 1.1 `Ir` callgrind di `fib(22)`, del ciclo di metodi e del programma vuoto con l'interprete attuale

## 2. Compilatore

- [x] 2.1 `parse()`: il `LINE` dopo il `passaToken` del primo token della riga (D1)
- [x] 2.2 `catchApri`: togliere la toppa del `LINE` e `parserState::catchRiga`
- [x] 2.3 Verificare con `./asm` `if`/`elseif`/`while`/`for each ... with`/`for`/`catch`, un `post` spostato, un salvataggio di `old.x`, una comprensione con `with`

## 3. Interprete

- [x] 3.1 Messaggio `la condizione non e' un bool: <valore>` da una funzione `noinline`/`[[noreturn]]`, in `p_if_false` e in `pcodeIfFalse::exec` (D3)
- [x] 3.2 Callgrind: nessuna crescita rispetto a 1.1

## 4. Verifica

- [x] 4.1 `test/righe_errori.cpl`/`.out`: per ogni costrutto un caso in `try` che stampa `err.Line()` e `err.Message()` (`if`, `elseif`, `while`, `until`, `for each ... with`, comprensioni con `with`, `for` con variabile `float`, `catch` su una `var`, errore nel default di un parametro su una riga e in un elenco di parametri su più righe)
- [x] 4.2 `test/foreach.out`: riga 219 e messaggio nuovo; nessun'altra uscita cambia
- [x] 4.3 `make && ./runtest` tutto verde
- [x] 4.4 `AGENTS.md`: il `LINE` dopo il primo token della riga (sezione del compilatore), la regola delle posizioni con il caso del default, il paragrafo delle eccezioni senza la toppa di `catchApri`
