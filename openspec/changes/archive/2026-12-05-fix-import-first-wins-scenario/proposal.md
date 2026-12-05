# Proposal

## Why

La spec `interpreter-contexts` ha ancora lo scenario "import di un nome gia' presente
(first-wins)": `import q1` con un simbolo `q1` già presente non darebbe errore. Non è mai stato
vero (il codice lancia `name already in context`), e con la change `native-modules` anche la spec
`interpreter-modules` dice che è un errore. Le due spec si contraddicono.

## What Changes

- Lo scenario diventa "import di un nome gia' presente": `import q1` con un `q1` già presente
  fallisce con `name already in context`, come la ridichiarazione con `var`.
- OpenSpec non permette di rinominare uno scenario in un MODIFIED, quindi il requisito "Dichiarare
  due volte lo stesso nome nello stesso contenitore e' un errore" si toglie e si aggiunge come
  "Un nome gia' presente nello stesso contenitore non si dichiara di nuovo", con lo stesso
  contenuto, lo scenario corretto e uno scenario esplicito per il superlevel.
- Nessun cambiamento al codice: allinea la spec al comportamento attuale.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-contexts`: il requisito sulla doppia dichiarazione è sostituito; lo scenario
  dell'`import` passa da "first-wins" a errore.

## Impact

- Solo `openspec/specs/interpreter-contexts/spec.md` (all'archiviazione). Nessun file di codice,
  test o documentazione: `AGENTS.md` e `interpreter-modules` dicono già che è un errore.
