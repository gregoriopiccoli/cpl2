# term-module Specification

## Purpose
Definisce il modulo nativo `term`: il terminale a schermo intero, con i tasti e il mouse letti uno alla volta, lo schermo
disegnato come righe di testo con stili, la misura dei testi in colonne, e come il terminale torna sempre com'era.

## Requirements

### Requirement: Aprire il terminale

`term.Open(ctrl_c := false, mouse := false)` SHALL prendere il terminale del processo, anche con input e output standard rediretti, passare a uno schermo a parte e dare `true`. Se non c'e' un terminale adatto SHALL dare `false`, con il motivo in `term.Error()`. `term.Opened()` SHALL dire se e' aperto. Aprirlo due volte SHALL essere un errore a runtime.

#### Scenario: senza terminale
- **WHEN** il processo non ha un terminale e il programma esegue `? term.Open(), " ", term.Opened()`
- **THEN** stampa `false false`, e `term.Error()` non e' `""`

#### Scenario: due volte
- **WHEN** il programma chiama `term.Open()` con il terminale gia' aperto
- **THEN** l'errore a runtime e' `Open: the terminal is already open`

### Requirement: Il terminale torna com'era

Schermo, cursore e impostazioni SHALL tornare quelli di prima con `term.Close()`, alla fine del programma, dopo un errore non preso, dopo un segnale che termina il processo e dopo una caduta dell'interprete. `Close` su un terminale chiuso SHALL non fare niente.

#### Scenario: un errore non preso
- **WHEN** il programma apre il terminale e poi esegue `raise("no")` fuori da un `try`
- **THEN** le impostazioni del terminale sono quelle di prima, il messaggio si legge sullo schermo normale e il codice d'uscita e' 1

#### Scenario: un segnale
- **WHEN** il processo riceve SIGTERM con il terminale aperto
- **THEN** le impostazioni del terminale sono quelle di prima, e il processo risulta terminato da SIGTERM

### Requirement: Sospendere il programma

Con Ctrl-Z il terminale SHALL tornare com'era finche' il programma e' fermo. Quando riprende SHALL essere di nuovo aperto, e `term.Key` SHALL dare `resize`.

#### Scenario: ritorno
- **WHEN** il programma si ferma con Ctrl-Z e riprende
- **THEN** la `term.Key()` successiva da' `resize`, e il `Draw` seguente riscrive tutto lo schermo

### Requirement: Ctrl-C

Con il terminale aperto Ctrl-C SHALL terminare il programma con codice 130. Con `term.Open(ctrl_c := true)` SHALL invece arrivare da `term.Key` come `ctrl-c`.

#### Scenario: di norma
- **WHEN** il programma aspetta in `term.Key()` e si preme Ctrl-C
- **THEN** il terminale torna com'era e il codice d'uscita e' 130

#### Scenario: come tasto
- **WHEN** il terminale e' aperto con `ctrl_c := true` e si preme Ctrl-C
- **THEN** `term.Key()` da' `ctrl-c`

### Requirement: Le stampe con il terminale aperto

Quello che va su un'uscita che e' un terminale, con `?`, `??` o su stderr, SHALL restare in memoria finche' il terminale e' aperto e comparire dopo la chiusura, nell'ordine. Un'uscita rediretta SHALL ricevere subito.

#### Scenario: dopo la chiusura
- **WHEN** il programma apre il terminale, esegue `? "uno"`, disegna e chiude
- **THEN** `uno` non compare nel disegno, e si legge dopo la chiusura

#### Scenario: uscita rediretta
- **WHEN** il programma gira con `> out.txt` ed esegue `? "uno"` con il terminale aperto
- **THEN** `uno` e' in `out.txt`

### Requirement: Leggere un tasto

`term.Key(timeout)` SHALL aspettare un tasto e darlo come `str`: un carattere stampabile e' se stesso, ogni altro tasto ha un nome di piu' caratteri. `timeout` e' in millisecondi: `nil` aspetta per sempre, e scaduto il tempo il risultato SHALL essere `nil`. Con il terminale chiuso SHALL essere un errore a runtime.

#### Scenario: caratteri
- **WHEN** si premono `a`, `è` e la barra spaziatrice
- **THEN** tre `term.Key()` danno `"a"`, `"è"` e `" "`

#### Scenario: tempo scaduto
- **WHEN** nessuno preme niente e il programma chiama `term.Key(100)`
- **THEN** dopo circa 100 millisecondi il risultato e' `nil`

#### Scenario: terminale chiuso
- **WHEN** il programma chiama `term.Key()` senza `term.Open()`
- **THEN** l'errore a runtime e' `Key: the terminal is not open`

### Requirement: I nomi dei tasti

I tasti senza un carattere SHALL chiamarsi `enter`, `tab`, `esc`, `backspace`, `delete`, `insert`, `up`, `down`, `left`, `right`, `home`, `end`, `pageup`, `pagedown`, `f1`...`f12`, con davanti i modificatori nell'ordine `ctrl-`, `alt-`, `shift-`. Una sequenza sconosciuta SHALL essere ignorata per intero.

#### Scenario: modificatori
- **WHEN** arrivano i byte di Ctrl-S, di Shift-Tab e di Ctrl-Shift-freccia su
- **THEN** `term.Key()` da' `ctrl-s`, `shift-tab` e `ctrl-shift-up`

#### Scenario: esc da solo
- **WHEN** arriva il byte 27 e poi niente
- **THEN** `term.Key()` da' `esc`

#### Scenario: sequenza sconosciuta
- **WHEN** arriva una sequenza di controllo che `term` non conosce, e poi `a`
- **THEN** la prima `term.Key()` da' `"a"`

### Requirement: Il mouse

Con `term.Open(mouse := true)` `term.Key` SHALL dare anche `click`, `right-click`, `middle-click`, `drag`, `release`, `wheel-up` e `wheel-down`, con davanti i modificatori dei tasti. `term.MouseRow()` e `term.MouseCol()` SHALL dare riga e colonna, da 0, dell'ultimo di questi eventi, e `nil` prima del primo. Senza `mouse` SHALL non arrivarne.

#### Scenario: un click
- **WHEN** il terminale e' aperto con `mouse := true` e si preme il pulsante sinistro sulla terza riga, quinta colonna
- **THEN** `term.Key()` da' `click`, `term.MouseRow()` e' `2` e `term.MouseCol()` e' `4`

#### Scenario: con un modificatore
- **WHEN** si gira la rotella in su tenendo premuto Ctrl
- **THEN** `term.Key()` da' `ctrl-wheel-up`

### Requirement: Il nome term resta libero

Un programma che non importa `term` SHALL poter usare quel nome per una variabile, una func, una proc o una classe.

#### Scenario: una variabile
- **WHEN** un programma senza `import term` esegue `var int! term := 3` e `? term`
- **THEN** stampa `3`

### Requirement: Le dimensioni dello schermo

`term.Width()` e `term.Height()` SHALL dare colonne e righe del terminale, anche chiuso, o `nil` se non c'e'. Con il terminale aperto un cambio di dimensione SHALL arrivare da `term.Key` come `resize`.

#### Scenario: finestra allargata
- **WHEN** il terminale passa da 80 a 100 colonne mentre il programma aspetta in `term.Key()`
- **THEN** il risultato e' `resize` e `term.Width()` e' `100`

### Requirement: Disegnare lo schermo

`term.Draw(lines, styles, row, col)` SHALL mostrare le righe di `lines` dall'alto, tagliando quello che non ci sta e lasciando vuoto il resto. SHALL scrivere solo le celle cambiate dall'ultimo `Draw`. Il cursore SHALL stare in `row`, `col`, contati da 0, o non vedersi se mancano.

#### Scenario: una riga in meno
- **WHEN** il programma esegue `term.Draw(["uno", "due"])` e poi `term.Draw(["uno"])`
- **THEN** la seconda riga dello schermo e' vuota, e la prima non viene riscritta

#### Scenario: niente di cambiato
- **WHEN** il programma ripete lo stesso `Draw`
- **THEN** non viene riscritta nessuna cella

### Requirement: Un testo non comanda il terminale

I caratteri di controllo in `lines` SHALL comparire come `?`.

#### Scenario: una sequenza nel testo
- **WHEN** una riga contiene `Chr(27) + "[2J"`
- **THEN** sullo schermo si legge `?[2J` e il resto del disegno resta

### Requirement: Gli stili

`term.Style(name, fore, back, bold, underline, reverse)` SHALL definire lo stile di nome `name`, un solo carattere diverso dallo spazio. Il carattere `i` di una riga di `styles` SHALL essere lo stile del carattere `i` della riga di `lines`; lo spazio e quello che manca sono lo stile normale. Un nome non definito e un colore sconosciuto SHALL essere errori a runtime.

#### Scenario: una parola
- **WHEN** `t` e' definito con `bold := true` e il programma esegue `term.Draw(["ciao mondo"], ["tttt"])`
- **THEN** solo `ciao` e' in grassetto

#### Scenario: stile non definito
- **WHEN** `z` non e' definito e il programma esegue `term.Draw(["a"], ["z"])`
- **THEN** l'errore a runtime e' `Draw: unknown style: z`

### Requirement: I colori

`fore` e `back` SHALL essere `nil` o uno fra `black`, `red`, `green`, `yellow`, `blue`, `magenta`, `cyan`, `white`, anche preceduto da `bright-`. Se la variabile d'ambiente `NO_COLOR` non e' vuota i colori SHALL essere ignorati, e gli altri attributi restare.

#### Scenario: colore sconosciuto
- **WHEN** il programma esegue `term.Style("t", fore := "giallo")`
- **THEN** l'errore a runtime e' `Style: unknown color: giallo`

### Requirement: Larghezza di un testo

`term.TextWidth(text)` SHALL dare le colonne che il testo occupa: 2 per ideogrammi ed emoji, 0 per i segni che si combinano, 1 per gli altri caratteri. SHALL valere anche con il terminale chiuso.

#### Scenario: larghezze diverse
- **WHEN** il programma esegue `? term.TextWidth("caffè"), " ", term.TextWidth("日本")`
- **THEN** stampa `5 4`

### Requirement: Portare un testo a una larghezza

`term.Fit(text, width, fill := " ")` SHALL dare un testo di esattamente `width` colonne, tagliando `text` o aggiungendo `fill` in fondo. Un carattere largo che resterebbe a meta' SHALL diventare `fill`, che deve essere un carattere di una colonna. Una larghezza negativa SHALL essere un errore a runtime.

#### Scenario: riempire e tagliare
- **WHEN** il programma esegue `? term.Fit("ab", 4, "."), " ", term.Fit("abcdef", 4), " ", term.Fit("日本", 3, ".")`
- **THEN** stampa `ab.. abcd 日.`

### Requirement: Un timer durante l'attesa di un tasto

Mentre `term.Key` aspetta, i timer scaduti SHALL scattare. Dopo uno scatto `term.Key` SHALL dare `"timer"`, perche' il programma possa ridisegnare. Senza timer accesi SHALL NOT dare mai `"timer"`.

#### Scenario: un orologio senza tasti
- **WHEN** un programma con un timer da un secondo ridisegna a ogni `term.Key()` e nessuno preme tasti
- **THEN** lo schermo si aggiorna ogni secondo

#### Scenario: tempo scaduto
- **WHEN** con un timer da un secondo il programma chiama `term.Key(100)`
- **THEN** dopo circa 100 millisecondi il risultato e' `nil`
