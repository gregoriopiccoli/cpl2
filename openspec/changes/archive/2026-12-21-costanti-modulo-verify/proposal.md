# Proposta: verify conosce le costanti del modulo nelle funzioni

## Why

Una func che legge una costante del modulo la vede in `verify` come un valore qualunque del tipo
dichiarato, `nil` compreso: con `const int zzz := 100` e `result := i + zzz` (`c4.cpl`) il rapporto
dà `operand not proved` con `possible counterexample: i = 0, zzz = nil` e `overflow not proved` con
`zzz = -1`, due controesempi impossibili. L'errore vero (`i = 9223372036854775708` trabocca:
`c4:5: integer overflow` con `./interpreter -c`) non viene confutato. Lo stesso per le stringhe:
`const str s := ""` e `At(s, x)` in una func è `pre of At refuted` a livello modulo, ma `not proved`
con `s = nil` in una func. Il modulo sa già che il nome è costante (`CONST`), ma l'informazione non
passa alle altre unità.

## What Changes

- Una costante del modulo il cui valore, alla dichiarazione, è un **letterale noto** — `nil`, un
  intero, un booleano, una stringa (con il suo testo), oppure un valore non nil di genere base
  (`float`, `date`, `datetime`, `clocktime`) — è letta da una func, proc o metodo con quel valore,
  esatto (non approssimato), invece di un valore qualunque del tipo.
- Quel valore non cambia dopo una chiamata (le costanti non sono toccate dagli effetti) e non
  compare fra gli ingressi del controesempio.
- Vale per le letture con `LOAD_MODULE` e per quelle per nome (`LOAD`) di una func dichiarata prima
  della costante; in un metodo solo quando il nome è bloccato dalla classe (`CLASSUSE`), cioè nessun
  membro della gerarchia può nasconderlo.
- Le costanti con un valore calcolato non noto (`const int k := f()`), i contenitori, le istanze e le
  costanti di un tipo `with` restano come oggi.
- Nessun cambiamento al p-code, al compilatore, all'interprete.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: le variabili di modulo lette in una funzione non sono più tutte "un valore
  qualunque del tipo": le costanti con valore noto hanno quel valore, anche dopo una chiamata.

## Impact

- `verify.cpp`: la dichiarazione `CONST` nell'unità del modulo, la lettura dei nomi di modulo nelle
  funzioni, gli effetti delle chiamate.
- `.ver` di `test/verifica/` che leggono costanti di modulo in una funzione (da confrontare e
  rigenerare dopo il controllo); un nuovo `test/verifica/costanti_modulo.cpl`, casi in
  `controesempi.cpl`.
- `docs/verify in cpl2.md`, `verify.cpl`, `AGENTS.md`.
