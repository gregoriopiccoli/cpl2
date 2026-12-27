## Why
`import` cerca un modulo solo nella cartella di chi lo importa e in quelle sotto. Una libreria usata da piu' programmi, come sara' `tui`, va oggi copiata accanto a ognuno.

## What Changes
- Se il modulo non e' accanto a chi lo importa, `import` lo cerca nelle cartelle date con la nuova opzione `--path <cartella>` (`-p`, ripetibile), nell'ordine, e poi nella cartella `lib/` accanto all'interprete.
- La stessa opzione, con le stesse regole, in `verify` ed `elaborate`.
- L'interprete trova `lib/` e `compiler` accanto al suo eseguibile anche quando e' lanciato dal `PATH` o da un collegamento. Oggi in quei casi `--jit` e `-i` si fermano con `jit: compiler not found`.
- Un errore nuovo quando un programma carica due file diversi che avrebbero lo stesso nome di modulo.

## Impact
- Spec: `module-search` (nuova), `interpreter-modules`, `jit-compilation`, `local-modules`, `value-serialization`, `contract-verifier`, `elaborate-tool`.
- Nessun pcode nuovo, nessuna versione nuova. Un programma i cui `import` riescono oggi carica gli stessi file: la ricerca prosegue solo dove prima c'era `import failed`.
- Codice: `cli.c` (opzione ripetibile), `ricerca.cpp` (nuovo, incluso da `interpreter.cpp`, `verify.cpp` ed `elaborate.cpp`), `jit.cpp`, manuali, prove.
- `compiler` non cambia: non legge i moduli importati.
- Fuori da qui: i nomi dei programmi (`design.md`, D9), il contenuto di `lib/` (`tui`), una variabile d'ambiente con le cartelle.
