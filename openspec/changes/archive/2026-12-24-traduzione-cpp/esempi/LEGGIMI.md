# Esempi della traduzione in C++

| file | che cos'è |
|---|---|
| `numeri.cpl` | sei func con `native auto`: ricorsione, cicli, `switch`, `raise`, stringhe |
| `uso.cpl`, `uso.out` | un programma che le usa e la sua uscita, uguale con e senza libreria |
| `errori.cpl` | corpi che non si traducono, con i messaggi |
| `prototipo.py` | il prototipo scritto prima della proposta: traduceva il listato di `asm` |

```sh
compiler --native numeri.cpl
c++ -std=c++17 -O2 -shared -fPIC -I <cpl2> numeri_native.cpp -o numeri.so
compiler uso.cpl
interpreter uso
```

Non c'è un `numeri.cpp`: tutto il C++ è generato. Gli stessi file, provati da `native_test.sh`, sono in
`docs/native/` (`numeri.cpl`, `uso_numeri.cpl`).
