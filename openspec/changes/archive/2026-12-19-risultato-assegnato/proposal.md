# Proposal

## Why

Con `--typecheck` ogni `result := v` si controlla contro il tipo del risultato, ma una func che
**non assegna** `result` finisce con `nil` senza controlli, anche se il risultato e' dichiarato `T!`:

```
func int! t7(int! i) <t1>
  ? "non assegno result"
end
```

`t7(1)` vale `nil`, e l'errore arriva piu' tardi, dove il chiamante usa il valore (`pf2:6: result:
value nil is not compatible with type int!` in una func che fa `result := f(i)`). Per lo stesso motivo
`verify` deve supporre che ogni func possa restituire `nil`: il risultato di una chiamata risolta o di
un valore di tipo astratto e' "del tipo del risultato, **o nil**", e un `result := f(i)` in una func
`int!` resta `not proved` (segnalato su `pf.cpl`, 2026-12-19). La change `leggi-e-test` ha reso
comune proprio questo caso: un'astratta `func int! t1(...)` e implementazioni che non si vedono.

## What Changes

- Con `--typecheck`, quando una func arriva in fondo al corpo (`ENDFUNC`, dopo i `post`) con
  `result` ancora `nil`, il risultato si controlla come se il corpo avesse eseguito `result := nil`:
  con un tipo che rifiuta `nil` (`int!`, `C!`, `array[int]!`, un `with` che lo rifiuta) e' l'errore
  `result: value nil is not compatible with type int!`, sulla riga dell'`end` della func (o dell'ultimo
  `post` in coda). Un tipo che accetta `nil` (`int`, `any`) non cambia niente. Senza `--typecheck`
  niente cambia.
- Vale per func del modulo, metodi, func generiche (con il tipo istanziato) e implementazioni di
  astratte. Un'uscita per eccezione non controlla.
- **`verify`**: alla fine di una func con risultato `T!` (int!, bool!, una classe del modulo `C!`, un
  genere `T!`) un obbligo `type of result` "result non nil" sulla riga dell'`end`; il risultato di una
  chiamata risolta, e di una chiamata di un valore di tipo astratto, e' un valore del tipo dichiarato,
  **non nil** se il tipo lo esclude. Il `result := f(i)` di `pf.cpl` diventa `proved`.
- Nessun pcode nuovo, nessun cambio di formato.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `type-checking`: il controllo del risultato non assegnato.
- `contract-verifier`: l'obbligo alla fine delle func `T!` e il risultato non nil delle chiamate.

## Impact

- `interpreter.cpp`: `ENDFUNC` (nel salto di `run()`, `pcodejump`, e in `pcodeEndFunc::exec`) chiama,
  solo con `--typecheck` e `result` nil, un controllo fuori linea sul contesto della func.
- `verify.cpp`: l'obbligo a `ENDFUNC`, il risultato in `chiamataRisolta` e nella chiamata di un
  valore di tipo astratto; i riassunti (`risNonNil`) restano per i risultati che ammettono nil.
- Fixture: `test/type_check.cpl` (+ errori nei `try`), `test/verifica/risultato_assegnato.cpl` +
  `.ver`, `test/verifica/astratte_tipo.ver` e gli altri `.ver` che cambiano (da controllare uno per
  uno), `controesempi.cpl`.
- Manuali: `docs/tipi in cpl2.md` (sezione 11, quando i tipi sono controllati), `docs/verify in
  cpl2.md`, `docs/leggi in cpl2.md` 4.1; `AGENTS.md`, `todo.md`.
