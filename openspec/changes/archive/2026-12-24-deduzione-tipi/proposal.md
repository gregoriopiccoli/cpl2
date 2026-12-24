# Proposta: `elaborate` deduce il tipo delle variabili dichiarate con `?`

## Why

Ogni dichiarazione vuole un tipo, anche quando il valore iniziale lo dice gia': `var vector[int, 10] v := vector[int, 10]()`. Con `?` si puo' non
scriverlo, ma la variabile diventa `any`: il compilatore accetta qualunque valore e `verify` non sa piu' niente di lei.

## What Changes

- `./elaborate prog.cpl` sostituisce il `?` che e' il tipo di una variabile con il tipo del suo valore, come `auto` in C++: `var ? x := 1` diventa
  `var int x := 1`. Senza assistente. `any` scritto per esteso non si tocca.
- `./elaborate --types` fa solo questo. `--list`, `--line` e `--dry-run` valgono anche per i `?`.
- `./verify --types` stampa i tipi dedotti (li usa `elaborate`).
- Tre difetti di `verify` corretti: il contenitore di una comprensione era creduto vuoto, `Keys()` era creduto `array[str!]`, un parametro di un
  tipo unione poteva avere nel controesempio un valore di un altro tipo.

## Impact

`verify.cpp`, `elaborate.cpp`, test, manuali e skill. Compilatore, interprete e p-code non cambiano: un `?` non elaborato resta `any`.
