## Why

`1 / 0` fra interi non da' errore: `intObj::div`, `idiv` e `mod` (`basetypes.cpp`) calcolano
`value/oo->value` e `value % oo->value` senza controllo, che in C++ e' comportamento indefinito.
Su ARM64 (questa macchina) il risultato e' `0` e il programma continua con un valore sbagliato;
su x86 il processo muore con `SIGFPE`, senza la riga d'errore runtime. Lo stesso vale per
`INT_MIN / -1` e `INT_MIN mod -1` (overflow della divisione).

## What Changes

- `/`, `div` e `mod` fra due interi con divisore `0` sollevano un errore runtime
  `divisione intera per zero`, riportato come ogni errore runtime (`<modulo>:<riga>: ...`,
  codice 1).
- `INT_MIN / -1` e `INT_MIN div -1` danno `INT_MIN` e `INT_MIN mod -1` da' `0`: il risultato
  dell'aritmetica a 32 bit con il giro, come gia' fa il meno unario (`-INT_MIN`), invece del
  comportamento indefinito.
- La divisione con un operando float non cambia: segue IEEE (`1 / 0.0` e' `inf`).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-pcodes`: nuovo requisito sulla divisione intera per zero e sull'overflow.

## Impact

- `basetypes.cpp`: `intObj::div`, `intObj::idiv`, `intObj::mod`.
- Nessun cambiamento di p-code, grammatica o compilatore.
- Programmi che oggi dividono per zero e proseguono con `0` (ARM) si fermano con un errore.
