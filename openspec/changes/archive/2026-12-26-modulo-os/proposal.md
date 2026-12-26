## Why
cpl2 non sa copiare o cancellare un file, guardare che cosa c'e' in una cartella, ne' lanciare un altro programma. Nel vecchio cpl lo facevano il modulo `os` e una parte del modulo `file`.

## What Changes
- Modulo nativo `os` con i nomi del vecchio cpl: `Exist`, `ReadOnly`, `Delete`, `Rename`, `Copy`, `Move`, `Dir`, `DirCount`, `IsDir`, `Cd`, `Md`, `Rd`, `Exec`, `SystemInfo`, `UserName`, `ProgramDataPath`, `SLASH`, `NEW_LINE`, `PLATFORM_WIN`, `PLATFORM_UNIX`. In piu' `os.Error()` e `os.Wait(pid)`.
- Tipo `file.Pipe`: un canale verso un programma lanciato con `os.Exec`, da leggere o scrivere mentre il programma gira.
- `os.Exec` accetta il comando anche come lista (`["ls", nome]`), senza passare dalla shell; `input`, `output` ed `error` possono essere un `Pipe` o un `File`, e il `Pipe` in uscita da un programma puo' entrare in un altro.
- Nel modulo `file`: `Delete`, `Rename`, `ReadOnly`, `Path`, `Name`, `Ext`, `Touch`, `Time`, `SetTime`.
- I file aperti da cpl2 non passano piu' ai programmi lanciati.
- **BREAKING** un modulo dell'utente chiamato `os` non si puo' piu' importare, come per `zip`, `socket`, `ipc` e `param`.

## Impact
- Spec: `os-module` (nuova), `file-module`, `contract-verifier`, `elaborate-tool`, `builtin-descriptions`, `pure-functions`.
- Nessun pcode nuovo e nessuna versione nuova: i `.pcd` di prima girano come prima.
- Codice: `sistema.cpp`/`sistema.h` (nuovi, come `rete.cpp`), `Makefile`, `interpreter.cpp`, `archivio.cpp`, `parser.c` (`moduliInterni[]`), `verify.cpp`, `elaborate.cpp`, `nativi/os.cpl`, `nativi/file.cpl`, `verify_test.sh`, `nativi_test.sh`, manuali.
