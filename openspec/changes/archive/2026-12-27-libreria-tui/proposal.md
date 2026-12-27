# La libreria tui

## Why
`term` da' tasti, mouse e righe colorate: per una maschera con due campi e un pulsante ogni programma deve scriversi da solo fuoco, disegno, finestre sovrapposte e click. `tui` e' quella parte, scritta in cpl2: classi per i controlli, eventi per gli avvisi. E' anche la prima libreria di `lib/`, e il primo programma cpl2 di una certa dimensione che usa eventi, osservatori, contratti e `verify` insieme.

## What Changes
- Nuovo `lib/tui.cpl`, che si usa con `import tui` da qualunque cartella.
- Controlli: `Label`, `Button`, `Field`, `CheckBox`, `List`; `Rows` e `Columns` per disporli; `Window` per raccoglierli.
- `tui.Run(finestra)` apre il terminale, mostra la finestra e ritorna quando si chiude. Chiamata da un osservatore apre una finestra sopra quella di prima. `tui.Message` e `tui.Confirm` sono finestre pronte.
- `tui.Play(finestra, tasti)` fa lo stesso senza terminale e da' lo schermo come testo: serve alle prove.
- Il programma aggiunge controlli suoi derivando da `Control`.
- `make` compila anche i moduli di `lib/`.

```cpl2
import tui
class Saluto(tui.Window)
  var tui.Field! nome := tui.Field(20)
  var tui.Button! ok := tui.Button("OK")
  proc Init()
    title := "Saluto"
    Add(tui.Columns([tui.Label("Nome"), nome]))
    Add(ok)
  end
  proc conferma() observer ok.pressed
    tui.Message("Ciao " + nome.text)
    Close()
  end
end
tui.Run(Saluto())
```

## Capabilities

### New Capabilities
- `tui-library`: finestre e controlli a caratteri: fuoco, tasti, mouse, disposizione, eventi, prove senza terminale.

### Modified Capabilities
Nessuna. Linguaggio, p-code, interprete, `term` e `verify` non cambiano.

## Impact
- Nuovi: `lib/tui.cpl`, `test/tui_*.cpl`, `test/verifica/` per la libreria, `docs/tui in cpl2.md`.
- `Makefile`: i `.pcd` di `lib/`.
- Con `lib/` presente il messaggio di un modulo mancante nomina anche quella cartella: cambiano alcuni attesi di `moduli_test.sh`, `native_test.sh`, `param_test.sh`, `repl_test.sh`.
