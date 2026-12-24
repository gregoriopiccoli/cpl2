# Proposta: una skill per -? e =?, con elaborate che controlla

## Why

`elaborate` chiama un assistente che vede solo il sorgente e il manuale per LLM, non puo' provare niente e non puo' chiedere chiarimenti.
Chi lavora gia' in Claude Code ha un assistente che conosce il progetto e con cui si parla: vorrebbe dirgli "controlla le domande".

Una skill da sola pero' non basta: "non toccare il codice", "niente `assume`", "nessun `ok` senza prove" sarebbero istruzioni, controllate da chi
risponde. Quelle regole deve continuare a farle rispettare un programma.

## What Changes

- **`elaborate --line <n> --answer <file>`**: la risposta e' gia' scritta in un file (`-`: stdin). Un tentativo solo, nessun assistente. Gli
  stessi controlli, la stessa scrittura; se la risposta e' rifiutata, il motivo e uscita 1.
- **`elaborate --line <n> --code`**: stampa il codice a cui si riferisce la domanda, senza la frase e senza commenti. Serve a farlo descrivere da
  chi non sa che cosa dovrebbe fare.
- **La skill `cpl2-elaborate`**, in `.claude/skills/`: trova i segni, studia il codice, chiede all'utente se la frase e' ambigua, scrive la
  risposta e la consegna a `elaborate`. Non scrive mai lei l'esito nel sorgente.

```
$ ./elaborate --line 2 --answer risposta.txt m.cpl
m.cpl:2: =? "restituisce il massimo di a" rejected: 'verdict ok', but laws or tests fail:
  m:11: test trovaMax failed: expected -1, got 0
```

`--assistant` resta com'e': per gli script, per gli altri modelli e per i test.

## Capabilities

### New Capabilities

- `elaborate-skill`: che cosa fa la skill e che cosa non deve fare.

### Modified Capabilities

- `elaborate-tool`: `--answer` e `--code`.

## Impact

- `elaborate.cpp`; `elaborate_test.sh`. Compilatore, interprete, `verify` e p-code non cambiano.
- `.claude/skills/cpl2-elaborate/SKILL.md`, nuovo. Oggi il repository non ha una cartella `.claude`.
- `docs/elaborazione in cpl2.md`, `AGENTS.md`.
