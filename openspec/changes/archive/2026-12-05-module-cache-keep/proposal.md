## Why

`./interpreter -t` termina con oggetti ancora bloccati: i contesti dei moduli `cnt10000000` e
`fib`. `test_cc_translation()` esegue `runModule(x)` e subito dopo `benchPcd(x)`; la prima
iterazione della misura chiama di nuovo `sys::caricaModulo` con lo stesso nome, che crea un
secondo modulo e sovrascrive in `modules` il primo senza rilasciarlo. Il primo resta bloccato
(e il suo `pcodeProgram` non viene mai liberato), `unloadModules` e `releaseSysObjs` non lo
vedono piu'.

## What Changes

- `sys::caricaModulo` controlla la cache **prima di tutto** (anche prima di `--jit`): se il nome
  c'e' gia' restituisce il modulo esistente, senza caricare ne' eseguire niente. Un modulo in
  cache non viene mai sovrascritto, quindi non puo' piu' restare orfano.
- `-b` e `-t` liberano **tutti** i moduli caricati (programma principale, moduli importati,
  moduli nativi) alla fine di ogni esecuzione: ogni iterazione della misura e ogni esecuzione
  singola di `-t` parte con la cache vuota. Un aiutante unico ("esegui e libera") e' usato dal
  ciclo di `benchPcd` e dalle esecuzioni singole di `test_cc_translation`.
- L'esecuzione normale non cambia: il modulo resta in cache fino a `releaseSysObjs`.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-modules`: un modulo gia' in cache non si ricarica neanche quando lo chiede il
  programma principale.
- `interpreter-cli`: misura e test liberano i moduli dopo ogni esecuzione.

## Impact

- `interpreter.cpp`: `sys::caricaModulo`, `benchPcd`, `test_cc_translation` (piu' l'aiutante).
- Nessun cambiamento di p-code, grammatica o output dei programmi.
