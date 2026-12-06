## Context

Il lexer legge gia' `#...#` come un solo token `TOK_DATE_CONST`, spazi compresi
(`#1961-05-16 10:23:15#` arriva intero). La grammatica ha `btype ::= TIME | DATETIME` (che
emettono `TIME_TYPE`/`DATETIME_TYPE`), `fact ::= DATE_CONST` e `ref ::= DATE_CONST DOT ID`,
entrambi attraverso `emitDateConst`. I p-code 28, 29, 50, 51 sono definiti ma assenti da
`makePCode`. `date` e' il modello: `dateObj` (anno, mese, giorno), `theDateType`, i rami in
`tipoCompatibile`/`tipoIs`/`tipoAdattabile`, `giorniDaCivile`.

## Goals / Non-Goals

**Goals:** letterali, valori, stampa, confronti, tipi (`--typecheck`, `is`).

**Non-Goals:** metodi, formattazione, ora corrente, costruttori, fusi orari, promozione
`date` -> `datetime`, secondi intercalari.

## Decisions

- **Riconoscimento per parti nel compilatore.** `emitDateConst` diventa il punto unico che
  classifica il corpo del letterale: se contiene uno spazio o una `T` in posizione 8 o 10 (dopo
  una data compatta o con separatori) e' data + ora; altrimenti una data (8 o 10 caratteri) o
  un'ora (le altre lunghezze). Le due parti si validano con funzioni separate (`dateLetterale`
  esistente, `oraLetterale` nuova), quindi le forme si combinano liberamente
  (`#19610516T10:23#`). Lunghezze dell'ora: 4 (`HHMM`), 5 (`HH:MM`), 6 (`HHMMSS`), 8
  (`HH:MM:SS`), 10 (`HHMMSS.mmm`), 12 (`HH:MM:SS.mmm`); nessuna coincide con una data (8 cifre o
  10 caratteri con separatore in posizione 4), perche' 8 = `HH:MM:SS` ha `:` in posizione 2 e
  10 = `HHMMSS.mmm` ha `.` in posizione 6. Il messaggio d'errore dipende dalla forma
  riconosciuta: `ora non valida`, `data e ora non valida`, altrimenti il `data non valida` di
  oggi.
- **Forma canonica a larghezza fissa** nel `.pcd`: 9 e 17 cifre, secondi e millisecondi
  mancanti a zero. Il caricamento valida di nuovo (un `.pcd` scritto a mano sbagliato fallisce
  a runtime, come `DATE_CONST`).
- **Rappresentazione in millisecondi.** `clocktimeObj::ms` (`int`, 0..86 399 999);
  `datetimeObj::ms` (`long long`, millisecondi dal 1970-01-01, giorni da `giorniDaCivile`, anni
  0000-9999 anche negativi rispetto al 1970). Confronti e i futuri metodi (`AddSeconds`,
  differenze) sono aritmetica intera; anno, mese, giorno per la stampa da `civileDaGiorni`.
- **Stampa:** `YYYY-MM-DD HH:MM:SS` e `HH:MM:SS`, sempre con i secondi, `.mmm` solo se non zero;
  lo spazio come separatore anche se il letterale usava `T`.
- **Confronti misti date/datetime.** `dateObj` e `datetimeObj` convertono l'altro operando in
  millisecondi (`giorniDaCivile(data)*86 400 000`) quando e' l'altro dei due tipi; il resto
  resta errore (`date <op> with a non date`, `datetime <op> with a non datetime`, `clocktime
  <op> with a non clocktime`). Nessun cambiamento ai confronti fra due date.
- **Tipi.** `datetimeType`/`clocktimeType` come `dateType`, singleton `theDateTimeType`/
  `theClockTimeType` rilasciati in `releaseSysObjs`; un ramo in `tipoCompatibile` e uno in
  `tipoIs` (solo valori del tipo; `nil` salvo `T!`). Nessun ramo in `adattaTipo`: niente
  promozione.

## Risks / Trade-offs

- [Le regole del letterale crescono in `parser.c`] -> due funzioni piccole per parte e una
  tabella delle lunghezze; scenari per ogni forma.
- [`T` e spazio nello stesso token: un `#` mancante ingoia il resto della riga] -> gia' cosi'
  oggi per le date; il letterale non riconosciuto e' un errore di compilazione.
