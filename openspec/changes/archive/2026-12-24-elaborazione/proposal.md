# Proposta: =? chiede se il codice fa quello che si vuole, elaborate risponde

## Why

`-? "..."` segna un pezzo di programma da scrivere. Manca il contrario: un segno per dire "questo codice dovrebbe fare cosi': e' vero?".
Oggi la frase puo' stare solo in un commento, che nessuno controlla e che resta li' anche quando il codice cambia.

Un "si', va bene" detto da un assistente vale poco. Vale se porta prove che gli strumenti di cpl2 rieseguono: contratti per
`verify`, leggi e test per `./interpreter -l`.

## What Changes

- **`=? "frase"`**, prima istruzione di un corpo (func, proc, metodo) o di un blocco `begin`: la domanda riguarda tutto fino all'`end`.
  Non fa niente a runtime.
- **L'esito sta sulla stessa riga**, con un'impronta: `=? "frase" ok #3f2a91c0`. `ok`, `ko` o `ask` (la frase e' ambigua). Se
  cambia la frase o il codice, l'impronta non torna e l'esito e' **scaduto**.
- **`verify`** elenca le domande aperte, scadute, `ko` e `ask`.
- **`./elaborate prog.cpl`**, programma nuovo, si lancia solo a mano e riscrive il sorgente:
  - `-?` viene **svolto**: il codice prende il suo posto e la frase diventa un `=?`, ancora senza esito;
  - `=?` viene **esaminato**: aggiunge prove ed esito, senza cambiare le istruzioni esistenti.
- L'assistente e' un comando esterno scelto dall'utente. Compilatore, interprete e `verify` non lo chiamano mai.

```
func int trovaMax(array[int]! a) pure
  =? "restituisce il massimo di a" ko #3f2a91c0
  -- con soli numeri negativi restituisce 0
  pre a.Len > 0
  result := 0
  for each int! v in a
    if v > result
      result := v
    end
  end
end
law trovaMax.elemento(array[int] a) a <> nil implies (exists int v in a : v = trovaMax(a))
law trovaMax.maggiore(array[int] a) a <> nil implies (all int v in a : v <= trovaMax(a))
test trovaMax for each [[1,5,3], [2], [-3,-1]]
test trovaMax([-3,-1]) = -1
```

Prima c'era solo la frase: il resto lo ha aggiunto `elaborate`. I due `test` falliscono, e restano nel sorgente finche' il codice non
e' corretto. L'approvazione e' guardare le differenze e fare il commit.

## Capabilities

### New Capabilities

- `code-questions`: `=?`, gli esiti, l'impronta, la scadenza.
- `elaborate-tool`: il comando, l'assistente, che cosa puo' scrivere e dove, i controlli prima di scrivere.

### Modified Capabilities

- `contract-verifier`: l'elenco delle domande.

## Impact

- `cpl2.gram`, `parser.c`, `pcodes.h/.c`, `pcodeinterp.h`, `interpreter.cpp`: il token `=?` e un pcode nuovo, `QUESTION`, senza effetto.
  Nessun cambio di `PCODE_VERSIONE`; i sorgenti senza `=?` danno lo stesso `.pcd`.
- `verify.cpp`: l'elenco. `traduci.c`, `misto.c`: `QUESTION` si salta e non entra nell'impronta delle librerie native.
- `elaborate.cpp`, nuovo, nel `Makefile`. Test: fixture e `elaborate_test.sh` con assistenti finti, senza rete.
- Documenti: `docs/elaborazione in cpl2.md` (nuovo, con le istruzioni per l'assistente), `docs/cpl2 per LLM.md`, `docs/verify in cpl2.md`,
  `AGENTS.md`; la nota in `typedhole.cpl` 4.7.
