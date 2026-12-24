## Why

Certe funzioni si vorrebbero scrivere in C++: quelle che fanno molti calcoli, e quelle che cpl2 non puo'
esprimere (il sistema operativo, una libreria esistente). Oggi si puo' fare solo aggiungendo un modulo dentro
`interpreter.cpp`, cioe' con un interprete diverso per ogni programma. Serve una libreria separata che
accompagni il `.pcd` del modulo, `geo.so` (o `geo.dll`) accanto a `geo.pcd`, senza toccare l'interprete.

## What Changes

- **`native`** in fondo alla firma di una func o proc del modulo: il corpo e' in C++, nella libreria del
  modulo. Finora era ammesso solo in un `builtin module`.
- **`native ...`**: il corpo e' in C++ e c'e' anche quello cpl2 di riserva, scritto con `... func f`. Se la
  libreria manca si esegue il corpo cpl2.
- **Tipi al confine:** `int`, `float`, `bool`, `str`, con e senza `!`.
- **`compiler --native geo.cpl`** scrive, oltre a `geo.pcd`, `geo_native.h` (le dichiarazioni da
  realizzare) e `geo_native.cpp` (il raccordo). I corpi si scrivono a mano in `geo.cpp`.
- **L'interprete** carica la libreria accanto al `.pcd`, controlla versione e firme, controlla sempre i tipi
  degli argomenti e trasforma le eccezioni C++ in errori cpl2.
- **`--no-native`**: l'interprete ignora le librerie e usa i corpi cpl2, per confrontare le due versioni.
- Contratti, default, parametri per nome, `local`, `pure` restano quelli di cpl2: il C++ non li vede.

Esempi completi, con la loro uscita, in `esempi/` (vedi `esempi/LEGGIMI.md`).

## Capabilities

### New Capabilities

- `native-libraries`: func e proc con il corpo in una libreria C++ accanto al `.pcd`, la generazione del
  raccordo, il caricamento e i controlli.

### Modified Capabilities

- `builtin-descriptions`: `native` non e' piu' riservato ai sorgenti `builtin module`.

## Impact

- `cpl2.gram`, `parser.c`: `native ...`, controllo dei tipi della firma, opzione `--native`.
- `pcodes.h`/`pcodes.c`: `NATIVE_ARGS` (162) e `NATIVE` (163), solo aggiunti: nessun cambio di
  `PCODE_VERSIONE`, i `.pcd` esistenti girano come prima.
- `interpreter.cpp` e un nuovo `libreria.cpp` (caricamento, portabile su Windows come `jit.cpp`); nuovo
  `cpl2_native.h`, incluso dall'interprete e dai file generati.
- `verify.cpp`: i due pcode nuovi.
- `AGENTS.md`: il vincolo sulle versioni vale anche per l'interfaccia. Manuale `docs/moduli in cpl2.md`.
- Nuovo `native_test.sh`: gli esempi compilati davvero, con e senza librerie.
