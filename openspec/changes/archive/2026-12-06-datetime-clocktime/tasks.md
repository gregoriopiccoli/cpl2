## 1. Compilatore

- [x] 1.1 `parser.c`: `oraLetterale` (le sei forme, canonica `HHMMSSmmm`, limiti 00-23/00-59/000-999)
- [x] 1.2 `emitDateConst` classifica data / ora / data+ora (separatore spazio o `T`), emette `DATE_CONST`/`TIME_CONST`/`DATETIME_CONST` e i messaggi `data non valida`, `ora non valida`, `data e ora non valida`
- [x] 1.3 Verifica con `./asm` di tutte le forme di `datetime.cpl` e degli scenari

## 2. Interprete

- [x] 2.1 `basetypes.h`: `clocktimeObj` (ms del giorno) e `datetimeObj` (ms dal 1970), confronti e `getBaseType`
- [x] 2.2 `interpreter.cpp`: `datetimeType`/`clocktimeType` e i singleton (rilasciati in `releaseSysObjs`), `print` dei valori
- [x] 2.3 `makePCode`: `TIME_CONST`, `DATETIME_CONST` (validazione al caricamento, oggetto condiviso), `TIME_TYPE`, `DATETIME_TYPE`
- [x] 2.4 Confronti misti `date`/`datetime` in `dateObj` e `datetimeObj`; messaggi d'errore per gli altri tipi
- [x] 2.5 `tipoCompatibile` e `tipoIs`: rami per i due tipi; nessun ramo in `adattaTipo`

## 3. Fixture

- [x] 3.1 `test/datetime.cpl` + `.out`: le forme di `datetime.cpl`, `T`, senza secondi, millisecondi, stampa, confronti anche misti, `is`, stampa dei tipi
- [x] 3.2 `test/datetime_err.cpl` (sola compilazione) con i confronti errati e il check di tipo, verificati a mano riga per riga; letterali non validi verificati a mano col compilatore
- [x] 3.3 `make && ./runtest`: tutti i test passano

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: letterali e tipi `datetime`/`clocktime`; togliere i due tipi e le costanti dall'elenco dei costrutti non implementati
