## MODIFIED Requirements

### Requirement: Un built-in controlla numero e tipo degli argomenti

Un built-in SHALL rifiutare a runtime, senza eseguire il corpo, una chiamata con più parametri
del massimo o con un argomento, anche assente e quindi `nil`, che non sia compatibile con il
tipo dichiarato nella firma. Il controllo SHALL valere anche senza `--typecheck`/`-c` e SHALL
essere stretto: nessuna conversione tra `int`, `bool`, `str` o `nil`. Il messaggio SHALL essere
quello delle func pcode preceduto dal nome del built-in.

#### Scenario: parametro obbligatorio mancante
- **WHEN** il programma esegue `At("a")`
- **THEN** l'esecuzione fallisce con `At: source: il valore nil non e' compatibile con il tipo str!`

#### Scenario: troppi parametri
- **WHEN** il programma esegue `At("a", "casa", 1, 2)`
- **THEN** l'esecuzione fallisce con `too many parameters calling At`

#### Scenario: argomento di tipo sbagliato
- **WHEN** il programma esegue `At(1, "casa")`
- **THEN** l'esecuzione fallisce con `At: find: il valore 1 non e' compatibile con il tipo str!`

#### Scenario: parametro opzionale di tipo sbagliato
- **WHEN** il programma esegue `At("a", "casa", true)`
- **THEN** l'esecuzione fallisce con `At: occurrence: il valore true non e' compatibile con il tipo int!`

#### Scenario: controllo attivo anche senza --typecheck
- **WHEN** il programma eseguito senza `--typecheck`/`-c` esegue `At(1, "casa")`
- **THEN** l'esecuzione fallisce con `At: find: il valore 1 non e' compatibile con il tipo str!`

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
- **THEN** l'esecuzione fallisce con `At: occurrence: il valore nil non e' compatibile con il tipo int!`

#### Scenario: parametro senza default assente
- **WHEN** il programma eseguito con `--typecheck`/`-c` esegue `? typecheck()`
- **THEN** stampa `true`: `on` vale `nil` e il flag non cambia

### Requirement: L'obbligatorietà di un parametro si dichiara col tipo not

Un parametro di un built-in SHALL essere obbligatorio solo quando il suo tipo è `T!` (che rifiuta `nil`): assente
e senza default vale `nil`, che il tipo `T!` rifiuta con l'errore di tipo. Non SHALL esistere
un errore separato di parametro mancante.

#### Scenario: parametro not mancante
- **WHEN** il programma esegue `At("a")`
- **THEN** l'esecuzione fallisce con `At: source: il valore nil non e' compatibile con il tipo str!`

#### Scenario: tutti i parametri mancanti
- **WHEN** il programma esegue `At()`
- **THEN** l'esecuzione fallisce con `At: find: il valore nil non e' compatibile con il tipo str!`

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
- **THEN** l'esecuzione fallisce con `At: find: il valore 1 non e' compatibile con il tipo str!`

### Requirement: MakeDate costruisce una data dalle parti

`MakeDate(int! year, int! month, int! day)` SHALL restituire la data con quell'anno,
mese e giorno. Una combinazione che non è una data valida del calendario gregoriano, o un anno
fuori da 0000–9999, SHALL far fallire l'esecuzione con
`MakeDate: data non valida: <anno>-<mese>-<giorno>`.

#### Scenario: data valida
- **WHEN** il programma esegue `? MakeDate(2026, 10, 11)`
- **THEN** stampa `2026-10-11`

#### Scenario: parti calcolate
- **WHEN** il programma esegue `var int m := 2` e `? MakeDate(2024, m, 29).DayOfWeek()`
- **THEN** stampa `4`

#### Scenario: data non valida
- **WHEN** il programma esegue `? MakeDate(2026, 2, 30)`
- **THEN** l'esecuzione fallisce con `MakeDate: data non valida: 2026-2-30`

#### Scenario: firma
- **WHEN** il programma esegue `? MakeDate`
- **THEN** stampa `<func date builtin.MakeDate(int! year, int! month, int! day) -- built-in>`
