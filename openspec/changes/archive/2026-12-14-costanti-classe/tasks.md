## 1. Compilatore

- [x] 1.1 `constApri`: togliere l'errore `const is not allowed in a class body`
- [x] 1.2 `varInitApri`: con la lista `const` in uno scope di classe non aprire l'intervallo di
  `campi.init` (l'espressione resta nel corpo della classe)
- [x] 1.3 `varInitApri`: messaggio `a class constant cannot be inside a with` per una `const` in un
  `with` di classe

## 2. Fixture

- [x] 2.1 `test/costanti_classe.cpl` + `.out`: lettura da classe, istanza, metodo, derivata,
  generica, nomi del modulo e costanti precedenti, `local`, `Dict`, promozione; in fondo gli errori a
  runtime nei `try` (scritture su istanza, classe, `this`, derivata; lettura di una `local`)
- [x] 2.2 `test/costanti_classe_err.cpl`: ridefinizione nella derivata (non catturabile), errori di
  compilazione in commento (senza valore, assegnazione in `Init`, dentro un `with`)
- [x] 2.3 `test/costanti_err.cpl`: togliere il caso `const is not allowed in a class body`
- [x] 2.4 `./runtest` tutto verde; le fixture esistenti danno lo stesso p-code

## 3. Documentazione

- [x] 3.1 `AGENTS.md`: paragrafo delle costanti (costanti di classe)
- [x] 3.2 `classi.cpl` §2 e `purelexical.cpl` 16.2: le costanti di classe ci sono
