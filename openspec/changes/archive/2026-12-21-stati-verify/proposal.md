# Proposta: verify conosce gli stati delle classi

## Why

Gli stati delle classi (`with <condizione> [Nome]` nel corpo, `docs/stati nelle classi.md`) sono il modo con
cui cpl2 dice quando un metodo si può chiamare e quando un attributo si può scrivere. Oggi `verify` non
li conosce:

- il `pre` implicito di un metodo in uno stato (`STATE_PRE`) è **opaco** e conta come una chiamata: nel
  corpo non si sa che l'istanza è nello stato, quindi in `with dati.Len > 0 NonVuota` il metodo
  `cima()` con `result := dati[dati.Len - 1]` dà `index not proved`;
- chiamare un metodo fuori dal suo stato (`Pila().cima()`) non dà nessun obbligo, mentre l'interprete
  si ferma con `cima: the instance is not in state m.Pila.NonVuota`;
- il predicato `o.Nome` è una chiamata opaca: dopo `if r.Chiuso` non si sa niente, e una freccia
  `proc riempi(Rubinetto r, int n) r.Chiuso >> ...` dà sempre `pre of riempi not proved`;
- il tipo `C.Nome` (parametri con `-c`, `is`, `switch type`, variabili) non è modellato;
- la scrittura di un attributo protetto da uno stato conta come una chiamata e non dà un obbligo.

Con la change attributi-verify `verify` conosce i valori degli attributi, e una condizione `with` legge
attributi e chiama solo funzioni pure: la si può valutare come un'espressione.

## What Changes

- **La catena di uno stato** si valuta sul ricevente eseguendo le funzioni nascoste `with.<k>` dalla
  più esterna, con `this` legato al ricevente, su una copia dello stato (la condizione non lascia
  effetti, salvo quelli delle chiamate opache che contiene, che passano al chiamante).
- **Ipotesi all'ingresso:** in un metodo dentro uno stato la catena vale all'inizio del corpo.
- **Obbligo `state of C.m`** a una chiamata `o.m(...)`: su un'istanza esatta può essere `refuted`; su
  un ricevente che può essere di una derivata è `proved` se la catena vale, altrimenti `not proved`
  (mai `refuted`: una derivata può ridefinire il metodo fuori dagli stati). Vale anche per `m()` nudo in
  un metodo (ricevente `this`).
- **Predicato:** `o.Nome` (e `Nome` nudo in un metodo) è il `bool` della catena, senza effetti.
- **Tipo:** `C.Nome` è un tipo per `type of x`, `is`, `switch type` e per i parametri (ipotesi
  all'ingresso); uno stato annidato è un sottotipo di quello che lo contiene, ogni stato della sua
  classe.
- **Attributi protetti:** una scrittura dà l'obbligo `state for x`, e diventa precisa (non più una
  chiamata) quando la valutazione della catena non esegue chiamate opache.

**Fuori:** classi generiche e di altri moduli, gli stati nei vincoli dei generici, transizioni
dichiarate, chiamate a un metodo preso come valore (`f := o.m`), `inherited` e la chiamata qualificata,
il restringimento del tipo di una variabile dopo un test (arriva solo come fatto sugli attributi).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: gli stati delle classi (ipotesi, obblighi `state of C.m` e `state for x`,
  predicato, tipo).

## Impact

- `verify.cpp`: `leggiClassi` (gli stati da `CLASS_WITH`, i metodi protetti, gli attributi con il loro
  stato da `GUARD`), la valutazione della catena, `STATE_PRE` in `passo()` (non più opaco), `LOADX`/
  `LOAD` di un nome di stato, `C.Nome` in `valutaTipi`/`passo`/`entra`/`appartieneS`/`sottotipoCerto`,
  le scritture di attributi protetti, le chiamate di metodo su ricevente esatto e non esatto.
- `test/verifica/stati_classi.ver` cambia; nuova fixture `test/verifica/stati_verify.cpl`, casi in
  `controesempi.cpl`.
- `docs/stati nelle classi.md` (sezione 8), `docs/verify in cpl2.md`, `verify.cpl`, `AGENTS.md`.
