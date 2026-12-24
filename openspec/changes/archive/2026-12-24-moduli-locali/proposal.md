# Proposta: module local, un modulo che serve solo al suo gruppo

## Why

Un gruppo di moduli in una cartella ha di solito una parte pubblica e una interna. Oggi la differenza sta solo nelle intenzioni:
qualunque programma puo' scrivere `import geo.base`, e da quel momento `geo/base` non si puo' piu' cambiare liberamente. `local`
nasconde un nome, non un modulo intero.

## What Changes

- `module local`, prima istruzione di un sorgente, dichiara il modulo **interno alla sua cartella**. Lo importano solo:
  - i moduli della stessa cartella;
  - la **facciata**: il modulo con il nome della cartella, accanto a lei (`geo.cpl` per `geo/`).
- Ogni altro `import` o `from` e' un errore a runtime, prima di eseguire il modulo: `module geo.base is local to geo`.
- Il simbolo di un modulo interno e' `local` da solo in chi lo importa: `geo.base.x` e `from geo import base` non lo fanno
  uscire dalla facciata. Per esporre qualcosa la facciata lo dichiara: `from geo.base import calcola`, `type base.punto punto`.
- Si combina con la traduzione in C++: `module local native auto`.
- `verify` segnala l'import vietato senza eseguire.

```
-- geo/base.cpl                  -- geo.cpl, la facciata
module local                     import geo.base
                                 from geo.base import calcola
class punto                      type base.punto punto
  var float x, y
end                              func punto nuovo()
func int calcola(int n)            result := base.punto()
  result := n * 2                end
end
```

```
-- main.cpl
import geo
? geo.calcola(4)                 -- 8
var geo.punto p := geo.nuovo()   -- va bene: geo espone la classe
? geo.base                       -- base is local to module geo
import geo.base                  -- module geo.base is local to geo
```

## Capabilities

### New Capabilities

- `local-modules`: la dichiarazione, chi puo' importare, il simbolo `local`, gli errori.

### Modified Capabilities

- `contract-verifier`: l'obbligo `import` su un modulo interno.

## Impact

- `cpl2.gram`, `parser.c`, `pcodes.h/.c`: `module local` e un pcode nuovo, `MODULE_LOCAL`. Nessun cambio di `PCODE_VERSIONE`: i `.pcd` di
  prima non lo contengono e si comportano come oggi.
- `interpreter.cpp`: `loadModule`, `IMPORT`, `FROM`. Nessun codice caldo. `verify.cpp`: import e nomi.
- Test: `moduli_test.sh`. Documenti: `docs/moduli in cpl2.md`, `docs/cpl2 per LLM.md`, `AGENTS.md`.
