# Proposta: il modulo nativo `file`

## Why

Un programma cpl2 oggi non puo' leggere ne' scrivere file: ha solo lo standard output. Serve un
accesso semplice ai file di testo (leggere a righe o tutto, scrivere, accodare) e due domande sul
file system (esiste? quanto e' grande?), con le regole gia' usate dai built-in.

## What Changes

- Nuovo modulo nativo `file` (`import file`), scritto in C++ come `time`, con:
  - il tipo `file.File`: `file.File()` crea un file chiuso; e' un tipo vero (`var file.File f`,
    `is`, `--typecheck`);
  - `file.Open(name, mode:="r")`: un `File` aperto, oppure `nil` se il sistema non apre il file;
  - `file.Exist(name)`: `bool`, vero solo per un file regolare;
  - `file.Size(name)`: i byte come `int`, `-1` se non e' un file regolare.
- Metodi di `File`: `Open(name, mode:="r")`, `Close()`, `Read()` (una riga, senza `\n` ne' `\r`),
  `ReadAll()` (fino alla fine), `Write(s)`, `WriteLine(s)` (con `\n`), `Eof()` (vero quando non
  resta niente da leggere).
- Modi: `"r"` lettura (default), `"w"` crea o svuota, `"a"` crea o accoda.
- Errori a runtime (prendibili): modo non valido, `f.Open` che fallisce o su un file gia' aperto,
  lettura su un file chiuso o in scrittura o alla fine, scrittura su un file chiuso o in lettura,
  `Size` oltre l'intervallo di `int`. `Close` su un file chiuso non fa niente.
- Un `File` aperto non piu' raggiungibile si chiude quando il GC lo raccoglie e a fine programma.

## Capabilities

### New Capabilities

- `file-module`: il modulo nativo `file`, il tipo `File`, i suoi metodi e le funzioni del modulo.

### Modified Capabilities

- `test-suite`: un test completo gira con la directory temporanea come directory corrente, cosi' i
  file che scrive non finiscono nel repository. (`native-modules` non cambia: un modulo nativo segue
  gia' le sue regole, qui si aggiunge solo un nome che e' un tipo invece di una funzione.)

## Impact

- `interpreter.cpp`: `fileType` (tipo, chiamabile), `fileObj` (con `FILE*`, chiuso nel distruttore),
  `NATIVE_MODULE(file)` con `Open`/`Exist`/`Size` e il nome `File`, `NATIVE_METHODS(File)`, le macro
  `BI_SELF_File`/`BI_RIT_File`, il rilascio del tipo in `releaseSysObjs`.
- `runtest.c`: l'interprete di un test completo si lancia dalla directory temporanea (oggi gira
  nella directory corrente di `runtest`, cioe' la radice del repository).
- Test: `test/file_mod.cpl` + `.out` (file creati con percorsi relativi, quindi nella directory
  temporanea), errori in `try`/`catch`.
- `AGENTS.md`: paragrafo sul modulo `file`.
