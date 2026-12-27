# Design

Confermati dal proprietario il 2026-12-27: D1, D2 (`elapsed`, `interval`), D4, D6.

## Il vecchio Timer
Solo su Windows, sopra `SetTimer`: l'evento partiva quando il programma leggeva i messaggi (finestre, attesa di `Exec`), mai in mezzo al codice. Un errore nell'osservatore veniva stampato e il programma continuava.

## Decisioni

### D1. Si scatta solo durante le attese
`time.Sleep`, `term.Key`, `ipc.Serve`. L'alternativa, uno scatto fra due istruzioni qualunque, farebbe cambiare ogni variabile a ogni riga: `verify` non proverebbe quasi piu' niente e chi scrive dovrebbe proteggersi ovunque. Il prezzo: durante un calcolo lungo si scatta in ritardo. Le altre attese (`socket`, `os.Exec(wait := true)`, `os.Wait`, la risposta di una chiamata `ipc`) non fanno scattare niente: sono attese dentro un'operazione.

### D2. La classe
`time.Timer(interval := 0, once := false, at := nil)`.
- `interval` in millisecondi, si legge e si assegna; assegnarlo fa ripartire il conto, 0 spegne. Negativo: errore.
- `once := true`: dopo uno scatto il timer si spegne.
- `at` (`clocktime` o `datetime`, ora locale): il primo scatto. Un `clocktime` gia' passato vale per domani, un `datetime` gia' passato scatta alla prima attesa. Poi continua ogni `interval`; con `interval` 0 scatta una volta sola.
- `Active()` dice se e' acceso, `Stop()` lo spegne, `Fire()` emette subito `elapsed`: serve alle prove.

### D3. Ritardi, ordine, rientro
- Scaduti in piu', prima chi doveva scattare prima, a parita' chi e' stato acceso prima.
- Gli scatti persi diventano uno solo; il successivo e' alla prossima scadenza in passo con la prima, non un `interval` dopo la fine: un orologio non accumula ritardo.
- Finche' il suo osservatore lavora un timer non scatta di nuovo, anche se l'osservatore aspetta (`Sleep`, `tui.Confirm`). Gli altri si'.
- `interval` conta con l'orologio che non torna indietro; `at` con l'ora del computer, riletta a ogni attesa.
- Un errore nell'osservatore arriva a chi aspettava. Il timer resta acceso.

### D4. Un timer acceso resta vivo
L'elenco dei timer accesi li tiene in memoria finche' non si spengono, anche senza variabili. Altrimenti smetterebbero quando passa il GC, cioe' in un momento qualunque. Un timer acceso non tiene in vita il programma: alla fine non si aspetta nessuno.

### D5. Dove sta lo stato
La classe e' scritta in cpl2 nel p-code dentro l'interprete, come `Compare` (`timer.cpl`); scadenza e intervallo stanno nell'elenco in C++, e `interval` e' `get_interval`/`set_interval`. Cosi' una copia (`Clone`) e un valore riletto con `Retrieve` sono timer spenti, senza regole apposta. La classe si carica con `import time` (240.000 istruzioni, circa un decimo di millisecondo): cosi' `Dict`, `from time import Timer` e `Retrieve` la trovano come ogni altro nome. Chi non importa `time` non paga niente.

### D6. `term.Key` da' `"timer"`
Uno scatto puo' aver cambiato quello che si vede, e un programma ridisegna quando `Key` ritorna. `nil` non va bene: chi chiama `term.Key()` senza tempo non se lo aspetta. `resize` funziona gia' cosi'. Chi non usa timer non vede mai `"timer"`. `tui` lo riceve, ridisegna, e non lo passa ai controlli.

`Window.interval` e `tick` restano: vivono con la finestra, e `tui.Play` li sa provare. In `Play` il tempo vero non passa e i timer non scattano: si prova con `t.Fire()`.

### D7. `verify`
Se uno dei moduli letti usa `time.Timer`, `time.Sleep` e `term.Key` sono codice sconosciuto, come `ipc.Serve`; se no non hanno effetti, come oggi. E' la regola che vale gia' per `Done`. `Timer` e' una classe con un evento: gli osservatori hanno gli obblighi di ogni altro evento.

### D8. Costo
Niente per chi non usa timer: si guarda l'elenco solo dentro le tre attese. `Sleep` dorme fino alla prossima scadenza, non gira a vuoto.

## Non fatto
Timer durante le altre attese; i fusi orari diversi da locale e UTC; regole tipo "ogni lunedi'".
