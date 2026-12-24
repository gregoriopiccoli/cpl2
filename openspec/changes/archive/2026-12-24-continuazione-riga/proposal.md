# Proposta: la continuazione di riga con '\'

## Why

Un'istruzione puo' andare su piu' righe solo dentro una parentesi aperta. Fuori (una lista di `var`, i modificatori e la
freccia di una firma, una condizione lunga) non c'e' modo di spezzarla.

## What Changes

- `\` in fondo a una riga, seguito solo da blank e commenti, unisce la riga alla successiva.
- Altrove, fuori da stringhe e commenti, e' l'errore `'\' must be at the end of the line`.
- Toglie un solo fine riga: una riga vuota o di solo commento dopo il segno chiude l'istruzione.
- Il p-code e' quello dell'istruzione scritta su una riga sola, quindi un errore a runtime riporta la sua prima riga.
- `compiler --repl` considera incompleto un pezzo che finisce dopo `\`.

Scartato `;` in fondo alla riga: oggi e' valido e separa, il contrario di unire.

## Capabilities

### New Capabilities

- `line-continuation`: la continuazione di riga con `\`.

### Modified Capabilities

(nessuna)

## Impact

- `parser.c` (scanner e `parse`), `elaborate.cpp` (`analizza`). Grammatica, p-code, interprete e `verify` non cambiano.
- Un nome non puo' piu' contenere `\` (prima lo scanner lo accettava).
