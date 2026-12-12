# Proposta: runtest compila sempre i moduli importati, con --jit

## Why

`runtest` copia nella directory temporanea **tutti** i `.cpl` e i `.pcd` di `test/` (dal commit
`864c452`, per far funzionare gli `import`). Un modulo importato arriva quindi compilato in uno di due
modi, entrambi fragili:

- ha un `.out` e il suo nome viene prima di quello dell'importatore, così il suo test lo compila prima
  (`a_module`, `from_mod`, `time_imp`, ...): dipende dall'ordine alfabetico;
- non ha un `.out` (`q1`, `t_class`, `check_names_module`): è un test di sola compilazione, eseguito
  **dopo** i test completi, e l'importatore legge il `.pcd` rimasto in `test/` da una compilazione
  precedente. Il p-code eseguito può essere vecchio, e in un checkout pulito q, q2, t2_class e
  check_names falliscono (110 superati, 4 falliti).

Il secondo caso contraddice la spec (`runtest` esegue "il `.pcd` appena prodotto, non un `.pcd`
preesistente") e AGENTS.md ("A pre-existing `.pcd` in `test/` is neither read nor touched").

L'interprete ha già il meccanismo giusto: `--jit` ricompila un modulo importato quando il suo `.pcd`
manca o il `.cpl` accanto è più recente, con il `compiler` accanto all'interprete.

## What Changes

- `runtest` copia nella directory temporanea solo i `.cpl` (non più i `.pcd`).
- `runtest` esegue i test completi con `./interpreter --typecheck --jit`: ogni modulo importato si
  compila dal suo `.cpl` alla prima `import` del processo che non trova il `.pcd`, qualunque sia il suo
  nome o il tipo del suo test. Il programma principale lo compila `runtest` come oggi.
- I moduli con `.out` vuoto restano come sono (test completi che non stampano niente).

## Capabilities

### Modified Capabilities

- `test-suite`: l'esecuzione con `--jit` e i moduli importati compilati sempre dal sorgente.

## Impact

- `runtest.c`: la copia nella directory di appoggio, il comando dell'interprete, i commenti.
- `AGENTS.md`: sezione Tests (comando, niente copia dei `.pcd`, i moduli) e la nota su `time_imp`.
- Nessun cambiamento a compilatore e interprete; nessuna fixture cambia.
