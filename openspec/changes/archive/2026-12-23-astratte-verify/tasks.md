# Tasks

## 1. L'obbligo `implementation of f`

- [x] 1.1 In `verify.cpp` aggiungere `astratta(const Unita&)` (`prg[u.fine].code == P_ABSTRACT`) e,
  nei tre punti di `chiamata()` che risolvono (func del modulo, metodo di un ricevente esatto,
  istanziazione di una generica) e in `chiamataAltroModulo()`, dopo `preparaLegame(...) == 1`,
  `obbligoFisso("implementation of " + nome, 0, "abstract function called")` prima di
  `chiamataRisolta` (design D1-D3; nome `p`, `A.m`, `q.p`). Verifica: `./verify pf` riporta
  `pf:26: implementation of p refuted` + `  error: abstract function called` ed esce con 1.
- [x] 1.2 Scrivere `test/verifica/astratte_chiamate.cpl` con i casi delle spec: `p()`, `? f(2)`,
  `? f(1, 2)` (solo `arguments of f`), `g <f>` chiamata (nessun obbligo), `var f k := f` + `k(1)`,
  metodo astratto su `A()` esatto, `q.pq()` e `from q import pq` (modulo `astratte_chiamate_q.cpl`),
  e i casi senza obbligo (parametro `t1 f`, `x.m()` su un parametro `A x`). I casi certi dentro func
  o proc, non al livello del modulo. Generare `astratte_chiamate.ver` con `./verify --all` e
  controllarla riga per riga contro le spec. Verifica: le righe attese ci sono, nessun
  `implementation of` sui casi incerti.
- [x] 1.3 Aggiungere ogni caso confutato a `test/verifica/controesempi.cpl` (in fondo, con il suo
  `import`, per non spostare le righe degli errori già attesi) e le righe dell'interprete a
  `controesempi.out` (`abstract function called` sulla riga della **dichiarazione**). Verifica:
  `./interpreter -c --jit controesempi` coincide con `controesempi.out`.
- [x] 1.4 Eseguire `make && ./verify_test.sh`: tutti passati (il conteggio sale di 1, 110 -> 111: il
  modulo `q` non ha una sua `.ver`), nessuna `.ver` esistente cambiata (in particolare `astratte`,
  `astratte_tipo`, `risultato_assegnato`, `leggi`, `leggi_ipotesi`).

## 2. Documentazione

- [x] 2.1 `docs/verify in cpl2.md`: una riga `implementation of f` nella tabella della sezione 3
  (errore evitato: `abstract function called`), un esempio nella sezione 5.4 (le chiamate) con
  l'output reale di `verify` e dell'interprete (che dà la riga della dichiarazione), e in sezione 8
  ciò che resta fuori (valori `@a` di identità ignota, `this.m()`, `inherited`). Verifica: l'esempio,
  compilato ed eseguito, dà esattamente l'output scritto.
- [x] 2.2 `verify.cpl`: aggiornare la voce 5.8 ("le astratte: abstract function called") con quello che
  ora si controlla e quello che resta; `AGENTS.md`: un paragrafo nella sezione "`verify`" (obbligo,
  dove, cosa no, test) e il nuovo conteggio di `verify_test.sh`. Verifica: rilettura.
- [x] 2.3 `openspec validate astratte-verify --strict` passa.

## Workflow follow-up

- Archiviare la change (`openspec archive astratte-verify --yes`) solo quando lo chiede il proprietario,
  poi `openspec validate --specs --strict`.
