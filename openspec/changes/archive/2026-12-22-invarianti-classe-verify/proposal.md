# Proposta: verify conosce gli invarianti di classe

## Why

Un invariante di classe (`invariant <cond>` nel corpo di una classe, `docs/classi in cpl2.md` 10)
l'interprete lo controlla dopo la costruzione, all'uscita di ogni metodo chiamato da fuori
dall'istanza e dopo ogni scrittura di un attributo fatta da fuori. `verify` oggi lo ignora del tutto:
`CLASS_INVARIANT` è un no-op e le funzioni nascoste `invariant.<k>` sono unità come le altre.

- Non dà **obblighi**: un metodo che rompe l'invariante (`x := 0` con `invariant x > 0`) non è
  segnalato, mentre l'interprete si ferma con `rompi: the invariant of line 3 of m.C is false`.
- Non lo usa come **ipotesi**: in `docs/esempi di leggi.cpl` la classe `Conto` ha `invariant saldo >=
  0`, ma in `versa` `saldo + n` resta `overflow not proved` e `saldo - n` non sa che `saldo >= 0`.

Con le change attributi-verify e stati-verify `verify` conosce i valori degli attributi e sa
valutare una funzione nascosta su un ricevente (la catena degli stati): l'invariante si valuta allo
stesso modo.

## What Changes

- **La condizione** di un invariante si valuta su un ricevente eseguendo la funzione nascosta
  `invariant.<k>` con `this` legato (come le condizioni degli stati); l'invariante di una classe è
  l'`and` degli invarianti propri e di quelli ereditati, nell'ordine dell'interprete.
- **Obblighi `invariant of C`** (la classe che dichiara l'invariante):
  - alla fine del corpo di ogni metodo non `local` della classe (anche ereditato e non ridefinito: nella
    sua unità, per la classe che lo dichiara), sulla riga dell'`end`;
  - alla fine di `Init`;
  - alla costruzione `C()` di una classe senza `Init` (con i valori iniziali noti è decidibile);
  - dopo una scrittura `o.x := v` fatta da fuori dall'istanza.
- **Ipotesi**: l'invariante vale su `this` all'ingresso di un metodo (non `Init`, non le funzioni
  nascoste) e su un'istanza della classe letta fuori dai suoi metodi; non è garantito dall'interprete
  in ogni caso (una scrittura nel contenuto di un attributo contenitore condiviso non è controllata,
  un metodo chiamato da dentro trova l'istanza a metà), quindi è un'ipotesi segnalata come quelle sugli
  attributi: un obbligo che vale solo grazie a lei è `proved assuming attributes`.

**Fuori:** classi generiche e di altri moduli, invarianti che chiamano metodi opachi (danno `not
proved`), il controllo degli invarianti dopo una chiamata a un metodo su un ricevente non esatto (lo
copre l'obbligo nell'unità del metodo).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: gli invarianti di classe come obblighi e come ipotesi.

## Impact

- `verify.cpp`: `leggiClassi` (gli invarianti propri da `CLASS_INVARIANT`, già in `ClasseLetta::
  invarianti`), una valutazione `invarianteDi(cls, r)` sul modello di `catena`, gli obblighi alla fine
  dei metodi, in `Init`, a `C()` e dopo `STOREX`; le ipotesi all'ingresso dei metodi e sulle istanze
  lette; la scrittura precisa degli attributi (oggi esclusa per una gerarchia con invarianti).
- Fixture nuova `test/verifica/invarianti_classe.cpl`, casi in `controesempi.cpl`; cambiano i `.ver` con
  classi con invarianti (`invarianti.ver` e altri da controllare).
- `docs/verify in cpl2.md`, `docs/classi in cpl2.md` 10, `docs/esempi di leggi.cpl` (la nota su `Conto`),
  `verify.cpl` 7.1, `AGENTS.md`.
