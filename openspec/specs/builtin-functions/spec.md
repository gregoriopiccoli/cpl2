# builtin-functions Specification

## Purpose

Definisce come un built-in riceve e valida i propri argomenti, come restituisce il risultato, e
quali built-in di ricerca sulle stringhe l'interprete fornisce.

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
- **WHEN** il programma esegue `? At("a", source:="casa", occorrenza:=2)`
- **THEN** stampa `3`

#### Scenario: nome sconosciuto
- **WHEN** il programma esegue `At(x:="a", source:="casa")`
- **THEN** l'esecuzione fallisce con `parameter 'x' not found calling At`

#### Scenario: parametro passato due volte
- **WHEN** il programma esegue `At("a", find:="b", source:="casa")`
- **THEN** l'esecuzione fallisce con `parameter 'find' passed twice calling At`

### Requirement: Un built-in controlla numero e tipo degli argomenti

Un built-in SHALL rifiutare a runtime, senza eseguire il corpo, una chiamata con un parametro
obbligatorio mancante, con più parametri del massimo, o con un argomento che non sia del tipo
dichiarato. La verifica SHALL essere stretta: nessuna conversione tra `int`, `bool`, `str` o
`nil`.

#### Scenario: parametro obbligatorio mancante
- **WHEN** il programma esegue `At("a")`
- **THEN** l'esecuzione fallisce con `missing parameter 'source' calling At`

#### Scenario: troppi parametri
- **WHEN** il programma esegue `At("a", "casa", 1, 2)`
- **THEN** l'esecuzione fallisce con `too many parameters calling At`

#### Scenario: argomento di tipo sbagliato
- **WHEN** il programma esegue `At(1, "casa")`
- **THEN** l'esecuzione fallisce con `At: il parametro 'find' non e' una str`

#### Scenario: parametro opzionale di tipo sbagliato
- **WHEN** il programma esegue `At("a", "casa", true)`
- **THEN** l'esecuzione fallisce con `At: il parametro 'occorrenza' non e' un int`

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

`At(find, source, occorrenza:=1)` SHALL restituire l'indice 0-based dell'inizio della
`occorrenza`-esima presenza di `find` in `source`, contando anche le occorrenze sovrapposte, e
`-1` se non esiste. `occorrenza` vale `1` quando è assente.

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

### Requirement: RAt restituisce l'occorrenza cercando dalla fine

`RAt(find, source, occorrenza:=1)` SHALL restituire l'indice 0-based dell'inizio della
`occorrenza`-esima presenza di `find` in `source`, cercando da destra e contando anche le
occorrenze sovrapposte, e `-1` se non esiste. `occorrenza` vale `1` quando è assente.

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

### Requirement: At e RAt rifiutano find vuota e occorrenza non positiva

`At` e `RAt` SHALL fallire con un errore runtime quando `find` è la stringa vuota o quando
`occorrenza` è minore di `1`.

#### Scenario: find vuota
- **WHEN** il programma esegue `At("","casa")`
- **THEN** l'esecuzione fallisce con `At: find non puo' essere vuota`

#### Scenario: occorrenza zero
- **WHEN** il programma esegue `At("a","casa",0)`
- **THEN** l'esecuzione fallisce con `At: occorrenza deve essere >= 1`

#### Scenario: occorrenza negativa
- **WHEN** il programma esegue `RAt("a","casa",-1)`
- **THEN** l'esecuzione fallisce con `RAt: occorrenza deve essere >= 1`

### Requirement: Il built-in hello non è più disponibile

L'interprete SHALL NOT fornire il built-in `hello`. Un riferimento al nome `hello` SHALL fallire
a runtime come un nome non trovato, a meno che il sorgente non dichiari un proprio `hello`.

#### Scenario: hello usato
- **WHEN** il programma esegue `? hello`
- **THEN** l'esecuzione fallisce con `hello name not found`

#### Scenario: hello dichiarato dal sorgente
- **WHEN** il programma dichiara `func str hello()` che restituisce `"mio"` ed esegue `? hello()`
- **THEN** stampa `mio`
