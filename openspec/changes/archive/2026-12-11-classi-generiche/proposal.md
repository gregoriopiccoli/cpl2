# Proposal

## Why

La sintassi dei generici esiste (change vincoli-generici), ma ogni forma compila in un `COMMENT` e si
ferma a runtime con `pcode not implemented`. Senza generici, una classe contenitore (lista, pila,
coda, nodo di albero) è solo `any`: si perdono il controllo di tipo con `-c`, la promozione `int ->
float`, la marcatura dei contenitori e la distinzione fra `lista[int]` e `lista[str]`. Questa change
fa funzionare le **classi** generiche. Le funzioni generiche restano per una change successiva.

## What Changes

- **`class [T, U] mia` gira.**
  - Alla dichiarazione il corpo **non** viene eseguito: il nome `mia` è legato a un **template**.
  - Ogni istanziazione `mia[int]` esegue il corpo **una volta** in una classe nuova, `mia[int]`, dove
    ogni parametro di tipo è un **membro costante** con il valore dell'argomento (`m.T` è `int`).
  - Le istanziazioni sono in cache: `mia[int]` scritto due volte è la stessa classe. Gli argomenti si
    confrontano con `sottotipo` nei due sensi.
- **Dove si istanzia:**
  - come tipo, ovunque se ne scrive uno: `var mia[int] m`, parametri, risultato, contenitori,
    unioni, `is`, `type`, firme;
  - nell'ereditarietà `(mia[int])` e nella conformità `<mia[int]>`;
  - nelle espressioni:
    - `mia[punto](...)` (l'indice di un template istanzia);
    - `mia[int](3)`, `mia[array[str]]()`, `mia[int, punto]`, `mia[punto, int]`, con nuove regole
      della grammatica (verificate con lemon: zero conflitti).
- **`T` nei metodi è lessicale.** Nei corpi dei metodi e negli inizializzatori degli attributi `T` è
  sempre quello della classe in cui il metodo è scritto, anche su un'istanza di una classe derivata o
  con più basi generiche (nuovo pcode `LOAD_PARTIPO`, sul modello di `inherited`).
- **Ereditarietà.**
  - Una classe generica può derivare da un'istanziazione: `class [T] B(mia[T])`.
  - Una classe normale può derivare da un'istanziazione: `class C(mia[int])`.
  - I parametri di tipo ereditati non sono in conflitto fra loro, né con quelli propri.
- **`inherited` e la chiamata qualificata funzionano nei metodi di una classe generica.**
- **Vincoli.** `[T<ordinabile>]` si controlla all'istanziazione: l'argomento deve stare nel tipo del
  vincolo.
- **Errori a runtime:**
  - un template usato senza argomenti (come tipo, come base, chiamato);
  - un numero di argomenti sbagliato;
  - un vincolo violato;
  - un argomento che non è un tipo.
- **Stampa:** `<class m.mia[int]>`, `<instance of m.mia[int]>`.
- **Invariato:** func e proc con parametri di tipo restano un `COMMENT` (`pcode not implemented`).
  Il p-code dei sorgenti senza generici non cambia.

## Capabilities

### New Capabilities
- `generic-classes`: semantica delle classi generiche: template, istanziazione e cache, il parametro
  di tipo come membro costante e la sua risoluzione lessicale nei metodi, ereditarietà, vincoli,
  istanziazione nelle espressioni, errori e stampa.

### Modified Capabilities
- `generic-syntax`: il requisito "Le forme generiche compilano ma non girano" vale ora solo per func e
  proc con parametri di tipo. Le classi generiche e i tipi nominali con argomenti non emettono più un
  `COMMENT`, e un nome con argomenti diventa ammesso anche nelle espressioni.

## Impact

- `cpl2.gram`:
  - `classname` riceve la lista dei parametri;
  - `nomtipo`/`btype` con argomenti emettono `GENERIC_INST`;
  - nuove regole `ref ::= ref LSQ kwt RSQ` e le forme con più argomenti;
  - va rigenerato `cpl2.c`/`cpl2.h`.
- `parser.c`: i parametri di tipo nello scope della classe (costanti), `LOAD_PARTIPO` nei metodi.
- `pcodes.h`/`pcodes.c`: `GENERIC_CLASS`, `GENERIC_INST`, `LOAD_PARTIPO` (145-147).
- `interpreter.cpp`:
  - `templateObj`, istanziazione con esecuzione annidata del corpo;
  - `expandBaseClasses` per i parametri di tipo;
  - `LOAD_INHERITED` con i template;
  - controlli in `INHERIT`/`IMPLEMENTS`.
- `verify.cpp`: righe in `effetto()`, `GENERIC_CLASS` trattato come `CLASS` nella divisione in unità.
- Test: nuovi fixture `test/classi_generiche*.cpl`. Si aggiorna `test/generici_vincoli.cpl`, le cui
  forme di classe ora girano o falliscono diversamente.
- Documentazione: `AGENTS.md`, `docs/classi in cpl2.md`, `docs/tipi in cpl2.md`.
- Nessun costo sul percorso di chiamata: i metodi di una classe istanziata sono `procObj` normali.
