## Why

Con `librerie-native` una func puo' avere il corpo in C++, ma bisogna scriverlo a mano, e tenerlo uguale a
quello cpl2 di riserva. Per le func di calcolo il corpo C++ si puo' ricavare da quello cpl2: si scrive una
volta sola, si esegue ovunque in cpl2 e, dove c'e' la libreria, da 5 a 80 volte piu' in fretta.

## What Changes

- **`native auto`** in fondo alla firma di una func o proc del modulo: il corpo e' scritto in cpl2, subito
  sotto come sempre o lontano con `native auto ...`, e il compilatore sa tradurlo in C++.
- **`compiler --native x.cpl`** mette in `x_native.cpp` anche i corpi tradotti. Un modulo con sole func `native
  auto` non ha bisogno di nessun file C++ scritto a mano.
- **Stesso comportamento di cpl2 con `-c`**: trabocco, divisione per zero, `nil`, contratti, messaggi, righe
  degli errori e valore di `raise`.
- **Che cosa si traduce**: `int`, `float`, `bool`, `str`; variabili locali, `if`, `switch`, cicli, contratti,
  `raise`, chiamate ad altre func `native`, i metodi di `str`, il modulo `math`.
- **Un corpo che non si traduce** e' un errore di `--native`, con riga e motivo. Senza `--native` si compila e si
  esegue in cpl2.
- **Interfaccia delle librerie, versione 2**: un errore puo' portare riga e valore. Le librerie della versione 1
  continuano a funzionare.

Esempi in `esempi/` (vedi `esempi/LEGGIMI.md`).

## Capabilities

### New Capabilities

- `native-translation`: `native auto`, i corpi traducibili, le garanzie di uguaglianza con cpl2.

### Modified Capabilities

- `native-libraries`: gli errori del C++ possono avere la riga del corpo e il valore di `raise`; le chiamate fra
  func tradotte eseguono i contratti.

## Impact

- `cpl2.gram`, `parser.c`: `native auto`; nuovo `traduci.c`, incluso da `parser.c`.
- `cpl2_native.h` (versione 2) e nuovo `cpl2_auto.h`, incluso solo dai file generati.
- `interpreter.cpp`, `libreria.cpp`: la versione 2. I metodi di `str` e le funzioni di `math` passano in
  `cpl2_testo.h` e `cpl2_math.h`, condivisi con il C++ generato.
- Nessun pcode nuovo, nessun cambio di `PCODE_VERSIONE`. `verify` non cambia: verifica gia' il corpo cpl2.
- `native_test.sh`, guida `docs/librerie native in cpl2.md`, `AGENTS.md`.
