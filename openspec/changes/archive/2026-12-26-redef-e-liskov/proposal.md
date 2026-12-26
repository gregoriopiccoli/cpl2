## Why
Una derivata puo' oggi cambiare la firma di un metodo come vuole, e nessuno puo' contare sul fatto che stia al posto della base: `verify` tace su ogni chiamata il cui ricevente puo' essere di una classe derivata, anche quando una ridefinizione nota la farebbe fallire. Quasi tutte le classi seguono gia' la regola di Liskov (nei programmi di `test/`, 46 metodi su 46), ma non c'e' modo di saperlo. D'altra parte
chi vuole davvero restringere, come `Man` che divide la camera solo con un `Man`, puo' farlo con il parametro di un metodo e non con un attributo.

## What Changes
- **BREAKING** (solo per i sorgenti ricompilati): un metodo ereditato si ridefinisce con la **stessa firma**. Il risultato puo' essere piu' stretto; si possono aggiungere in fondo parametri che chi chiama puo' non passare. Lo stesso per i metodi e gli attributi di `I` in `class C <I>`.
- **`class Animal not liskov`** apre i membri che la classe dichiara: le derivate possono restringerli.
- **`redef Man roommate`** nel corpo di una derivata da' a un attributo aperto un tipo piu' stretto; l'attributo resta quello della base.
- **`verify`**: una chiamata su un ricevente di classe non esatta si dimostra o si confuta se il metodo e' vincolato; se e' aperto si segnala quando una ridefinizione nota non accetta gli argomenti.
- `redef` e `liskov` non sono parole riservate. I `.pcd` gia' compilati girano come prima.

## Capabilities

### New Capabilities
- `attribute-narrowing`: `redef`, che cosa controlla, gli errori, due basi.
- `liskov-classes`: i membri vincolati e aperti, `not liskov`, le regole sulle ridefinizioni e sulle interfacce.

### Modified Capabilities
- `contract-verifier`: chiamate e scritture su un ricevente non esatto, le nuove regole di dichiarazione.
- `native-translation`: gli attributi ristretti nei corpi tradotti.
- `code-questions`: `redef` e `not liskov` nell'impronta di una classe.

## Impact
- `cpl2.gram`, `parser.c`, `pcodes.*` (due pcode nuovi, nessuna versione nuova), `interpreter.cpp`, `verify.cpp`, `domande.c`, `traduci.c`/`misto.c`/`oggetti.cpp` (da controllare), `elaborate.cpp`.
- Ogni classe ha un pcode in piu' nel suo `.pcd`.
- Manuali `classi`, `verify`, `cpl2 per LLM`; note `liskov.cpl`, `purelexical.cpl` 18, `purefunctions.cpl` 14; `AGENTS.md`.
- Fuori: `pre`, `post` e invarianti delle ridefinizioni (la change seguente, `liskov.cpl` 9.4); aprire un metodo solo; `redef` con un valore iniziale; una parola per ridefinire i metodi.
