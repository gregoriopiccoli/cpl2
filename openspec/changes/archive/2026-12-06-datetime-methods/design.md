## Context

`datetimeObj` tiene `long long ms` dal 1970-01-01, `clocktimeObj` `int ms` dalla mezzanotte.
`giorniDaCivile`/`civileDaGiorni` sono in `basetypes.cpp`; i metodi di `date`
(`NATIVE_METHODS(date)`) usano `giorniDi`, `giorniDelMese`, `aggiungiMesi`, `nuovaData`,
`giornoSettimanaIso`, `formattaData`. `int` di cpl2 e' a 32 bit. `ref ::= DATE_CONST DOT ID`
passa da `emitDateConst`, quindi `#10:00#.Hour()` funziona gia' a livello di grammatica.

## Decisions

- **Scomposizione unica.** Un aiutante divide un `datetime` in giorni (divisione verso il basso)
  e millisecondi del giorno; le parti di calendario riusano le funzioni di `date` sul giorno, le
  parti dell'ora la divisione dei millisecondi. `Date()` e `Time()` sono le due meta'.
- **Aritmetica.** `AddDays/AddMonths/AddYears` lavorano sulla data e rimettono la stessa ora
  (`aggiungiMesi` gia' porta il giorno all'ultimo del mese). `AddHours`... sommano millisecondi in
  `long long` (l'argomento `int` per 3 600 000 non trabocca). Ogni `datetime` prodotto passa da
  un controllo 0000-9999 (`<nome>: data fuori dall'intervallo 0000-9999`).
- **clocktime gira.** Somma modulo 86 400 000 con il resto non negativo: `#23:00#.AddHours(2)` e'
  `01:00`, `#00:30#.AddHours(-1)` e' `23:30`.
- **Differenze.** `(altro - questo)` in millisecondi `long long`, divisione troncata verso zero
  (giorni, secondi); se il risultato non sta in `int` l'errore `<nome>: risultato fuori
  dall'intervallo di int`. Per `datetime`, `DaysTo` conta i giorni interi trascorsi (non i
  cambi di data: per quelli `dt.Date().DaysTo(...)`). Per `clocktime` le differenze stanno
  sempre in un `int` (al massimo 86 399 999).
- **Format.** `formattaData` diventa generale: riceve anno, mese, giorno, giorno ISO e
  millisecondi del giorno, piu' un flag che dice se i token dell'ora sono attivi. Per `date` il
  flag e' spento e `HH`/`mm`/`ss` restano testo copiato (nessun cambiamento di
  comportamento); per `clocktime` i token della data sono spenti. Il token piu' lungo vince:
  `HH` prima di `H`, `mm` prima di `m`, `SSS` (millisecondi, tre cifre). `M` maiuscola resta il
  mese, `m` minuscola il minuto, come in Moment.js. Default senza millisecondi: un pattern non
  puo' renderli condizionali e la forma fissa serve a log e file.
- **Built-in.** Le macro guadagnano `P_NOTDATETIME`, `P_NOTCLOCKTIME`, `P_CLOCKTIME`
  (`WithTime` accetta `nil`), `BI_RIT_datetime`, `BI_RIT_clocktime`, `BI_SELF_datetime`,
  `BI_SELF_clocktime`. `MakeDateTime`/`MakeClockTime` validano come i letterali
  (`MakeClockTime: ora non valida: 24:0:0`, `MakeDateTime: data e ora non valida: ...`, i
  numeri come dati) e restano negli anni 0000-9999.
- **load/store.** `datetimeObj`/`clocktimeObj` ridefiniscono `load` (metodo legato,
  `<tipo>: method 'X' not found`) e `store` (`<tipo>: i metodi non si assegnano`), come `dateObj`.

## Risks / Trade-offs

- [`DaysTo` di datetime diverso da quello di date] -> documentato; `Date().DaysTo` da' i giorni
  di calendario.
- [Il giro di clocktime nasconde il cambio di giorno] -> scelto: per saperlo si usa `datetime`.
