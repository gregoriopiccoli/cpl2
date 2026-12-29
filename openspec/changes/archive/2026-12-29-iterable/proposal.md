# Proposta: `Iterable`, l'interfaccia di quello che si scorre

## Why

`for each` accetta solo collezioni e generatori: una classe che da' elementi uno alla volta (`sqlite.ResultSet`, un file) deve offrire un metodo generatore come `Rows()`. E non c'e' un modo di scrivere una
proc che riceve "qualcosa da scorrere", senza sapere se e' un file, una query o un generatore.

## What Changes

- **`Iterable[T]`**, un'interfaccia predefinita: `func T Next()`, `func bool Eof()`, `proc Close()`. Una classe che la dichiara, `class Righe <Iterable[str]>`, si usa in un `for each`. Chi ha un `Next` per altri
  motivi e non la dichiara non cambia.
- **`File`, `MemFile` e `Pipe`** hanno `Next()`, sinonimo di `Read()`, e si scorrono per righe.
- **I valori nativi contano come `Iterable`**: `generator[T]` e' un `Iterable[T]`, file e pipe sono `Iterable[str]`. `proc importa(Iterable[str]! righe)` li accetta tutti.
- **Una regola in meno sulle interfacce generiche**: chi implementa `<I[int]>` non deve piu' avere un membro chiamato come il parametro di tipo di `I`.
- **BREAKING** `sqlite.ResultSet` e' `Iterable[T]` e perde `Rows()`: `for each Cliente! k in c.Query[Cliente](sql)`.

## Impact

- `predefiniti.cpl`, `interpreter.cpp`, `verify.cpp`, `lib/sqlite.cpl`, `nativi/file.cpl`, esempi, test, manuali. Grammatica e p-code non cambiano.
- **P-code gia' compilato**: nessuna compatibilita' da mantenere (deciso dal proprietario del progetto, 2026-12-29).
