# Design: argomenti per nome, referenze e variadici in verify

## Context

L'interprete (vedi `AGENTS.md`, "Named parameters", "Reference parameters", "Variadic parameters"):
il compilatore emette `NAMEDPARM b` prima del valore di un argomento per nome e `CALL <n> N` (n = valori
più nomi); `@v` è `LOADREF v` (un `refObj`) e dà anch'esso il flag `N`. `abbinaArgomenti` abbina:
posizionali dal primo parametro (anche dopo un nome), nomi al loro parametro, `...` gli avanzi
posizionali, `*` i nomi sconosciuti; errori: `parameter 'c' not found calling p`, `parameter 'a' passed
twice calling p`, `too many parameters calling p`, `parameter 'a' is variadic calling pa`.
`legaPassato` controlla le referenze: `is by reference: pass @name`, `is not by reference`, tipi uguali
(`sottotipo` nei due sensi, sempre: `parameter 'v' is int@, @ff is float calling r`). Un parametro `@`
non passato è legato a una cella privata (default o `nil`). Un `@` verso un built-in è un errore.

`verify.cpp`: `chiamata()` risolve solo `CALL` senza `N`/`S`, con `narg <= parms` e senza parametri
`@`/variadici; `NAMEDPARM` è un valore opaco, `LOADREF` un valore opaco con `Val::rif` (il nome della
variabile); `Parm` ha `rif`, `variadico`, `def`; `chiamataBuiltin` dà `argument p of f` e `arguments of f`
(troppi argomenti) per le chiamate posizionali.

## Goals / Non-Goals

**Goals:** abbinare come l'interprete, dare gli errori di abbinamento come obblighi certi, risolvere
le chiamate con nomi, referenze e variadici.

**Non-Goals:** lo spread, i default calcolati, le referenze a qualcosa che non è una variabile.

## Decisions

### D1. I marcatori sulla pila

`NAMEDPARM b` spinge un `Val` con `nomeArg = "b"` (nessun termine SMT); `LOADREF v` dà già `rif = v`.
`chiamata()` con il flag `N` legge gli `n` elementi come l'interprete: un `nomeArg` si applica al
valore che lo segue. Il flag `S` (spread) resta opaco come oggi.

### D2. L'abbinamento

`abbina(parametri, argomenti)` è una funzione sola, usata per le funzioni del modulo, i metodi risolti e
i built-in (le cui firme sono in `firmeBI` con nomi e default), e restituisce per ogni parametro
l'argomento (o "non passato") e i variadici raccolti, oppure il **primo errore** con il messaggio
dell'interprete (`parameter 'c' not found calling p`). Il nome nei messaggi è quello che l'interprete
stampa (`p`, per un metodo il nome del metodo, per un built-in il suo nome).

### D3. L'obbligo `arguments of f`

Un errore di abbinamento è l'obbligo `arguments of f` **certo** (`Obbligo::fisso` = 0, come `class C`),
con la riga `  error: <messaggio>` nel rapporto al posto del controesempio; il cammino prosegue come
dopo ogni errore certo (la chiamata diventa opaca). Un abbinamento riuscito non elenca l'obbligo (è
ovvio). Il nome resta `arguments of f` per i built-in (oggi solo "troppi argomenti"), ora anche per gli
altri errori.

I tipi di una referenza: `@x` passato a un parametro `T@` richiede che il tipo dichiarato di `x` sia
**uguale** a `T`. Con i tipi modellati (base, classi del modulo, contenitori, unioni) l'uguaglianza si
decide (`sottotipoCerto` nei due sensi): diverso è certo; con un tipo sconosciuto l'obbligo è `not
proved`.

### D4. La chiamata risolta con referenze

Un parametro `@` legato a `@x` del chiamante:

- nella testa (pre, salvataggi `old`) il parametro vale il valore corrente di `x`;
- dopo la chiamata `x` è un valore qualunque del suo tipo (`effetti()` lo fa già per le variabili del
  modulo; ora anche per la variabile locale passata), e nella coda il parametro nomina il **nuovo** valore
  di `x`, mentre `old.p` resta il valore salvato nella testa: così `post a = old.b and b = old.a` di
  `scambia(@p, @q)` diventa un fatto su `p` e `q` dopo la chiamata.
- Un parametro `@` non passato è una cella privata: default letterale o `nil`, come un parametro normale.

### D5. Variadici e default

- `T a ...` riceve gli avanzi posizionali come un valore `#array` esatto, appena costruito, con la
  lunghezza nota e il marchio `array[T]`; `T d*` i nomi sconosciuti come un `#dict` con le chiavi note.
- Un parametro non passato con un default letterale (`INT_CONST`, `STR_CONST`, `TRUE`, `FALSE`, `NIL`,
  `FLOAT_CONST`, date) prende quel valore; con un default calcolato un valore qualunque del suo tipo,
  approssimato (l'espressione può chiamare codice); senza default `nil`.

### D6. Troppi argomenti posizionali

Oggi una chiamata posizionale con più argomenti dei parametri (e senza `...`) non è risolta e non dà
obblighi: diventa l'obbligo certo `arguments of f` con `too many parameters calling f`, anche senza il
flag `N`.

## Risks / Trade-offs

- [Il messaggio deve essere quello dell'interprete] → `verify_test.sh` già confronta `error:` di `class
  C` con lo stderr dell'interprete per le fixture di `dichiarazioni/`: lo stesso controllo per una
  directory `test/verifica/argomenti/` con un caso per errore.
- [Le referenze rendono le variabili locali arbitrarie dopo la chiamata] → è quello che succede davvero
  (il corpo le può scrivere); i `post` recuperano l'informazione.
