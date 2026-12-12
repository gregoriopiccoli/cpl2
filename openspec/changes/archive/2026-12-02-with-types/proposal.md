# Proposal

## Why

La clausola `with` di un tipo (`type int with this>0 positive`, `var int with this<0 jj`) oggi
compila ma non esegue nulla di utile: la grammatica emette il tipo base e poi il predicato come
p-code normale, senza un p-code che li unisca. Alla dichiarazione resta quindi un booleano sullo
stack al posto del tipo, e alla verifica il nome `this` non esiste in nessun contesto. E' la voce
4 di `todo.md` ("la sintassi per i tipi dipendenti"), l'ultima parte del sistema dei tipi che non
ha ancora un runtime.

Ora c'e' anche l'interruttore giusto per accenderla: `--typecheck`/`-c` (change
`typecheck-option`) e' il punto in cui il controllo di tipo vero e proprio avviene, quindi il
predicato puo' essere valutato solo quando il controllo e' attivo, senza costo a default spento.

## What Changes

- Un tipo con `with` diventa un oggetto runtime nuovo, `withType`, che tiene il **tipo base**
  (gia' eventualmente avvolto da `not`) e l'**intervallo di p-code del predicato**. La verifica
  controlla prima il tipo base con le regole esistenti, poi esegue il predicato con il valore
  controllato legato a `this`.
- Due p-code nuovi: `WITH_TYPE`, emesso subito dopo il tipo base, che registra l'inizio del
  predicato, trova il relativo `ENDWITH`, costruisce il `withType` e salta il predicato durante
  l'esecuzione normale (stessa tecnica di `PARM_DEFAULT`/`ENDPARM_DEFAULT`); `ENDWITH`, marcatore
  di fine che ferma la valutazione del predicato. La ricerca dell'`ENDWITH` e' annidata, perche'
  un predicato puo' contenere un altro tipo con `with`.
- Il predicato viene eseguito in una `run()` annidata, in un contesto dedicato il cui
  `superlevel` e' il **modulo dichiarante**: `this` e' l'unica cosa legata al valore controllato
  (in sola lettura), gli altri nomi liberi si risolvono nel modulo. I frame delle funzioni non
  vengono catturati (le pile dei frame sono riusate).
- Semantica: il tipo base viene controllato per primo; se lo accetta, il predicato viene
  valutato e il valore e' compatibile solo se il predicato vale `true`. Un `with` semplice
  accetta `nil` se lo accetta il tipo base (il predicato vede `this = nil`); `not` continua a
  rifiutare `nil`. Un predicato che non restituisce un `bool` e' un errore a runtime.
- Il predicato e' valutato **solo con `--typecheck`/`-c`** per assegnazioni, inizializzazione
  dei parametri e `result :=`; senza l'opzione il tipo con `with` resta un tipo base senza
  controllo, come ogni altro tipo. `is` invece valuta sempre tipo base e predicato.
- La promozione `int -> float` continua a funzionare: quando decide se adattare, l'interprete
  guarda solo il tipo base e non esegue mai il predicato (le sonde `theIntSonda`/`theFloatSonda`
  non devono avere effetti collaterali).
- `print()` del tipo e' `<base> with(...)` (il p-code non porta il testo del predicato).
- `asm` mostra i due nuovi p-code con il loro nome.

Fuori perimetro: dimostrazione simbolica o valutazione a compile time del predicato; cattura
di variabili locali o membri dell'istanza nel predicato (serve un modello di closure che il
runtime non ha); parole chiave `require`/`ensure`/`assert`/`invariant` e il `with` dei corpi di
classe (gia' esistenti, non toccati); un limite alla ricorsione di un predicato che assegna a un
nome con `with` (resta ricorsione normale, senza guardia).

## Capabilities

### New Capabilities

- `with-types`: definisce che cosa e' un tipo con `with`, come il predicato viene catturato nel
  p-code e valutato a runtime, il legame in sola lettura di `this`, la visibilita' dei nomi nel
  modulo dichiarante, il trattamento di `nil`, la stampa del tipo e gli errori del predicato.

### Modified Capabilities

- `type-checking`: le verifiche di assegnazione, inizializzazione, parametri e `result` SHALL
  valutare il predicato di un tipo con `with` quando `--typecheck`/`-c` e' attivo; la decisione
  di promozione `int -> float` SHALL guardare solo il tipo base e non eseguire il predicato.
- `is-operator`: `is` su un tipo con `with` SHALL valere `true` solo se il valore appartiene al
  tipo base e il predicato vale `true`, valutando sempre il predicato.
- `interpreter-pcodes`: nuovi requisiti per l'esecuzione di `WITH_TYPE` e `ENDWITH` (cattura
  dell'intervallo, salto alla definizione, costruzione dell'oggetto tipo, terminazione della
  valutazione) e per la loro rappresentazione leggibile in `asm`.

## Impact

- `cpl2.gram`: le azioni di `with_apri`/`with_type` emettono i due p-code; rigenerazione di
  `cpl2.c`/`cpl2.h` (e `cpl2.out`) con `lemon`, da committare.
- `pcodes.h`/`pcodes.c`: due `#define` e due nomi in `pcodetxt[]`; `MAX_PCODE` aggiornato se
  serve. Ricordarsi `touch asm.c && make` per ricostruire `asm` col nuovo elenco.
- `interpreter.cpp`: la classe `withType`, i due `pcode*` e i `case` in `makePCode()`, la
  valutazione del predicato, il contesto dedicato in sola lettura, il puntatore all'interprete
  corrente letto da `checkTipoLento`, `tipoCompatibile`/`tipoIs` con il ramo `withType`,
  `adattaTipo`/`tipoAdattabile` che guardano solo il tipo base.
- `AGENTS.md`: la sezione sui tipi dipendenti (oggi "non eseguiti", todo 4) e la nota su `this`
  nei predicati vanno aggiornate; i due p-code nuovi entrano nell'elenco dei p-code.
- `todo.md`: la voce 4 passa tra le cose fatte.
- `test/`: nuove fixture con `.out` per la semantica (assegnazione accettata/rifiutata,
  parametri, `result`, `is`, `nil`, `this` in sola lettura, errore di predicato non booleano);
  le fixture esistenti con `with` (compile-only) restano valide.
- Formato del `.pcd`: nessun cambio di testata (`#cpl20.0.1`); un `.pcd` nuovo su un interprete
  vecchio si ferma su `pcode not implemented`, come per ogni p-code aggiunto.
