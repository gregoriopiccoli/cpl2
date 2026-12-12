# Design

## Context

Il compilatore (`parser.c`, `emit.c`) scrive gia' solo in inglese. I messaggi italiani sono:
- nell'interprete: `throw domain_error(...)` e `forErrore(...)` in `interpreter.cpp` e
  `basetypes.cpp`, i `cerr` di `--jit`, `uso()` e le descrizioni di `tabOpzioni`, le etichette di
  nanobench in `--test`;
- in `runtest.c` (esito, differenze, errori di ambiente) e in `asm.c` (un messaggio);
- in `cli.c` il segnaposto `<valore>` del testo d'uso.

Molti messaggi sono composti a pezzi (`"class "+getName()+": "+n+" deve essere ..."`), quindi la
traduzione si fa sui frammenti, non per ricerca della frase intera.

## Goals / Non-Goals

**Goals:** ogni messaggio per l'utente in inglese, stessa struttura di oggi (prefisso `<chi>: `,
posizione, valori), uno stile coerente con i messaggi inglesi gia' esistenti (`parameter 'x' not
found calling p`, `name already in context`).

**Non-Goals:** cambiare la logica o i punti in cui gli errori nascono; tradurre i commenti o i
nomi interni; correggere messaggi inglesi gia' esistenti (per esempio il refuso `istance` in
`name 'k' not found in istance of class C`, che resta: e' citato da spec e fixture e merita una
change sua); i testi scritti dall'utente.

## Decisions

- **Stile**: minuscolo, nessun punto finale, `<soggetto>: <messaggio>` come oggi; "non e'" ->
  "is not", "deve essere" -> "must be", "fuori dai limiti" -> "out of range", "in sola lettura" ->
  "read-only". I valori e i tipi restano dove sono (`value a is not compatible with type int`).
- **Tabella**: la traduzione e' questa, frammento per frammento (`…` = parte variabile). Le
  stesse regole hanno generato i delta delle spec, applicate solo al testo fra backtick (la prosa
  delle spec resta in italiano), escludendo i testi scritti dall'utente (`"NON FALLITO"`, i
  messaggi dei `pre` negli esempi).

| italiano | inglese |
|---|---|
| `i metodi non si assegnano` | `methods cannot be assigned` |
| `i valori non si assegnano` | `values cannot be assigned` |
| `i nomi di un modulo nativo non si assegnano` | `names of a native module cannot be assigned` |
| `data e ora non valida` | `invalid date and time` |
| `data non valida` | `invalid date` |
| `ora non valida` | `invalid time` |
| `index … fuori dai limiti` | `index … out of range` |
| `index fuori dai limiti` | `index out of range` |
| `enum: solo = e <> sono ammessi` | `enum: only = and <> are allowed` |
| `valore … ripetuto` | `repeated value …` |
| `il valore … non e' compatibile con il tipo` | `value … is not compatible with type` |
| `this non e' assegnabile` | `this cannot be assigned` |
| `la condizione non e' un bool` | `the condition is not a bool` |
| `il predicato non e' un bool` | `the predicate is not a bool` |
| `compilatore non trovato` | `compiler not found` |
| `compilazione di … fallita` | `compilation of … failed` |
| `(ne' ` | `(nor ` |
| `e' in sola lettura` | `is read-only` |
| `e' in sola scrittura` | `is write-only` |
| `stringa UTF-8 non valida` | `invalid UTF-8 string` |
| `find non puo' essere vuota` | `find cannot be empty` |
| `occurrence deve essere >= 1` | `occurrence must be >= 1` |
| `… negativo` (dopo le righe del `for`) | `… is negative` |
| `data fuori dall'intervallo 0000-9999` | `date out of range 0000-9999` |
| `[ non chiusa nel pattern` | `unclosed [ in pattern` |
| `risultato fuori dall'intervallo di int` | `result out of int range` |
| `senza Init il costruttore non accetta parametri` | `without Init the constructor takes no parameters` |
| `deve essere una proc con due parametri` | `must be a proc with two parameters` |
| `deve essere una proc con un parametro` | `must be a proc with one parameter` |
| `deve essere una func con un parametro` | `must be a func with one parameter` |
| `deve essere una func senza parametri` | `must be a func with no parameters` |
| `deve essere una proc` | `must be a proc` |
| `e' sia un membro sia un accessore` | `is both a member and an accessor` |
| `… e … hanno tipi diversi` | `… and … have different types` |
| `Slice non definito` | `Slice not defined` |
| `Storeslice non definito` | `Storeslice not defined` |
| `non e' un tipo` | `is not a type` |
| `servono coppie chiave, valore` | `key, value pairs required` |
| `assert fallito` | `assert failed` |
| `assume fallito` | `assume failed` |
| `pre fallita` | `pre failed` |
| `post fallita` | `post failed` |
| `nessuna eccezione da rilanciare` | `no exception to re-raise` |
| `ribaltamento: … non e' un array, una tupla o un dict` | `spread: … is not an array, a tuple or a dict` |
| `parametro variadico fuori posto` | `misplaced variadic parameter` |
| `la variabile del for each deve essere dichiarata nel contesto corrente` | `the for each variable must be declared in the current context` |
| `la variabile del for deve essere dichiarata nel contesto corrente` | `the for variable must be declared in the current context` |
| `un parametro per referenza non puo' essere la variabile di un ciclo` | `a reference parameter cannot be a loop variable` |
| `inizio, fine e passo del for devono essere int` | `for start, end and step must be int` |
| `il passo del for con to deve essere positivo` | `the for step with to must be positive` |
| `il passo del for con downto deve essere negativo` | `the for step with downto must be negative` |
| `la variabile del for deve essere int` | `the for variable must be int` |
| `for each su un valore non iterabile` | `for each on a non-iterable value` |
| `for each parallelo su collezioni di lunghezze diverse` | `parallel for each on collections of different lengths` |
| `le enum non hanno chiave` | `enums have no key` |
| `le tuple non hanno chiave` | `tuples have no key` |
| `il programma non appartiene a un modulo` | `the program does not belong to a module` |
| `this: non e' dentro un metodo` | `this: not inside a method` |
| `divisione intera per zero` | `integer division by zero` |
| `uso: ` | `usage: ` |
| `stampa il report del garbage collector` | `print the garbage collector report` |
| `accende il check di tipo nelle assegnazioni` | `turn on type checking of assignments` |
| `ricompila i .cpl piu' recenti del loro .pcd prima di caricarli` | `recompile the .cpl newer than their .pcd before loading` |
| `misura il file invece di eseguirlo una volta` | `measure the file instead of running it once` |
| `un nome senza estensione viene completato con .pcd` | `a name without extension gets .pcd appended` |
| `dopo -- ogni argomento e' un percorso` | `after -- every argument is a path` |
| `<valore>` | `<value>` |
| `SUPERATO` | `PASSED` |
| `FALLITO` | `FAILED` |
| `runtest: superati …, falliti …` | `runtest: … passed, … failed` |
| `output diverso dal .out` | `output differs from the .out` |
| `esecuzione fallita` | `run failed` |
| `compilazione fallita` | `compilation failed` |
| `output atteso senza .cpl corrispondente` | `expected output without a matching .cpl` |

  Altri testi di `runtest` senza riscontro nelle spec, tradotti allo stesso modo all'apply:
  `differenza fra il .out atteso e l'output ottenuto` -> `differences between the expected .out
  and the actual output`, `atteso`/`ottenuto` -> `expected`/`actual`, `stesse righe ma byte
  diversi` -> `same lines but different bytes`, `... altre differenze` -> `... more differences`,
  `compilazione/esecuzione terminata in modo anomalo` -> `compilation/run terminated abnormally`,
  `binario ./x non eseguibile` -> `./x binary not executable`, `impossibile ...` -> `cannot ...`,
  `runtest accetta al piu' una directory` -> `runtest takes at most one directory`; in `asm`
  `un file alla volta: non posso leggere %s e %s insieme` -> `one file at a time: cannot read %s
  and %s together`; in `--test` le etichette `conta fino a 10000000 in cc` -> `count to 10000000
  in cc`, `esegue <file>` -> `run <file>`; `print()` di un parametro nominato in un tipo
  (`<parametro T x>`) -> `<parameter T x>`.
- **Come**: a mano, messaggio per messaggio, su ogni letterale italiano del codice (l'elenco e'
  quello di un grep dei letterali delle righe non di commento); poi un grep di controllo delle
  parole italiane nei letterali deve restare vuoto, salvo i commenti.
- **Fixture**: gli `.out` si rigenerano e si confrontano con quelli di oggi: ogni riga diversa
  dev'essere la traduzione di un messaggio, nessun'altra differenza (stesse righe, stessi numeri di
  riga, stessi valori). I commenti delle fixture `_err` che riportano lo stderr atteso si
  aggiornano.

## Risks / Trade-offs

- [Un messaggio tradotto in un punto e non in un altro] → grep di controllo finale sui letterali e
  sugli `.out` (nessuna parola italiana nei messaggi), piu' il confronto riga per riga degli `.out`.
- [Programmi o script che confrontano i messaggi italiani] → solo le fixture del progetto, aggiornate
  qui; BREAKING dichiarato.
- [Spec e codice divergono su qualche frase] → i delta vengono dalla stessa tabella; all'apply si
  confrontano i messaggi effettivi con quelli delle spec (scenari con il testo esatto).
