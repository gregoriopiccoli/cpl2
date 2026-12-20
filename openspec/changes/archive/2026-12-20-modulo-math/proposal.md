# Proposta: il modulo nativo `math`

## Why

cpl2 ha i `float` e le quattro operazioni, ma nessuna funzione matematica: per una radice quadrata
bisogna scrivere a mano il metodo di Newton (come `euclidea` in `purefunctions.cpl`), e non c'e' modo
di passare da un `float` a un `int` (arrotondare, troncare). Serve un modulo con le funzioni
principali, scritto in C++ come `time` e `file`, e **puro**: le funzioni matematiche devono potersi
chiamare in una func `pure`, in un `pre`/`post`, in una legge.

## What Changes

- Nuovo modulo nativo `math` (`import math`, poi `math.Sqrt(2.0)`), con le funzioni chieste:
  `Exp`, `Log` (base 10, o `base`), `Ln` (naturale), `Pow`, `Sqr` (il quadrato), `Sqrt`, `Sin`,
  `Cos`, `Tan`, `Arcsin`, `Arccos`, `Arctan`.
- Proposte in piu':
  - costanti `Pi`, `E`, `Inf` (cpl2 non ha letterali con esponente ne' per l'infinito);
  - `Log2`, `Cbrt`, `Hypot`, `Arctan2(y, x)`, `Sinh`, `Cosh`, `Tanh`, `Radians`, `Degrees`;
  - `Abs`, `Sign`, `Min`, `Max`, `Clamp`, `Gcd`, `Lcm`;
  - da `float` a `int`: `Floor`, `Ceil`, `Round`, `Trunc` (oggi impossibile);
  - `IsNan`, `IsInf`, `IsFinite`.
- Un argomento `int` si promuove a `float` come in ogni parametro `float`. `Abs`, `Sqr`, `Min`, `Max`,
  `Clamp` e `Pow` con base intera ed esponente intero non negativo **restano interi** (con l'errore
  `integer overflow` come l'aritmetica).
- Errori a runtime (prendibili con `try`): un argomento fuori dal dominio, cioe' un risultato `nan`
  da argomenti che non lo sono (`Sqrt: argument out of domain: -1.0`); un valore che non entra in un
  `int` (`Round: the value does not fit an int: ...`). Un risultato infinito da argomenti finiti
  (`Exp(1000.0)`, `Ln(0.0)`) segue IEEE come la divisione fra `float`: `inf`/`-inf`.
- Le funzioni di `math` sono **pure**; quelle di `time` e `file` restano non pure.

## Capabilities

### New Capabilities

- `math-module`: il modulo nativo `math`, le sue costanti e funzioni, i tipi dei risultati e gli
  errori.

### Modified Capabilities

- `pure-functions`: un modulo nativo puo' dichiarare pure le sue funzioni (`math`); `time` e `file`
  no.

## Impact

- `interpreter.cpp`: `NATIVE_MODULE_PURO(math)` (come `NATIVE_MODULE`, con `bi_puro=true`), i tipi di
  parametro `P_NOTFLOAT` (C++ `double`) e `P_NOTNUM` (`int|float` senza nil), i tipi del risultato
  `float` e `int|float`, le costanti come nomi del modulo, il controllo di dominio.
- Nessun cambiamento di grammatica, di p-code ne' di `PCODE_VERSIONE`; nessun pcode nuovo.
- `verify`: nessun cambiamento (una chiamata `math.f(x)` e' opaca come ogni chiamata di modulo).
- Test: `test/math_mod.cpl` + `.out` (errori nei `try`), `test/math_mod_err.cpl` (compile-only).
- Documentazione: `docs/moduli in cpl2.md` (nuova sezione `math`), `AGENTS.md`, `todo.md`.
