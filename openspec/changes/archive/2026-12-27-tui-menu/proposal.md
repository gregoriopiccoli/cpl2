# Menu nella libreria tui, e un gestore di file

## Why
Un programma con molte operazioni ha bisogno di un menu, e `tui` non ce l'ha. L'esempio che lo mostra e' un gestore di file a due pannelli, come Norton Commander: serve anche a provare la libreria su un programma vero.

## What Changes
- `tui`: `MenuBar`, `Menu`, `MenuItem` (evento `chosen`, tasto rapido, spunta, voce spenta); `Frame`, un contenitore con cornice e titolo; `Input`, una domanda con un campo; `Choose`, una domanda con quanti pulsanti si vuole; `List.styles`, lo stile di ogni riga; `Control.Shortcut`, un tasto che nessuno ha usato.
- `os.IsLink(name)`: dice se un nome e' un collegamento simbolico. Senza, una cancellazione ricorsiva puo' entrare nella cartella vera.
- `docs/commander con tui.cpl`: due pannelli, navigazione, copia, spostamento, cancellazione, cartelle nuove, visione di un file.

## Capabilities

### New Capabilities
Nessuna.

### Modified Capabilities
- `tui-library`: menu, cornici, domande, stili delle righe.
- `os-module`: `IsLink`.

## Impact
- `lib/tui.cpl`; `sistema.cpp`, `sistema.h`, `interpreter.cpp`, `verify.cpp`, `nativi/os.cpl`.
- Linguaggio e p-code non cambiano. Il modulo `os` ha un nome in piu'.
