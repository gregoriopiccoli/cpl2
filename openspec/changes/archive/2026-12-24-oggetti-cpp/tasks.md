## 1. Le tre forme

- [x] 1.1 `cpl2.gram`: `class ... native auto`, `module native auto`; lemon senza conflitti
- [x] 1.2 `parser.c`: il segno vale per ogni corpo contenuto, anche separato; esclusi `abstract`, `native` a mano, leggi
- [x] 1.3 `native auto` su metodi e generici; firma con ogni tipo, `@` e variadici
- [x] 1.4 Errori: `module native auto` non all'inizio o nella sessione interattiva; niente `cannot translate`

## 2. Interfaccia

- [x] 2.1 `cpl2_native.h`: versione 4 con la tabella degli oggetti; strutture 1-3 immutate
- [x] 2.2 `interpreter.cpp`: la tabella (fuori linea), `passo` con salti ed errori, tabella da istruzione a `pc`
- [x] 2.3 Collegamento dei metodi e dei generici per nome (`lista.totale`)

## 3. Corpo misto

- [x] 3.1 `traduci.c`: scelta del modo per func; C++ dei corpi di oggi invariato byte per byte
- [x] 3.2 Effetto sulla pila di ogni pcode; valori semplici in C++, oggetti sulla pila o nel frame
- [x] 3.3 Salti, cicli, `for each`, comprensioni, `switch type`
- [x] 3.4 `try`/`catch`/`finally` e `raise`
- [x] 3.5 Contratti, `old`, `begin`, metodi dentro un `with`
- [x] 3.6 Impronta con tipi degli attributi e metodi usati
- [x] 3.7 La nota sulle func eseguite in gran parte dall'interprete

## 4. Velocita' sulle classi

- [x] 4.1 Attributi letti e scritti direttamente
- [x] 4.2 Corpi senza frame e chiamate dirette a func e proc del modulo
- [x] 4.3 Chiamate dirette ai metodi, con il controllo sulla classe

## 5. verify

- [x] 5.1 Stessi esiti con e senza il segno, su metodi, classi e moduli; fixture in `test/verifica`

## 6. Test

- [x] 6.1 Gli esempi di `esempi/` in `docs/native/`, con e senza libreria
- [x] 6.2 Fixture: ridefinizioni, basi di altri moduli, attributi costanti, guardati e con invarianti, `@v`, generici
- [x] 6.3 Ogni fixture di `test/` eseguita anche con `module native auto` aggiunto in testa: stessa uscita
- [x] 6.4 Programmi casuali con classi, attributi, metodi ridefiniti ed errori; almeno 100 semi uguali
- [x] 6.5 GC a ogni allocazione, ASan e UBSan
- [x] 6.6 `test/native_v4`; `v1`, `v2`, `v3` senza modifiche
- [x] 6.7 Misure del design rifatte sul C++ generato; callgrind e tempo di `fib` e del ciclo di metodi invariati

## 7. Documenti

- [x] 7.1 Guida alle librerie native: le tre forme, che cosa e' veloce e che cosa no, la nota, i controlli di tipo
- [x] 7.2 `docs/classi in cpl2.md`, `docs/moduli in cpl2.md`, `docs/cpl2 per LLM.md`, `AGENTS.md`

## 8. Windows

- [ ] 8.1 Prova a mano con MinGW-w64
