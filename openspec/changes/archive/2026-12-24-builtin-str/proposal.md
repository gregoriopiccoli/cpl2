# Proposta: il built-in Str

## Why

In cpl2 non c'e' un modo di trasformare un valore in una stringa: `"n = " + 5` e' l'errore `str + with a non str`, e
`?` stampa ma non da' il testo. Chi ne ha bisogno (un messaggio per `raise`, una riga da scrivere in un file, una
chiave composta) deve usare un ripiego, la chiave di un dict: `{v: nil}.Keys()[0]`. Funziona, ma non si capisce
leggendolo; e' emerso scrivendo `docs/cpl2 per LLM.md`, che oggi deve insegnarlo.

## What Changes

- `Str(value)`: il testo di `value`, **lo stesso che stampa `?`**. `Str(42)` = `"42"`, `Str(1.0)` = `"1.0"`,
  `Str(nil)` = `"nil"`, `Str([1, "a"])` = `"[1,a]"`, `Str(#2026-12-24#)` = `"2026-12-24"`.
- Firma: `func str Str(any value)`, pura: si puo' usare nei contratti e nelle func `pure`.
- Accetta qualunque valore e non ha errori propri.
- Nelle func `native auto` si traduce in C++ con ogni valore che quelle func possono usare: `int`, `float`, `bool`,
  `str`, i loro array e dizionari, `nil`.
- `verify` la conosce: il risultato e' una `str` non `nil`.
- La concatenazione non cambia: `"a" + 1` resta un errore, la conversione si scrive.

Esempi:

```
var int n := 5
raise("valore non ammesso: " + Str(n))
f.WriteLine(Str(x) + ";" + Str(y))
? Str(12).Len                          -- 2
```

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `builtin-functions`: il built-in nuovo `Str`.
- `native-translation`: `Str` nei corpi `native auto`.

## Impact

- `interpreter.cpp`: un `BUILTIN_FUNC` accanto a `Chr`. Nessun p-code nuovo e nessun cambio di `PCODE_VERSIONE`: i
  `.pcd` esistenti si eseguono come prima.
- `verify.cpp`: una riga in `testiFirme`. `nativi/builtin.cpl`: la descrizione con gli esempi.
- `traduci.c`: `Str` fra i built-in traducibili. L'interfaccia delle librerie native resta alla versione 3.
- Test: `test/str_builtin.cpl` nuovo; casi aggiunti in `test/native_auto.cpl`, `test/native_contenitori.cpl` e
  `test/verifica/`.
- Documenti: `docs/tipi in cpl2.md`, `docs/moduli in cpl2.md`, `docs/librerie native in cpl2.md`,
  `docs/cpl2 per LLM.md` (il ripiego `testo()` sparisce), `AGENTS.md`.
- Un programma che dichiara gia' un proprio nome `Str` continua a usare il suo.
