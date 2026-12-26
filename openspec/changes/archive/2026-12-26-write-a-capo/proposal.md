## Why
Nel vecchio cpl `Write` va a capo, e con il secondo parametro a `false` no. In cpl2 `Write` di `File` e di `Socket` non andava mai a capo: un sorgente portato da li' scriveva tutto su una riga sola, senza nessun errore.

## What Changes
- **BREAKING** (solo per i sorgenti ricompilati): `Write(text := "", newline := true)` di `file.File`, `file.MemFile` e `socket.Socket` va a capo; `Write(text, false)` scrive il testo com'e'.
- `file.Pipe.Write` andava gia' a capo: il suo secondo parametro ora si chiama `newline` (era `line`).
- Versione del p-code `0.0.4`: un `.pcd` di prima tiene il `Write` di allora, senza ricompilare.

## Impact
- Spec: `file-module`, `socket-module`, `pcode-format`.
- Codice: `pcodes.h`, `pcodeinterp.h`, `interpreter.cpp`, `verify.cpp`; descrizioni in `nativi/`, manuali, test.
