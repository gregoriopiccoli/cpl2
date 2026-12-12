# Design

## Context

Vedi `proposal.md` per il perché. Stato attuale in `interpreter.cpp`:

- `BUILTIN_ARGS(fn,min,max,"p1",...)` genera la classe `builtin_fn` (derivata da `cppFunc`) con
  `call`/`callPerNome`, che costruiscono un `builtinArgs` e passano il risultato del corpo a
  `ritorna()`; `BUILTINEND(fn)` chiude la classe e registra l'istanza in `theBuiltIn` durante
  l'inizializzazione statica.
- `builtinArgs` abbina gli argomenti con `abbinaArgomenti` (condiviso con le func pcode), applica
  `min`/`max`, e offre accessori tipizzati (`stringa`, `intero`, `booleano`, `interoOpzionale`)
  che il corpo chiama con l'indice e il nome del parametro ripetuti.
- I tipi cpl2 (`theIntType`, `theStrType`, `theBoolType`, ...) sono `lockgc_ptr` a livello di file,
  definiti prima dei built-in nella stessa unità di traduzione: esistono già quando i built-in
  si registrano. `notType` avvolge un tipo base e stampa `not <base>`.
- Una func pcode, a parametro assente, usa il default o `nil`; un `nil` esplicito resta `nil`. Il
  suo errore di tipo è `<param>: il valore <v> non e' compatibile con il tipo <T>`.

## Goals / Non-Goals

**Goals:**
- Una sola dichiarazione per la firma, da cui derivano abbinamento, conteggi, controllo di
  tipo, valori di default, variabili del corpo e `print()`.
- Corpo del built-in senza accessori: i parametri sono già variabili C++ del tipo giusto.
- Stessa regola e stesso testo d'errore delle func pcode.

**Non-Goals:**
- Aggiungere un built-in proc reale: `BUILTIN_PROC` si verifica con un built-in di prova
  temporaneo, non lasciato nel codice.
- Verificare a runtime che il valore restituito sia del tipo di ritorno dichiarato.
- Tipi di parametro diversi da `int`, `str`, `bool` e dalle loro forme `not` (arriveranno col
  primo built-in che ne ha bisogno: la tabella dei descrittori si estende di una riga).

## Decisions

### D1. Nomi delle macro: `BUILTIN_FUNC` / `END_BUILTIN`

```cpp
BUILTIN_FUNC(int, At, (P_NOTSTR(find), P_NOTSTR(source), P_NOTINT_DEF(occurrence, 1)))
  RETURN_INT(cercaOccorrenza("At", find, source, occurrence, false));
END_BUILTIN(At)

BUILTIN_FUNC(bool, typecheck, (P_BOOL(on)))
  bool precedente=tipocheckOpzione!=0;
  if (on) tipocheckOpzione=*on?1:0;
  RETURN_BOOL(precedente);
END_BUILTIN(typecheck)
```

`BUILTIN_FUNC` dice cosa si definisce, con lo stesso vocabolario della stampa (`<func ...>`).
`BUILTIN_PROC(nome, (parametri))` è la gemella senza tipo di ritorno: il corpo è una funzione
`void`, e la macro passa `theNil` a `ritorna()`, perché una proc pcode lascia `nil` sullo stack
(`p()` come istruzione è `CALL` + `POP`, `var any x := p()` vale `nil`); stampa
`<proc <nome>(...) -- built-in>`. `END_BUILTIN` è lo stesso per entrambe. Un built-in senza parametri
è `BUILTIN_FUNC(int, x, ())`: `BUILTIN` sparisce. Alternative scartate: `DEF_BUILTIN` (non dice
func/proc), `BUILTIN_FN` (abbreviazione che il resto del codice non usa).

### D2. Un descrittore per parametro, una macro per tipo

Ogni `P_*` si espande, a seconda del contesto in cui la macro esterna la richiama, in:
1. una voce della tabella statica dei descrittori: nome internato, oggetto tipo cpl2 (base o
   `notType`), default (`obj*` costante o `nullptr`);
2. la variabile locale del corpo, letta dall'argomento già controllato.

La lista dei parametri è passata tra parentesi e iterata con una macro "per ogni elemento" a
numero fisso di argomenti (bastano 8). Le forme sono `P_INT`, `P_STR`, `P_BOOL` (accettano
`nil`), `P_NOTINT`, `P_NOTSTR`, `P_NOTBOOL` (lo rifiutano), con la variante `_DEF(nome, valore)`.

Tipo della variabile del corpo: per una forma `not` il valore C++ (`int`, `const string&`,
`bool`); per una forma che accetta `nil` un `std::optional<...>` (vuoto quando vale `nil`), così
"assente o nil" si esprime senza un secondo canale come `presente()`.

Alternativa scartata: la firma come stringa cpl2 analizzata all'avvio
(`"int At(not str find, ...)"`): leggibile, ma le variabili del corpo andrebbero comunque
dichiarate a parte, ripetendo nomi e tipi.

### D3. Il controllo di tipo usa le regole di tipo del linguaggio

Per ogni parametro: valore passato, altrimenti default, altrimenti `nil`; poi `adattaTipo` e
`tipoCompatibile(tipo, valore, interpCorrente)`, cioè le stesse funzioni dell'assegnazione, ma
**sempre** (non dipende da `tipocheckOpzione`): il corpo C++ ha bisogno del tipo giusto. Per i
tipi in uso `tipoCompatibile` è stretto come gli accessori di oggi. Errore:
`<built-in>: <param>: il valore <v> non e' compatibile con il tipo <T>`, il testo di
`checkTipoLento` con il nome del built-in davanti, come gli altri errori dei built-in.

`min` sparisce: un parametro `not` assente fallisce qui. `max` diventa il numero di descrittori
(`too many parameters calling <built-in>` resta invariato).

### D4. `print()` dalla tabella dei descrittori

`cppFunc` riceve tipo di ritorno (`nullptr` per una proc) e descrittori e stampa
`<func <ritorno> <nome>(<tipo->print()> <param>[:=<default>], ...) -- built-in>`, oppure
`<proc <nome>(...) -- built-in>`. Il tipo usa
`print()` del tipo cpl2, quindi `not str` come per le func pcode. Il default si stampa come
letterale: gli interi con `print()`, le stringhe tra doppi apici, i booleani `true`/`false`.

### D5. Oggetti tipo e default restano vivi

I `notType` e i default dei descrittori sono oggetti GC creati una volta alla registrazione. Li
tiene vivi il built-in: `cppFunc::trace()` traccia tipo di ritorno, tipi e default, e il
built-in è raggiungibile da `theBuiltIn`, che è bloccato. Niente `lockgc_ptr` per ogni voce.

## Risks / Trade-offs

- [Macro "per ogni elemento" poco leggibili] → confinate in poche righe vicino a `BUILTIN_FUNC`,
  con un commento che mostra l'espansione di `At`.
- [`adattaTipo` + `tipoCompatibile` costano più degli accessori diretti] → i built-in non sono
  sul percorso caldo (`fib` non ne chiama); se servisse, il descrittore può precalcolare
  `tipoAdattabile` come `procParm::adattabili`.
- [Messaggi d'errore e stampa cambiano] → è il comportamento richiesto; i test che li citano
  si aggiornano nella stessa change.
- [La stampa `not str` non è la sintassi sorgente `str not`] → è già così per le func pcode;
  resta coerente con loro, la correzione eventuale è di `notType::print()` e vale per tutti.
