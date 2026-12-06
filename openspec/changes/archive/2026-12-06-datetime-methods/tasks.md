## 1. Infrastruttura

- [x] 1.1 Macro dei built-in: `P_NOTDATETIME`, `P_NOTCLOCKTIME`, `P_CLOCKTIME`, `BI_RIT_datetime`, `BI_RIT_clocktime`, `BI_SELF_datetime`, `BI_SELF_clocktime`
- [x] 1.2 `datetimeObj`/`clocktimeObj`: `load` (metodo legato) e `store` (errore), come `dateObj`
- [x] 1.3 Aiutanti: scomposizione di un datetime (giorni e ms del giorno), costruzione con il controllo 0000-9999, differenza con il controllo dell'int

## 2. Metodi

- [x] 2.1 `NATIVE_METHODS(datetime)`: parti, `Date`, `Time`, `Add*`, `DaysTo`, `SecondsTo`, `MillisecondsTo`
- [x] 2.2 `NATIVE_METHODS(clocktime)`: parti, `Add*` con il giro, `SecondsTo`, `MillisecondsTo`
- [x] 2.3 `formattaData` generale (token dell'ora con flag), `Format` dei due tipi; `date.Format` invariato
- [x] 2.4 `date.WithTime(clocktime t)`
- [x] 2.5 Built-in `MakeDateTime` e `MakeClockTime`

## 3. Verifica

- [x] 3.1 `test/datetime_methods.cpl` + `.out`: tutti i metodi, gli scenari, i letterali come riceventi, le firme stampate
- [x] 3.2 Confronto con Python `datetime` su date e ore casuali (parti, `Add*`, differenze)
- [x] 3.3 `test/datetime_methods_err.cpl` (sola compilazione): metodo sconosciuto, assegnazione, fuori intervallo, overflow dell'int, argomenti nil/sbagliati, `Make*` non validi; verifica a mano riga per riga
- [x] 3.4 `make && ./runtest`: tutti i test passano

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: metodi di datetime e clocktime, `WithTime`, `MakeDateTime`/`MakeClockTime`, token dell'ora di `Format`
