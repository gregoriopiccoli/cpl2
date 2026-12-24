## 1. Tipi con struttura

- [x] 1.1 `traduci.c`: il tipo di una voce della pila e di una variabile diventa una struttura (base, elemento, `!`); C++ generato per i sorgenti di oggi invariato
- [x] 1.2 `parser.c`: firma di `native auto` con `array` e `dict`; `native` e `native ...` come oggi

## 2. Contenitori locali

- [x] 2.1 `cpl2_contenitori.h`: array e dict con riferimento contato, tipo esatto, errori con la riga
- [x] 2.2 Letterali, costruttori con tipo, marcatura e promozione
- [x] 2.3 Indici, indici multipli, chiavi, metodi, `Clone`
- [x] 2.4 `for each`, comprensioni, `all`/`exists` su una collezione
- [x] 2.5 Motivi di `cannot translate` di `esempi/errori.cpl`

## 3. Confine

- [x] 3.1 `cpl2_native.h`: versione 3, strutture della 1 e della 2 immutate
- [x] 3.2 `interpreter.cpp`: la tabella di funzioni (`noinline`, `cold` dove non servono), oggetti tenuti vivi, tipo esatto
- [x] 3.3 Array ricevuti a pagine da 16, riscrittura alla fine e prima di un errore
- [x] 3.4 Dizionari ricevuti senza copia; identita' degli oggetti; contenitori costanti
- [x] 3.5 `test/native_v1` e `test/native_v2` senza modifiche; nuovo `test/native_v3`

## 4. Test

- [x] 4.1 Esempi in `docs/native/`, con e senza libreria; `errori.cpl`
- [x] 4.2 Fixture di `runtest` e di `verify_test.sh`: alias, matrici, errori a meta', costanti, `nil`
- [x] 4.3 `contenitori_casuali.py`: contenitori, alias, stampa finale; almeno 100 semi uguali
- [x] 4.4 ASan e UBSan su compilatore, interprete e una libreria generata
- [x] 4.5 Tempi della tabella del design rifatti sul C++ generato; callgrind e tempo a orologio di `fib` e del ciclo di metodi invariati

## 5. Documenti

- [x] 5.1 `docs/librerie native in cpl2.md`: sezioni 3, 15 e 16, tempi, che cosa conviene
- [x] 5.2 `docs/moduli in cpl2.md`, `AGENTS.md`
