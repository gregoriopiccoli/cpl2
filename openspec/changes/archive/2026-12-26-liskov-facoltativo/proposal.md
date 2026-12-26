## Why
La regola di Liskov e' quella normale e chi la toglie scrive `not liskov`; chi vuole dire che la scelta di tenerla e' voluta non ha modo di scriverlo.

## What Changes
- `class C liskov`, nello stesso punto di `not liskov`: facoltativo, lo stesso p-code di `class C`. Interprete e `verify` non cambiano.
- Un'altra parola in quel punto e' `only 'liskov' or 'not liskov' is allowed here, not 'x'`.

## Capabilities

### Modified Capabilities
- `liskov-classes`: la parola `liskov` facoltativa.

## Impact
`cpl2.gram`, `parser.c`; manuali `classi` e `cpl2 per LLM`.
