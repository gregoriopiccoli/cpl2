# builtin-functions Specification

## Purpose

Definisce come un built-in riceve e valida i propri argomenti, come restituisce il risultato, e
quali built-in sempre presenti l'interprete fornisce: la ricerca sulle stringhe (`At`, `RAt`),
i codici dei caratteri (`Asc`, `Chr`), il testo di un valore (`Str`), la costruzione di date e ore (`MakeDate`, `MakeDateTime`,
`MakeClockTime`) e `typecheck`.

## Requirements

### Requirement: I built-in accettano parametri posizionali e per nome

Un built-in SHALL dichiarare i nomi dei propri parametri e SHALL accettare i valori sia per
posizione sia per nome, con le regole di abbinamento della specifica `named-parameters`: un
valore senza nome va al primo parametro libero da sinistra, un nome va al parametro con quel
nome. Un nome sconosciuto e un parametro passato due volte SHALL essere errori runtime che
nominano il built-in.

#### Scenario: parametri posizionali
- **WHEN** il programma esegue `? At("a","casa")`
- **THEN** stampa `1`

#### Scenario: tutti i parametri per nome
- **WHEN** il programma esegue `? At(source:="casa", find:="a")`
- **THEN** stampa `1`

#### Scenario: posizionale e per nome mescolati
- **WHEN** il programma esegue `? At("a", source:="casa", occurrence:=2)`
- **THEN** stampa `3`

#### Scenario: nome sconosciuto
- **WHEN** il programma esegue `At(x:="a", source:="casa")`
- **THEN** l'esecuzione fallisce con `parameter 'x' not found calling At`

#### Scenario: parametro passato due volte
- **WHEN** il programma esegue `At("a", find:="b", source:="casa")`
- **THEN** l'esecuzione fallisce con `parameter 'find' passed twice calling At`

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

### Requirement: Il risultato di un built-in sostituisce la chiamata

Il valore restituito da un built-in SHALL sostituire il built-in e i suoi argomenti sullo stack,
lasciando un solo valore, cosicché l'espressione che conteneva la chiamata prosegua con quel
valore e le istruzioni successive trovino lo stack nello stato di prima.

#### Scenario: chiamata dentro un'espressione
- **WHEN** il programma esegue `? At("a","casa")+1`
- **THEN** stampa `2`

#### Scenario: due chiamate in sequenza
- **WHEN** il programma esegue `? At("a","casa")` seguito da `? RAt("a","casa")`
- **THEN** stampa `1` e poi `3`

#### Scenario: chiamata dopo un'altra chiamata nello stesso programma
- **WHEN** il programma esegue `? At("a","casa",2)` seguito da `? At("a","casa")`
- **THEN** stampa `3` e poi `1`

### Requirement: At restituisce la posizione dell'occorrenza

`At(find, source, occurrence:=1)` SHALL restituire l'indice 0-based, in caratteri UTF-8,
dell'inizio della `occurrence`-esima presenza di `find` in `source`, contando anche le
occorrenze sovrapposte, e `-1` se non esiste. `occurrence` vale `1` quando è assente.

#### Scenario: prima occorrenza
- **WHEN** il programma esegue `? At("a","casa")`
- **THEN** stampa `1`

#### Scenario: seconda occorrenza
- **WHEN** il programma esegue `? At("a","casa",2)`
- **THEN** stampa `3`

#### Scenario: occorrenza oltre la fine
- **WHEN** il programma esegue `? At("a","casa",3)`
- **THEN** stampa `-1`

#### Scenario: occorrenze sovrapposte
- **WHEN** il programma esegue `? At("aa","aaaa",2)`
- **THEN** stampa `1`

#### Scenario: stringa vuota
- **WHEN** il programma esegue `? At("a","")`
- **THEN** stampa `-1`

#### Scenario: nessuna occorrenza
- **WHEN** il programma esegue `? At("z","casa")`
- **THEN** stampa `-1`

#### Scenario: indice in caratteri
- **WHEN** il programma esegue `? At("a","città casa")`
- **THEN** stampa `7`, non l'indice in byte `8`

### Requirement: RAt restituisce l'occorrenza cercando dalla fine

`RAt(find, source, occurrence:=1)` SHALL restituire l'indice 0-based, in caratteri UTF-8,
dell'inizio della `occurrence`-esima presenza di `find` in `source`, cercando da destra e contando anche le
occorrenze sovrapposte, e `-1` se non esiste. `occurrence` vale `1` quando è assente.

#### Scenario: ultima occorrenza
- **WHEN** il programma esegue `? RAt("a","casa")`
- **THEN** stampa `3`

#### Scenario: penultima occorrenza
- **WHEN** il programma esegue `? RAt("a","casa",2)`
- **THEN** stampa `1`

#### Scenario: occorrenze sovrapposte
- **WHEN** il programma esegue `? RAt("aa","aaaa",2)`
- **THEN** stampa `1`

#### Scenario: stringa vuota
- **WHEN** il programma esegue `? RAt("a","")`
- **THEN** stampa `-1`

#### Scenario: nessuna occorrenza
- **WHEN** il programma esegue `? RAt("z","casa")`
- **THEN** stampa `-1`

#### Scenario: indice in caratteri
- **WHEN** il programma esegue `? RAt("a","città casa")`
- **THEN** stampa `9`, non l'indice in byte `10`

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

### Requirement: Il built-in hello non è più disponibile

L'interprete SHALL NOT fornire il built-in `hello`. Un riferimento al nome `hello` SHALL fallire
a runtime come un nome non trovato, a meno che il sorgente non dichiari un proprio `hello`.

#### Scenario: hello usato
- **WHEN** il programma esegue `? hello`
- **THEN** l'esecuzione fallisce con `hello name not found`

#### Scenario: hello dichiarato dal sorgente
- **WHEN** il programma dichiara `func str hello()` che restituisce `"mio"` ed esegue `? hello()`
- **THEN** stampa `mio`

### Requirement: I nomi dei parametri dei built-in sono in inglese

Ogni parametro dichiarato da un built-in SHALL avere un nome inglese; è il nome che si usa nelle
chiamate per nome e che compare nei messaggi d'errore. Un nome italiano non SHALL essere
accettato come alias.

#### Scenario: terzo parametro di At per nome
- **WHEN** il programma esegue `? At("a", "casa", occurrence:=2)`
- **THEN** stampa `3`

#### Scenario: terzo parametro di RAt per nome
- **WHEN** il programma esegue `? RAt("a", "casa", occurrence:=2)`
- **THEN** stampa `1`

#### Scenario: il vecchio nome italiano non esiste più
- **WHEN** il programma esegue `At("a", "casa", occorrenza:=2)`
- **THEN** l'esecuzione fallisce con `parameter 'occorrenza' not found calling At`

#### Scenario: typecheck mantiene il suo nome
- **WHEN** il programma esegue `typecheck(on:=false)` e poi `? typecheck()`
- **THEN** stampa `false`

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

### Requirement: Asc restituisce il codice del primo carattere

`Asc(text)` SHALL restituire come `int` il codice del primo carattere di `text`: il codice ASCII per
un carattere ASCII, il code point Unicode per gli altri, decodificando la stringa come UTF-8. I
caratteri dopo il primo SHALL essere ignorati. Una stringa vuota SHALL essere l'errore a runtime
`Asc: empty string`; un primo carattere che non e' UTF-8 valido SHALL essere l'errore
`Asc: invalid UTF-8 string`. `text` e' obbligatorio (`str!`).

#### Scenario: ASCII
- **WHEN** il programma esegue `? Asc("A"), " ", Asc("abc"), " ", Asc(" ")`
- **THEN** stampa `65 97 32`

#### Scenario: carattere non ASCII
- **WHEN** il programma esegue `? Asc("è"), " ", Asc("€")`
- **THEN** stampa `232 8364`

#### Scenario: stringa vuota
- **WHEN** il programma esegue `? Asc("")`
- **THEN** l'esecuzione fallisce con `Asc: empty string`

### Requirement: Chr restituisce il carattere di un codice

`Chr(code)` SHALL restituire la stringa di un solo carattere il cui codice e' `code`, codificata in
UTF-8, per ogni `code` da 0 a 1114111 escluso l'intervallo dei surrogati 55296-57343. Ogni altro
valore SHALL essere l'errore a runtime `Chr: invalid code: <code>`. `code` e' obbligatorio (`int!`).
`Asc(Chr(n))` SHALL valere `n` per ogni `n` valido, 0 compreso.

#### Scenario: ASCII
- **WHEN** il programma esegue `? Chr(65), Chr(98), "[", Chr(32), "]"`
- **THEN** stampa `Ab[ ]`

#### Scenario: a capo
- **WHEN** il programma esegue `? "uno" + Chr(10) + "due"`
- **THEN** stampa `uno` e `due` su due righe

#### Scenario: carattere non ASCII
- **WHEN** il programma esegue `? Chr(232), " ", Chr(8364).Len, " ", Asc(Chr(128512))`
- **THEN** stampa `è 1 128512`

#### Scenario: codice non valido
- **WHEN** il programma esegue `? Chr(-1)`, `? Chr(1114112)` e `? Chr(55296)`
- **THEN** ognuna fallisce con `Chr: invalid code: ` seguito dal numero

### Requirement: Str restituisce il testo di un valore

`Str(value)` SHALL restituire come `str` il testo di `value`, lo stesso che `?` stampa per quel valore. SHALL accettare
qualunque valore, `nil` compreso, il cui testo e' `nil`; il risultato SHALL NOT essere mai `nil`. Una stringa SHALL dare
se stessa.

#### Scenario: valori semplici
- **WHEN** il programma esegue `? Str(42) + "|" + Str(1.0) + "|" + Str(true) + "|" + Str("a") + "|" + Str(#2026-12-24#)`
- **THEN** stampa `42|1.0|true|a|2026-12-24`

#### Scenario: nil
- **WHEN** il programma esegue `? Str(nil) = "nil", " ", Str() = "nil"`
- **THEN** stampa `true true`

#### Scenario: contenitori
- **WHEN** il programma esegue `? Str([1, "a", [2.5, nil]]) + Str({"k": 1}) + Str(|1, "x"|)`
- **THEN** stampa `[1,a,[2.5,nil]]{k:1}|1,x|`

#### Scenario: istanza
- **WHEN** nel modulo `m` il programma esegue `? Str(C()) + "!"`, con `C` una classe
- **THEN** stampa `<instance of m.C>!`

### Requirement: Str e' pura

`Str` SHALL essere una funzione pura: SHALL poter essere chiamata nel corpo di una func `pure` e nelle condizioni e nei
messaggi dei contratti.

#### Scenario: messaggio di un contratto
- **WHEN** una `proc p(int n)` con `pre n > 0 : "n = " + Str(n)` e' chiamata con `p(-1)`
- **THEN** l'errore e' `pre: n = -1`

### Requirement: Nessuna conversione implicita in stringa

L'operatore `+` fra una `str` e un valore di un altro tipo SHALL restare un errore a runtime: la conversione si scrive
con `Str`.

#### Scenario: concatenazione
- **WHEN** il programma esegue `? "n = " + 5`
- **THEN** l'esecuzione fallisce con `str + with a non str`

### Requirement: Un nome Str del programma nasconde il built-in

Un nome `Str` dichiarato dal programma SHALL prevalere sul built-in, che SHALL restare raggiungibile con `builtin.Str`.

#### Scenario: func del modulo
- **WHEN** il modulo dichiara `func int Str(int x)` che restituisce `x * 2` ed esegue `? Str(3), " ", builtin.Str(3)`
- **THEN** stampa `6 3`

### Requirement: Un built-in puo' avere parametri per riferimento

Un parametro di un built-in dichiarato per riferimento SHALL seguire le regole di quelli delle proc: si passa con `@nome`, il tipo dichiarato della variabile SHALL essere uguale a
quello del parametro, un valore senza `@` SHALL essere l'errore `parameter '<x>' is by reference: pass @name calling <built-in>`. La firma SHALL stamparlo `<tipo>@ <nome>`.

#### Scenario: firma
- **WHEN** il programma stampa `f.QueryHeader`
- **THEN** ottiene `<func bool File.QueryHeader(str@ header, int@ major, int@ minor) -- built-in>`

#### Scenario: tipo diverso
- **WHEN** `v` e' dichiarata `float` e il programma chiama `f.QueryHeader(major := @v)`
- **THEN** l'esecuzione fallisce con `parameter 'major' is int@, @v is float calling QueryHeader`

### Requirement: IntVal, FloatVal e Val trasformano un testo in un numero
`IntVal(text, fallback)` SHALL dare un `int`, `FloatVal(text, fallback)` un `float`, `Val(text, fallback)` un `int` se il testo e' un intero e un `float` se ha il punto o l'esponente. Gli spazi all'inizio e alla fine SHALL essere ignorati e il separatore dei decimali e' sempre il punto.

#### Scenario: numeri
- **WHEN** si esegue `? IntVal(" 12 "), " ", FloatVal("12"), " ", Val("12"), " ", Val("-3.5"), " ", Val("1e3")`
- **THEN** stampa `12 12.0 12 -3.5 1000.0`

### Requirement: Un testo che non e' un numero da' fallback
Se `text` e' `nil`, non e' tutto un numero o il numero non e' rappresentabile, `IntVal`, `FloatVal` e `Val` SHALL dare `fallback`, che vale `nil` se non si passa, senza errori.

#### Scenario: testi sbagliati
- **WHEN** si esegue `? IntVal("abc"), " ", IntVal("12abc", 0), " ", IntVal("3.5"), " ", FloatVal("3,5"), " ", Val(nil, -1)`
- **THEN** stampa `nil 0 nil nil -1`

#### Scenario: oltre il massimo
- **WHEN** si esegue `? IntVal("9223372036854775807"), " ", IntVal("9223372036854775808")`
- **THEN** stampa `9223372036854775807 nil`

### Requirement: Max e Min fra piu' valori
`Max(values ...)` e `Min(values ...)` SHALL dare il maggiore e il minore dei valori passati, confrontati con `<`, com'erano. I `nil` si saltano; senza altri valori il risultato e' `nil`; fra valori uguali resta il primo.

#### Scenario: tipi diversi
- **WHEN** si esegue `? Max(3, 7, 5), " ", Min(2, 1.5), " ", Max("a", "c", "b"), " ", Max(nil, 4), " ", Max()`
- **THEN** stampa `7 1.5 c 4 nil`

#### Scenario: elementi di un array
- **WHEN** `a` vale `[4, 9, 2]` e si esegue `? Min(a!)`
- **THEN** stampa `2`

#### Scenario: valori non confrontabili
- **WHEN** si esegue `Max(1, "a")` in un `try`
- **THEN** e' l'errore del confronto fra un `int` e una stringa

### Requirement: Un built-in puo' avere un parametro variadico
L'ultimo parametro di un built-in SHALL poter raccogliere gli argomenti posizionali in piu', con le regole di `T nome ...` di una func, e la firma stampata SHALL mostrarlo con `...`.

#### Scenario: firma
- **WHEN** si esegue `? Max`
- **THEN** stampa `<func any builtin.Max(any values ...) -- built-in>`
