## Why

Le firme dei built-in e dei moduli nativi (`math`, `file`, `time`, i metodi di `str`, `array`, ...) sono
scritte solo nelle macro C++: per sapere che cosa fa `Substr`, quali valori accetta e che cosa restituisce
bisogna cercare nei manuali o nel codice. Un modulo scritto in cpl2 si legge invece dalle sue firme. Serve
un sorgente `.cpl` per ogni modulo interno, che lo descriva nella stessa sintassi del linguaggio e che non
si possa scambiare per un modulo vero.

## What Changes

- **`builtin module <nome>`** come prima istruzione dichiara che il sorgente *descrive* un modulo interno
  all'interprete: `builtin module math`, e `builtin module builtin` per le funzioni sempre visibili e i
  metodi dei tipi. Il compilatore controlla il sorgente ma non scrive nessun `.pcd`.
- **`native`** in fondo alla firma, dopo la freccia dei contratti, sta al posto del corpo: il codice e' in
  C++. Vale per func, proc, metodi e costanti (`const float Pi native`).
- In questi sorgenti `class str`, `class array`, ... dichiarano i metodi di un tipo del linguaggio.
- Un sorgente normale che si chiama come un modulo interno riceve una nota: `import` non lo leggera' mai
  (oggi un `math.cpl` dell'utente e' ignorato in silenzio).
- Quattro file in `nativi/`: `builtin.cpl`, `file.cpl`, `math.cpl`, `time.cpl`. Dopo ogni firma un commento
  dice che cosa fa, i valori dei parametri, il valore di ritorno, con esempi ed errori.
- Un controllo confronta ogni firma con quella vera ed esegue ogni esempio.
- `module` e `native` diventano parole riservate. Nessun sorgente del progetto le usa come nomi.

## Capabilities

### New Capabilities

- `builtin-descriptions`: i sorgenti che descrivono i moduli interni, l'intestazione `builtin module`,
  `native` al posto del corpo e il controllo delle descrizioni contro l'interprete.

### Modified Capabilities

Nessuna: `import` dei moduli nativi, i built-in e il p-code non cambiano.

## Impact

- `cpl2.gram` (+ `cpl2.c`/`cpl2.h` rigenerati), `parser.c`. Nessun pcode nuovo, nessun cambio di
  `PCODE_VERSIONE`: i `.pcd` esistenti e quelli dei sorgenti normali restano identici.
- `interpreter.cpp`, `verify.cpp`: nessuna modifica.
- Nuovi: `nativi/*.cpl` (gia' scritti con questa proposta), `nativi_test.sh`, fixture in `test/`.
- Documentazione: `docs/moduli in cpl2.md`, `AGENTS.md`.
