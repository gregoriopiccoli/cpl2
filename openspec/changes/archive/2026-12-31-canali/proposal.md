## Why
Due thread che restano vivi e si passano valori oggi hanno bisogno di una variabile di modulo `shared` e di `own ... when` da tutte e due le parti: la coda, il limite e la fine vanno scritti ogni volta, e la func che produce non si puo' riusare con un'altra coda.

## What Changes
- Un tipo nuovo, `channel[T]`: una coda fra thread. `channel[T](n)` la crea, con al massimo `n` valori in attesa.
- `c.Send(v)` mette un valore e aspetta se il canale e' pieno. `v` si **cede**, con la regola di `start`: chi l'ha scritto non puo' piu' usarlo, nemmeno in lettura. `Clone()` e `const` per chi vuole tenere.
- Si legge come un generatore: `for each`, `Next()`, `Eof()`. Chi riceve diventa il proprietario del valore.
- `c.Close()`: da li' `Send` e' un errore, anche per chi stava aspettando posto; quello che e' gia' dentro si legge ancora.
- `c.Len`: quanti valori aspettano.
- Il canale non si cede: lo usano tutti i thread a cui e' stato passato.

```
proc produci(channel[ordine]! c)
  for int i := 1 to 1000
    c.Send(ordine(i))
  end
  c.Close()
end
var channel[ordine]! c := channel[ordine](100)
start produci(c)
for each ordine o in c
  o.stampa()
end
```

## Impact
- Spec nuova `channels`; requisiti nuovi in `object-handover`, `threads`, `contract-verifier`.
- Nessun pcode, nessuna parola riservata, nessuna versione nuova: `channel` e' un nome predefinito come `Compare`, e un programma che ha una sua `channel` va come prima.
- Codice: `interpreter.cpp`, `turni.cpp`, `verify.cpp`, `nativi/builtin.cpl`, manuali.
- I calcoli non vanno piu' veloci: gira un thread alla volta.
- Fuori da qui: `start` su un generatore (la change dopo), aspettare su piu' canali, un tempo massimo, canali senza posti (capienza 0).
