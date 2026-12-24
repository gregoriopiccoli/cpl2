# Proposta: `Print`, il testo di ogni valore

## Why

`Str(v)` da' la stringa che stampa `?`, ma e' una funzione e non un metodo, e una classe non puo' decidere il proprio testo: un'istanza si stampa sempre
`<instance of m.punto>`, anche se la classe ha un metodo `Print`.

## What Changes

- **`v.Print()` su ogni valore non nil** restituisce il testo di `v`, lo stesso di `Str(v)`, senza stampare: numeri, stringhe, date, array, dict, tuple,
  proc, func, metodi, built-in, classi, istanze, tipi, enum, moduli, file, errori.
- **`Print` e' un metodo speciale delle classi**, come `Eq` e `Clone`: `func str Print() pure`. Se c'e', lo usano `?`, `??`, `Str`, le chiavi dei
  dict e la stampa dei contenitori: `? [p]` stampa `[punto 1]`. Senza, resta `<instance of m.punto>`.

## Impact

- `interpreter.cpp`, `basetypes`, `verify.cpp`, `traduci.c`, `nativi/`, test, manuali. Grammatica e p-code non cambiano.
- **P-code gia' compilato**: una classe che ha gia' un membro `Print` si stampa in modo diverso o, se non ha la forma giusta, da' errore a
  `ENDCLASS`. E' un'eccezione alla regola sul p-code precedente, come per `Clone`. Nessun test e nessun manuale usa quel nome.
- Un'istanza con `Print` usata come chiave di un dict ha come chiave quel testo: due istanze con lo stesso testo hanno la stessa chiave.
