# Proposta: compiler --build crea la libreria nativa

## Why

Per usare `native auto` servono oggi due comandi: `compiler --native x.cpl`, poi il compilatore C++ con le opzioni giuste
(`-std=c++17 -O2 -shared -fPIC -I <cpl2>`). Il secondo e' sempre uguale, e' facile da sbagliare e il C++ in quel caso
non lo vede nessuno. Un'opzione che fa tutto rende la traduzione in C++ un solo passo.

## What Changes

- `compiler --build x.cpl` fa quello che fa `--native` e poi chiama il compilatore C++ per creare `x.so` (`x.dll` su Windows)
  accanto a `x.pcd`.
- Compila `x_native.cpp` e, se il modulo ha func `native` scritte a mano, anche `x.cpp`. Se `x.cpp` serve e non c'e', un
  errore lo dice.
- La libreria nuova prende il posto della vecchia **solo se la compilazione riesce**.
- `CXX` sceglie il compilatore C++, `CPL2_CXXFLAGS` aggiunge opzioni (`-lz`, `-O3`).
- `--native` resta com'e': serve a chi ha un `Makefile`, a chi non ha un compilatore C++ e la prima volta che si scrive
  una func a mano.

Esempi:

```sh
./compiler --build numeri.cpl                              # numeri.pcd, numeri_native.*, numeri.so
CPL2_CXXFLAGS=-lz ./compiler --build controllo.cpl         # con una libreria C
CXX=clang++ ./compiler --build numeri.cpl
```

```
$ ./compiler --build saluti.cpl
saluti.cpl: cannot open saluti.cpp: the C++ body of 'saluta' goes there
```

## Capabilities

### New Capabilities

- `native-build`: l'opzione `--build` del compilatore, quali file compila, con quale comando, che cosa succede quando
  la compilazione fallisce.

### Modified Capabilities

(nessuna: `--native` non cambia)

## Impact

- `parser.c`: una riga in `tabOpzioni` e il lancio del compilatore C++ dopo `raccordoNativo`. `cli.c` non cambia.
- Interprete, p-code, `verify`, `--jit` e interfaccia delle librerie native: invariati.
- Test: `native_test.sh`.
- Documenti: `docs/librerie native in cpl2.md` (1, 8, 10, 11, 15, 16), `docs/cpl2 per LLM.md` se cita le librerie, `AGENTS.md`.
