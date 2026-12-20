# Proposta: verify risolve le chiamate ai metodi su un ricevente esatto

## Why

`o.m(x)` su un'istanza di una classe del modulo è opaco in `verify` (voce 5.2 di `verify.cpl`, punto f
della priorità, l'ultimo non fatto): nessun obbligo sugli argomenti né sul `pre` del metodo, risultato
qualunque, variabili del modulo arbitrarie. Con

```
class A
  func int m(int! x)
    pre x > 0
    post result = x + 1
    ...
var any a := A()
? a.m(0)
assert a.m(1) = 2
```

`verify` non dice niente di `a.m(0)`, che a runtime è `pre failed`, e l'`assert` è `not proved` anche
se il `post` di `m` lo dà. Le chiamate alle func del modulo, invece, sono risolte da tempo.

## What Changes

- Una chiamata posizionale `o.m(args)` è **risolta** come una chiamata a una func del modulo quando il
  ricevente `o` è **certamente** un'istanza di una classe `C` non generica del modulo (oggi: un valore
  costruito con `C()` nella stessa unità, anche passato per variabili locali) e `m` è un metodo della
  tabella dei membri di `C` (proprio o ereditato; la tabella non è incerta), non generico, senza
  parametri `@` né variadici, con al più tanti argomenti quanti parametri.
- Il metodo eseguito è quello che l'interprete sceglierebbe (la ridefinizione più vicina nella
  gerarchia di `C`): i suoi obblighi `type of` sugli argomenti e `pre of <D>.m` (`D` la classe che lo
  dichiara), poi dopo la chiamata i suoi `post` come ipotesi e il risultato del tipo dichiarato; nella
  testa e nella coda del metodo `this` è il ricevente.
- Leggere `o.m` su un tale ricevente non esegue codice: non ha gli effetti di una chiamata (oggi sì).
- Restano opachi come oggi: i riceventi che possono essere di una classe derivata (parametri `C c`,
  attributi, variabili del modulo, `this`, `m()` nudo in un metodo), perché una ridefinizione, anche di
  un altro modulo, non eredita i contratti; i metodi generici e delle classi generiche; le chiamate per
  nome, con spread o con troppi argomenti; i costruttori con `Init` (voce 5.6).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: le chiamate risolte comprendono i metodi delle classi del modulo su un ricevente
  esatto.

## Impact

- `verify.cpp`: `LOADX` su un'istanza esatta di una classe del modulo, la risoluzione della chiamata
  (`chiamata`, `chiamataRisolta` con il ricevente), `THIS` nella testa e nella coda di un metodo
  chiamato.
- `.ver` di `test/verifica/` con chiamate di metodi su istanze costruite nella stessa unità (da
  confrontare e rigenerare dopo il controllo); un nuovo `test/verifica/chiamate_metodi.cpl`, casi in
  `controesempi.cpl`.
- `docs/verify in cpl2.md` (5.4), `verify.cpl` (5.2 e la priorità f), `AGENTS.md`.
