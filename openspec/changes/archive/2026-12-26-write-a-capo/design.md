## Decisioni
- **La versione del p-code cambia anche se il formato e' lo stesso**: `LOADX Write` non dice da solo con quale regola fu scritto. `loadPcd`, per una versione fino alla `0.0.3`, costruisce `pcodeLoadXWrite003`, che lega il metodo di allora a un `File`, un `MemFile` o un `Socket`. Il codice compilato oggi non fa nessun controllo in piu'.
- **Il `Write` di allora sta in una tabella a parte** (`File@0.0.3`, `Socket@0.0.3`): non compare in `Dict` ne' fra le firme.
- **`WriteLine` resta**: fa lo stesso di `Write(text)`.
- **Il fine riga e' `\n` su ogni sistema**, come `WriteLine`. Nel vecchio cpl un file su Windows aveva `\r\n`; `Read` accetta tutti e due.
- **Il nome del parametro e' `newline`** (nel vecchio cpl `NewLine` per i file, `line` per i `Pipe`): per posizione le chiamate sono uguali.
- **Il terzo parametro del vecchio `File.Write`, `EndOfFile`** (tronca il file dopo la scrittura) non c'e': serviva a riscrivere una parte di un file, e cpl2 non ha `Seek`.
- **Il vecchio cpl non aveva un `Write` nei socket** (solo `Send`): qui segue i file per avere una regola sola.

## Rischi
- `p.Write(x, line := false)` su un `Pipe`, in un `.pcd` compilato fra `modulo-os` e questa change (lo stesso giorno, mai distribuito), si ferma con `parameter 'line' not found`.
