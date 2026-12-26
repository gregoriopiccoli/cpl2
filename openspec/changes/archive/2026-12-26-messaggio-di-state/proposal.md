## Why
`assert`, `assume`, `pre`, `post` e `invariant` accettano un messaggio; `state`, che e' un contratto come loro, no.

## What Changes
- `state f.Opened : <messaggio>`: il messaggio, in fondo e uno solo per tutte le voci, prende il posto di quello normale quando l'oggetto non e' nello stato o e' `nil`.
- Un nome che non e' uno stato, e un valore che non puo' averne, mantengono il loro errore.
- P-code: ogni voce e' `<oggetto> <messaggio> STATE "Opened: f"`. Nessun pcode nuovo; uno `state` senza messaggio da' lo stesso p-code di prima, quindi non c'e' compatibilita' da decidere.

## Capabilities

### Modified Capabilities
- `state-statement`: il messaggio facoltativo.

## Impact
`cpl2.gram`, `parser.c`, `interpreter.cpp`, `verify.cpp`, `misto.c`; manuali `stati nelle classi`, `contratti`, `cpl2 per LLM`.
