# Spec Delta

## MODIFIED Requirements

### Requirement: Un built-in controlla numero e tipo degli argomenti

Un built-in SHALL rifiutare a runtime, senza eseguire il corpo, una chiamata con più parametri
del massimo o con un argomento, anche assente e quindi `nil`, che non sia compatibile con il
tipo dichiarato nella firma. Il controllo SHALL valere anche senza `--typecheck`/`-c` e SHALL
essere stretto: nessuna conversione tra `int`, `bool`, `str` o `nil`. Il messaggio SHALL essere
quello delle func pcode preceduto dal nome del built-in.

#### Scenario: parametro obbligatorio mancante
- **WHEN** il programma esegue `At("a")`
- **THEN** l'esecuzione fallisce con `At: source: value nil is not compatible with type str!`

#### Scenario: troppi parametri
- **WHEN** il programma esegue `At("a", "casa", 1, 2)`
- **THEN** l'esecuzione fallisce con `too many parameters calling At`

#### Scenario: argomento di tipo sbagliato
- **WHEN** il programma esegue `At(1, "casa")`
- **THEN** l'esecuzione fallisce con `At: find: value 1 is not compatible with type str!`

#### Scenario: parametro opzionale di tipo sbagliato
- **WHEN** il programma esegue `At("a", "casa", true)`
- **THEN** l'esecuzione fallisce con `At: occurrence: value true is not compatible with type int!`

#### Scenario: controllo attivo anche senza --typecheck
- **WHEN** il programma eseguito senza `--typecheck`/`-c` esegue `At(1, "casa")`
- **THEN** l'esecuzione fallisce con `At: find: value 1 is not compatible with type str!`

### Requirement: At e RAt rifiutano find vuota e occorrenza non positiva

`At` e `RAt` SHALL fallire con un errore runtime quando `find` è la stringa vuota o quando
`occurrence` è minore di `1`, e con `<nome>: invalid UTF-8 string` quando `find` o `source`
non sono UTF-8 valido.

#### Scenario: find vuota
- **WHEN** il programma esegue `At("","casa")`
- **THEN** l'esecuzione fallisce con `At: find cannot be empty`

#### Scenario: occorrenza zero
- **WHEN** il programma esegue `At("a","casa",0)`
- **THEN** l'esecuzione fallisce con `At: occurrence must be >= 1`

#### Scenario: occorrenza negativa
- **WHEN** il programma esegue `RAt("a","casa",-1)`
- **THEN** l'esecuzione fallisce con `RAt: occurrence must be >= 1`

#### Scenario: UTF-8 non valido
- **WHEN** `source` contiene un byte che non forma un carattere UTF-8 valido e il programma esegue `At("a", source)`
- **THEN** l'esecuzione fallisce con `At: invalid UTF-8 string`

### Requirement: Un parametro non passato vale il suo default o nil

Un parametro di un built-in che la chiamata non passa, né per posizione né per nome, SHALL
valere il default dichiarato nella firma del built-in, oppure `nil` se non ne ha uno, come i
parametri delle func pcode. Un `nil` passato esplicitamente SHALL essere un valore, non
un'assenza: non prende il default.

#### Scenario: opzionale assente prende il default
- **WHEN** il programma esegue `? At("a","casa")`
- **THEN** stampa `1`, come con `occurrence` uguale a `1`

#### Scenario: nil esplicito su un parametro con default not
- **WHEN** il programma esegue `At("a","casa",nil)`
- **THEN** l'esecuzione fallisce con `At: occurrence: value nil is not compatible with type int!`

#### Scenario: parametro senza default assente
- **WHEN** il programma eseguito con `--typecheck`/`-c` esegue `? typecheck()`
- **THEN** stampa `true`: `on` vale `nil` e il flag non cambia

### Requirement: L'obbligatorietà di un parametro si dichiara col tipo not

Un parametro di un built-in SHALL essere obbligatorio solo quando il suo tipo è `T!` (che rifiuta `nil`): assente
e senza default vale `nil`, che il tipo `T!` rifiuta con l'errore di tipo. Non SHALL esistere
un errore separato di parametro mancante.

#### Scenario: parametro not mancante
- **WHEN** il programma esegue `At("a")`
- **THEN** l'esecuzione fallisce con `At: source: value nil is not compatible with type str!`

#### Scenario: tutti i parametri mancanti
- **WHEN** il programma esegue `At()`
- **THEN** l'esecuzione fallisce con `At: find: value nil is not compatible with type str!`

### Requirement: La stampa di un built-in mostra la sua firma

Il valore di un built-in stampato con `?` SHALL mostrare la firma nella forma delle func pcode,
qualificata col modulo:
`<func <tipo ritorno> <modulo>.<nome>(<tipo> <parametro>[:=<default>], ...) -- built-in>`, con i
tipi scritti come li stampa una func pcode e il default scritto come letterale cpl2. Il modulo
dei built-in sempre presenti si stampa `builtin`; è solo il nome stampato, non un riferimento
utilizzabile nel sorgente.

#### Scenario: firma con parametri obbligatori e un default
- **WHEN** il programma esegue `? At`
- **THEN** stampa `<func int builtin.At(str! find, str! source, int! occurrence:=1) -- built-in>`

#### Scenario: firma di RAt
- **WHEN** il programma esegue `? RAt`
- **THEN** stampa `<func int builtin.RAt(str! find, str! source, int! occurrence:=1) -- built-in>`

#### Scenario: firma con un parametro che accetta nil
- **WHEN** il programma esegue `? typecheck`
- **THEN** stampa `<func bool builtin.typecheck(bool on) -- built-in>`

#### Scenario: firma di un built-in di un modulo nativo
- **WHEN** il programma esegue `import time` e poi `? time.Milliseconds`
- **THEN** stampa `<func int time.Milliseconds() -- built-in>`

#### Scenario: i messaggi d'errore usano il nome semplice
- **WHEN** il programma esegue `At(1, "casa")`
- **THEN** l'esecuzione fallisce con `At: find: value 1 is not compatible with type str!`

### Requirement: MakeDate costruisce una data dalle parti

`MakeDate(int! year, int! month, int! day)` SHALL restituire la data con quell'anno,
mese e giorno. Una combinazione che non è una data valida del calendario gregoriano, o un anno
fuori da 0000–9999, SHALL far fallire l'esecuzione con
`MakeDate: invalid date: <anno>-<mese>-<giorno>`.

#### Scenario: data valida
- **WHEN** il programma esegue `? MakeDate(2026, 10, 11)`
- **THEN** stampa `2026-10-11`

#### Scenario: parti calcolate
- **WHEN** il programma esegue `var int m := 2` e `? MakeDate(2024, m, 29).DayOfWeek()`
- **THEN** stampa `4`

#### Scenario: data non valida
- **WHEN** il programma esegue `? MakeDate(2026, 2, 30)`
- **THEN** l'esecuzione fallisce con `MakeDate: invalid date: 2026-2-30`

#### Scenario: firma
- **WHEN** il programma esegue `? MakeDate`
- **THEN** stampa `<func date builtin.MakeDate(int! year, int! month, int! day) -- built-in>`

### Requirement: MakeDateTime e MakeClockTime costruiscono dalle parti

`MakeDateTime(year, month, day, hour:=0, minute:=0, second:=0, millisecond:=0)` SHALL dare un
`datetime` e `MakeClockTime(hour, minute:=0, second:=0, millisecond:=0)` un `clocktime`, con i
limiti dei letterali (anni 0000-9999, ore 0-23, minuti e secondi 0-59, millisecondi 0-999).
Parti non valide SHALL dare `MakeDateTime: invalid date and time: <parti>` o
`MakeClockTime: invalid time: <parti>`, con i numeri come dati.

#### Scenario: costruzione
- **WHEN** il programma esegue `? MakeDateTime(2026, 10, 11, 9, 5)` e `? MakeClockTime(23, 59, 59, 999)`
- **THEN** stampa `2026-10-11 09:05:00` e `23:59:59.999`

#### Scenario: parti non valide
- **WHEN** il programma esegue `? MakeClockTime(24)`
- **THEN** l'esecuzione fallisce con `MakeClockTime: invalid time: 24:0:0.0`
