# Proposal

## Why

`openspec validate --specs --strict` fallisce su 3 spec (`interpreter-cli`, `interpreter-contexts`,
`interpreter-pcodes`) per un solo motivo: 6 requisiti hanno una descrizione oltre i 500
caratteri, perché ognuno descrive più comportamenti insieme. Spezzarli rende ogni requisito
verificabile da solo e fa passare la validazione stretta.

## What Changes

Per ognuno dei 6 requisiti: sotto MODIFIED resta con lo stesso titolo e tutti i suoi scenari, e
la descrizione si riduce al comportamento principale senza cambiarne il significato; ogni
comportamento tolto diventa un requisito ADDED con scenari propri.

- `interpreter-cli` / "Selezione del file da eseguire" → resta l'esecuzione del solo percorso;
  nuovi: "Le opzioni non contano come percorsi", "Senza un solo percorso l'interprete non esegue
  niente".
- `interpreter-cli` / "Derivazione del percorso da caricare" → resta la regola del `.pcd`;
  nuovi: "Il punto si cerca solo nel nome di base", "Esecuzione e misura usano la stessa
  derivazione". Il riferimento a nomi interni (`pcodePathFor`, `runPcd`) esce dalla spec.
- `interpreter-contexts` / "Ogni nome di un contenitore ha una posizione stabile" → resta la
  regola generale; nuovi: "Il frame di una chiamata usa il layout della funzione", "Un'istanza usa
  le posizioni della sua classe".
- `interpreter-pcodes` / "Esecuzione del p-code FOREACH_INIT" → resta la forma a una collezione;
  nuovo: "FOREACH_INIT 2 crea un iteratore parallelo".
- `interpreter-pcodes` / "Esecuzione del p-code FOREACH_NEXT" → resta l'iteratore semplice;
  nuovo: "FOREACH_NEXT su un iteratore parallelo".
- `interpreter-pcodes` / "Esecuzione del p-code COMPR_APPEND" → resta la forma per gli array;
  nuovo: "COMPR_APPEND 2 inserisce una coppia nel dizionario".

Nessun comportamento cambia: il codice non si tocca.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-cli`: due requisiti accorciati, quattro aggiunti.
- `interpreter-contexts`: un requisito accorciato, due aggiunti.
- `interpreter-pcodes`: tre requisiti accorciati, tre aggiunti.

## Impact

- Solo le tre spec principali, all'archiviazione. Nessun file di codice, test o documentazione.
