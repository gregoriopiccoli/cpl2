# Un testo su piu' righe nella libreria tui, e un editor

## Why
`tui` ha solo `Field`, una riga. Per un editor, una nota o una lettera serve un controllo che modifichi un testo intero.

## What Changes
- `tui.TextArea`: scrivere, selezionare con tasti e mouse, copiare e incollare, annullare e ripetere, cercare e sostituire, scorrere nei due versi, tabulazioni.
- `tui.Clipboard` e `tui.SetClipboard`: gli appunti del programma.
- `Run` non ridisegna fra un tasto e l'altro quando ne sono gia' arrivati altri: un testo incollato di 3.700 caratteri passa da 6,5 a 0,3 secondi.
- `docs/editor con tui.cpl`: un editor di file di testo.

## Capabilities

### New Capabilities
Nessuna.

### Modified Capabilities
- `tui-library`: `TextArea`, gli appunti, il disegno con molti tasti in attesa.

## Impact
- `lib/tui.cpl`, che ora importa anche `file` (un `MemFile` per dividere il testo in righe).
- Linguaggio, p-code e interprete non cambiano.
