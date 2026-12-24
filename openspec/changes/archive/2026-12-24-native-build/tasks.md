# Tasks

## 1. Compilatore

- [x] 1.1 `--build` in `tabOpzioni` (l'uso si genera da li'); comprende `--native`; errore con standard input e `--repl`
- [x] 1.2 Cartella degli header: `argv[0]`, poi `PATH`
- [x] 1.3 Il comando: sorgenti, `CXX`, `CPL2_CXXFLAGS`, protezione dei percorsi per `sh` e `cmd.exe`
- [x] 1.4 `x.cpp` solo con func scritte a mano; errore se manca
- [x] 1.5 Temporaneo, `rename`, pulizia quando fallisce; codice di uscita

## 2. Test (`native_test.sh`)

- [x] 2.1 `docs/native`: `numeri` (solo `native auto`) e `testo` (scritto a mano) con `--build`, stessa uscita di `uso.out`
- [x] 2.2 `x.cpp` mancante; `x.cpp` estraneo accanto a un modulo tutto `native auto`; errore nel C++; func non scritta
- [x] 2.3 Dopo un fallimento: la libreria di prima intatta, nessun temporaneo, codice di uscita 1, gli altri sorgenti compilati
- [x] 2.4 `CXX` inesistente e con piu' parole; `CPL2_CXXFLAGS`; cartella con uno spazio e un apice; `compiler` trovato con `PATH`
- [x] 2.5 Errori cpl2, corpo non traducibile, nessuna func native, standard input
- [x] 2.6 `--native` da solo non lancia il compilatore C++; `.pcd` identico con e senza `--build`
- [x] 2.7 Tutte le suite

## 3. Documentazione

- [x] 3.1 `docs/librerie native in cpl2.md`: `--build` negli esempi dove basta un comando, la sezione sul `Makefile`, Windows
- [x] 3.2 `AGENTS.md`

## 4. Windows

- [ ] 4.1 Prova a mano con MinGW-w64: `compiler --build numeri.cpl`, cartella con spazi, `.dll` in uso
