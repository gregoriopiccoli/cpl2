## Why

Il tipo che rifiuta `nil` si stampa oggi `not int`, una forma che il sorgente non usa mai in quella
posizione (si scrive `int not` o `int!`) e che nelle firme si legge male: `Left(not int count)`.
La notazione `T!`, gia' accettata dal lexer, e' piu' corta e coincide con quello che si scrive.

## What Changes

- `notType::print` stampa `<tipo>!` invece di `not <tipo>`: `int!`, `array[str!]`,
  `tuple[int!,str]`, `any!`.
- Con un predicato il `!` segue il tipo base: `int! with(...)` invece di `not int with(...)`.
- Per effetto di `stampaTipo`, cambiano le firme stampate di proc, func, built-in e metodi
  (`<func str str.Left(int! count) -- built-in>`) e i messaggi del check di tipo
  (`... non e' compatibile con il tipo int!`).
- Tutto il testo descrittivo (specs, `AGENTS.md`, commenti delle fixture) passa alla notazione `T!`.
- **Nessun cambiamento di sintassi**: `int not` e `int!` restano entrambi validi nel sorgente,
  la grammatica e il lexer non cambiano, il p-code e' identico.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `type-checking`: la regola di stampa dei tipi aggiunge `T!`; le altre requirement passano alla
  notazione `T!`.
- `with-types`: la stampa del tipo con `with` e `not` diventa `int! with(...)`.
- `builtin-functions`, `builtin-methods`, `string-methods`, `array-methods`, `dict-methods`,
  `date-methods`, `time-module`, `is-operator`, `enum-types`, `type-alias`: firme, messaggi e
  testo nella notazione `T!` (nessun cambiamento di comportamento oltre la stampa).

## Impact

- `interpreter.cpp`: `notType::print` (una riga piu' il caso `withType`).
- Output atteso di 9 fixture `.out` (at, str_methods, array_methods, dict_methods, date_methods,
  time_mod, type_print, with_types, typecheck_builtin), i commenti dei `_err.cpl` e le intestazioni
  delle fixture.
- `AGENTS.md`: ogni stampa `not X` diventa `X!`, con la nota che `X not` resta sinonimo nel sorgente.
- Programmi che confrontano la stampa di un tipo o di una firma come stringa vedono il nuovo testo.
