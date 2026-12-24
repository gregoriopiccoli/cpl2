# Design: Str

## Context

- Ogni valore ha il metodo C++ virtuale `print()`, che da' il testo usato da `?`, dalle chiavi dei dict e dal messaggio di
  `raise(v)`. `Str` lo rende disponibile al programma.
- `BUILTIN_FUNC(str, Chr, ...)` e' il modello: `P_ANY(value)` da' nel corpo un `obj*` che puo' essere `nil`, e un built-in
  scritto a livello di file e' puro.
- Il C++ generato per `native auto` ha gia' le funzioni `cpl2::rt::print`.

## Goals / Non-Goals

**Goals:** un modo esplicito e unico di avere il testo di un valore, uguale a quello di `?`.

**Non-Goals:**
- la conversione inversa, da stringa a numero: ha bisogno di una scelta sugli errori, e' un'altra change;
- formati (decimali, riempimento): per le date c'e' gia' `Format`;
- un metodo speciale con cui una classe decide il proprio testo: cambierebbe anche `?`, le chiavi dei dict e i messaggi
  (vedi le domande aperte);
- la conversione implicita in `+`.

## Decisions

### D1. Il testo e' quello di `?`

`Str(v)` restituisce `value->print()`. Quindi `? Str(v)` e `? v` stampano sempre lo stesso, e `Str(v)` e' uguale alla
chiave che `v` avrebbe in un dict. Ne segue che le stringhe dentro un contenitore non hanno virgolette
(`Str(["a"])` = `[a]`): il testo e' per chi legge, non si puo' rileggere come valore. Per quello ci sono `Save` e
`Retrieve`. *Alternativa scartata:* un formato con le virgolette, che darebbe due stampe diverse dello stesso valore.

### D2. `nil` da' `"nil"`

Il parametro e' `any`, non `any!`. Un messaggio di errore si costruisce spesso proprio quando un valore manca, e li' un
secondo errore nasconderebbe il primo. Per la regola generale dei built-in anche `Str()` senza argomenti vale `"nil"`.
*Alternativa scartata:* `Str(nil)` = `""`, che nasconde il `nil`.

### D3. Funzione, non metodo

`Str(v)` e non `v.Str()`: `int`, `bool` e `nil` non hanno metodi, e un metodo su ogni valore toccherebbe la ricerca dei
membri (`LOADX`), che e' sul percorso veloce. `str` non va bene come nome: e' la parola riservata del tipo.

### D4. Traduzione in C++

Il C++ generato ha gia' `cpl2::rt::print` per i valori semplici, gli array e i dizionari: la usa per le chiavi dei
dizionari e per i messaggi dei contratti, con lo stesso testo e lo stesso ordine dell'interprete (provato con
array e dizionari, ricevuti e locali, come chiavi). In `biTab` di `traduci.c` serve solo un genere di parametro nuovo,
"qualunque valore traducibile, anche `nil`", passato a quella funzione. I file `cpl2_auto.h` e `cpl2_contenitori.h` non
cambiano, e nemmeno la versione dell'interfaccia.

### D5. Compatibilita'

- **P-code vecchio:** nessuna istruzione cambia. Un vecchio `.pcd` che dichiara `Str` nel modulo, in una func o in una
  classe trova prima il suo nome, come accade per ogni built-in.
- **Nei metodi:** in una classe che ha un membro `Str`, `Str(x)` chiama il membro. Il built-in si raggiunge con
  `builtin.Str(x)`.

## Risks / Trade-offs

- [Un array o dict che contiene se stesso fa cadere l'interprete, perche' `print()` ricorre all'infinito: `todo.md` 61]
  -> `Str` ha lo stesso difetto di `?` e non lo peggiora. Si corregge in `print()`, a parte.
- [La stampa di un float o di un tipo entra nei programmi come valore, quindi cambiarla in futuro cambia i risultati]
  -> vale gia' oggi per le chiavi dei dict.

## Open Questions

- Una classe dovrebbe poter definire il proprio testo? Oggi `Str(o)` e' `<instance of m.C>`. Se un giorno si
  aggiungesse un metodo speciale, `Str` e `?` lo seguirebbero insieme grazie a D1: questa change non lo impedisce.
