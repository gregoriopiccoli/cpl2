# Esempi della change librerie-native

| file | chi lo scrive |
|---|---|
| `testo.cpl`, `sistema.cpl`, `contatore.cpl` | il programmatore: firme, contratti, corpi cpl2 |
| `testo.cpp`, `sistema.cpp`, `contatore.cpp` | il programmatore: i corpi in C++ |
| `*_native.h`, `*_native.cpp` | `compiler --native` |
| `cpl2_native.h` | parte di cpl2, nella radice: l'interfaccia |
| `uso.cpl`, `uso.out` | il programma che usa i tre moduli e la sua uscita |

Da questa directory (`$CPL2` e' la cartella di cpl2):

```
$CPL2/compiler --native testo.cpl sistema.cpl contatore.cpl
$CPL2/compiler uso.cpl
for m in testo sistema contatore; do
  c++ -std=c++17 -O2 -shared -fPIC -I $CPL2 $m.cpp ${m}_native.cpp -o $m.so
done
$CPL2/interpreter uso
```

Su Windows: `g++ -std=c++17 -O2 -shared -static testo.cpp testo_native.cpp -I %CPL2% -o testo.dll`

Gli esempi sono anche in `docs/native/`, dove `native_test.sh` li compila e li esegue; qui restano con il
raccordo generato.
