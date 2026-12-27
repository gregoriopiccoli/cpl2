## Context
```
import term
if not term.Open()
  ? term.Error()
else
  term.Style("t", fore := "yellow", bold := true)
  var str! k := ""
  while k <> "esc"
    term.Draw(["Un tasto (esc per finire)", "ultimo: " + k], ["tttttttt", ""])
    k := term.Key()
  end
  term.Close()
end
```
`tui` disegnera' una finestra intera a ogni giro, con funzioni `pure` che danno righe di testo. `term` deve quindi essere veloce nel trovare che cosa e' cambiato, e non deve sapere niente di finestre.

## Decisions

### D1. `terminale.cpp`, che non conosce l'interprete
Come `rete.cpp` e `sistema.cpp`: tasti, celle e byte, senza oggetti di cpl2 ne' GC. Sequenze ANSI scritte direttamente, senza `ncurses`. Su Windows (10 e successivi) le stesse sequenze, con la console in modo VT.

### D2. Funzioni del modulo, non una classe
Il terminale e' uno solo per processo. Non c'e' quindi un oggetto da salvare, copiare o rilasciare.

### D3. Quale terminale
`/dev/tty` (`CONIN$` e `CONOUT$` su Windows), non l'input e l'output standard: `./interpreter prog < dati` e `./interpreter prog > file` continuano a funzionare. `Open` da' `false` se il terminale non c'e' (per esempio in un `cron`) o `TERM` e' `dumb`, con il motivo in `Error()`. Su un terminale gia' aperto e' un errore.

### D4. Il terminale torna sempre com'era
- `Close`, la fine del programma, un errore non preso, la fine di un giro di `-b` e di un pezzo di `-i`.
- SIGINT, SIGTERM, SIGHUP, SIGQUIT: il gestore ripristina con le sole chiamate permesse in un segnale, poi il segnale fa quello che faceva prima.
- Una caduta dell'interprete (SIGSEGV, SIGABRT): lo stesso, su una pila sua, perche' la causa piu' probabile e' una ricorsione senza fine.
- Ctrl-Z: ripristina, si ferma; al ritorno riapre e `Key` da' `resize`, cosi' il programma ridisegna.
- I gestori si mettono in `Open` e si tolgono in `Close`: chi non usa `term` non cambia. `kill -9` non si puo' prendere: resta il comando `reset`.

### D5. Quello che il programma stampa
Con il terminale aperto `?`, `??` e i messaggi su stderr si tengono in memoria e si scrivono in `Close`, nell'ordine. Vale solo se quell'uscita e' un terminale: se va in un file o in un canale passa subito. Si cambia il buffer di `cout` e `cerr` in `Open`: nessun costo per gli altri programmi. Un programma lanciato con `os.Exec` scrive invece direttamente: per usarne uno a schermo intero si chiude e si riapre.

### D6. I tasti sono testo
`Key(timeout)` da' una `str`:
- un carattere stampabile, UTF-8, e' se stesso: `"a"`, `"è"`, `" "`;
- gli altri hanno un nome di piu' caratteri, quindi non si confondono: `enter`, `tab`, `esc`, `backspace`, `delete`, `insert`, `up`, `down`, `left`, `right`, `home`, `end`, `pageup`, `pagedown`, `f1`...`f12`;
- con i modificatori davanti, sempre in quest'ordine: `ctrl-`, `alt-`, `shift-`: `ctrl-s`, `alt-x`, `shift-tab`, `ctrl-shift-up`;
- `resize` quando la finestra cambia dimensione.

`timeout` in millisecondi: `nil` aspetta per sempre, `0` non aspetta; scaduto, `nil`. Una sequenza sconosciuta si scarta, senza far comparire i suoi pezzi come tasti. Un `esc` da solo si riconosce dopo 50 ms senza altri byte.

Alcuni tasti per il terminale sono lo stesso byte: `ctrl-i` e' `tab`, `ctrl-m` e' `enter`, `ctrl-h` puo' essere `backspace`. Se il terminale sparisce, `Key` e' un errore: un `nil` farebbe girare a vuoto il programma.

### D6b. Il mouse
- Si accende con `Open(mouse := true)`. Spento di norma: con il mouse acceso il terminale non lascia piu' selezionare il testo senza Shift.
- `Key` da' `click`, `right-click`, `middle-click`, `drag`, `release`, `wheel-up`, `wheel-down`, con gli stessi modificatori davanti. Il giro del programma resta uno solo.
- `MouseRow()` e `MouseCol()`: riga e colonna, da 0, dell'ultimo evento del mouse dato da `Key`; `nil` prima del primo. La colonna e' dello schermo, non un indice nel testo.
- Protocollo SGR (1002 e 1006), senza limite di 223 colonne. Niente movimento senza pulsanti (troppi eventi) e niente doppio click (il terminale non lo dice: serve il tempo, lo puo' fare `tui`).

### D7. Ctrl-C
Termina il programma, come sempre, con codice 130. Con `Open(ctrl_c := true)` arriva da `Key` come `ctrl-c`, per chi vuole chiedere conferma. Il default e' quello che non puo' lasciare un utente bloccato.

### D8. `Draw(lines, styles, row, col)`
- `lines` e' tutto lo schermo, una riga per elemento. Quello che esce a destra o in basso si taglia, quello che manca e' vuoto.
- Si confronta cella per cella con lo schermo di prima e si scrive solo la differenza, in una sola scrittura. Dopo `Open` e un cambio di dimensione si riscrive tutto.
- Il cursore va in `row`, `col` (da 0); senza, non si vede. Sta in `Draw` e non in una funzione a parte perche' arrivi insieme al resto, senza sfarfallio.
- I caratteri di controllo dentro il testo diventano `?`: un testo letto da un file non deve poter comandare il terminale.

### D9. I colori sono un secondo testo
`styles` ha una riga per ogni riga, e un carattere per ogni **carattere** del testo: il nome di uno stile. Spazio, o un testo piu' corto, e' lo stile normale. `Style(name, fore, back, bold, underline, reverse)` definisce che cosa vuol dire una lettera.

Le alternative scartate:
- sequenze ANSI dentro il testo: `Len`, `Left` e `Substr` non varrebbero piu';
- un array di celle: un oggetto per cella, 10.000 a ogni giro su uno schermo grande;
- pezzi `|testo, stile|`: sovrapporre una finestra a un'altra vuol dire spezzarli.

Con due testi paralleli tagliare e unire sono le stesse operazioni fatte due volte, e restano pure.

I colori sono gli otto nomi di base (`black`, `red`, `green`, `yellow`, `blue`, `magenta`, `cyan`, `white`), anche con `bright-`: seguono il tema scelto dall'utente. Con `NO_COLOR` nell'ambiente si tengono solo grassetto, sottolineato e inverso.

### D10. Larghezze
`TextWidth(text)` conta le colonne: 2 per ideogrammi ed emoji, 0 per i segni che si combinano, 1 per gli altri, con una tabella nel sorgente (uguale su ogni sistema, a differenza di `wcwidth`). `Fit(text, width, fill := " ")` taglia o riempie a `width` colonne esatte; un carattere largo che non ci sta a meta' diventa `fill`. Sta in C++ perche' in cpl2 costerebbe una `Substr` per carattere. Tutte e due sono **pure**, le sole del modulo: servono alle funzioni `pure` che disegnano. Valgono anche con il terminale chiuso.

### D11. `verify`, `elaborate`, C++
- `verify`: le funzioni di `term` non cambiano niente del programma. `Key`, `Width` e `Height` possono dare `nil`. Si controllano gli argomenti (`width >= 0`, `timeout >= 0`, il nome di uno stile di un carattere). Che il terminale sia aperto non si segue: e' lo stato di un modulo, e `verify` conosce solo quello degli oggetti.
- `elaborate` non esegue un programma che importa `term` senza `--run`.
- In `native auto` sono passi dell'interprete.

### D12. Prove senza una persona davanti
`term_test.sh` apre uno pseudo-terminale con Python: manda byte, legge quello che esce, e un piccolo emulatore dice che cosa si vede. Lo schermo dopo una serie di `Draw` a caso deve essere uguale a quello di un solo `Draw` finale. Dopo ogni uscita, segnali compresi, le impostazioni del terminale devono essere quelle di prima.

## Risks / Trade-offs
- **Un'operazione lunga ferma l'interfaccia**: non ci sono thread. `Key(timeout)` basta per un orologio, non per aspettare insieme tastiera e socket (`todo.md` 85).
- **Testo incollato** arriva come tasti uno per uno, a capo compresi: un `enter` incollato preme il pulsante.
- **Emoji composte** (famiglie, bandiere): i terminali non sono d'accordo sulla larghezza. Si contano i pezzi.
- **Le `?` tenute in memoria** non si vedono se il processo muore con `kill -9`.

## Non fatto
Movimento del mouse senza pulsanti e doppio click; testo incollato come un blocco; colori a 256 o 24 bit; titolo della finestra; appunti; leggere una riga dall'input standard; aspettare insieme tastiera e altro.

## Confermate dal proprietario (2026-12-27)
D5 (le `?` dopo `Close`), D6b (il mouse), D7 (Ctrl-C termina), D9 (i colori come secondo testo). Il nome `term` resta libero per chi non importa il modulo.
