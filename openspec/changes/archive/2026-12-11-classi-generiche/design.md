# Design

## Context

Motivazione: vedi proposal.md. Lo stato attuale rilevante:

- **Grammatica.**
  - `classname ::= CLASS generic ID` (anche func e proc usano `generic`); `generic ::= LSQ
    generic_list RSQ` emette un `COMMENT`.
  - I vincoli `T<a, b>` emettono il p-code dei loro `nomtipo` (`LOAD a`...) prima del `COMMENT`.
  - `nomtipo`/`btype ::= dottedid LSQ targ_list RSQ` emettono `LOAD <nome>`, gli argomenti e un
    `COMMENT`.
  - In un'espressione `mia[int]` è un errore di sintassi (`ref ::= ref LSQ expr RSQ`, e `int` non è
    un'espressione).
- **Corpo di una classe** a runtime:
  - `CLASS` crea la `classObj`, la dichiara e la mette in `interp::pending_class`;
  - seguono le espressioni delle basi (valutate nel contesto del modulo) e `INHERIT n` (o `IMPLEMENTS
    n`), che passano il contesto alla classe (`saved_ctx`);
  - poi il corpo (`VAR`, `PROC`/`FUNC` con i tipi dei parametri valutati alla dichiarazione,
    `CLASSUSE`, il metodo nascosto `campi.init`);
  - infine `ENDCLASS` (`expandBaseClasses`, controlli) ripristina `saved_ctx`.

  Le classi non si annidano (`classcmd` non contiene `classdecl`).
- **Precedenti da riusare:**
  - `WITH_TYPE` salta un intervallo di p-code e lo esegue dopo in una `run()` annidata
    (`withType::valuta`, con la guardia che ripristina `pc`/`prg`/`context`/`stop`);
  - `LOAD_INHERITED` trova una classe **per nome** nel modulo del sorgente (`prg->modulo`), in modo
    lessicale.
- **Vincolo di prestazioni:** una seconda chiamata a `interp::run()` in un punto nuovo ha già fatto
  smettere gcc di fare l'inline di `run` in `procObj::call` (+1% `Ir`, vedi AGENTS.md).

## Goals / Non-Goals

**Goals:**
- un template per ogni classe generica, istanziazioni in cache, il corpo eseguito per ogni
  istanziazione con i parametri legati come membri costanti;
- la risoluzione lessicale dei parametri nei metodi senza toccare frame e chiamate;
- il p-code dei sorgenti senza generici identico byte per byte.

**Non-Goals:**
- func e proc generiche (restano `COMMENT`);
- inferenza degli argomenti;
- varianza dichiarata;
- vincoli che citano i parametri (`T<confrontabile[T]>`): il vincolo si valuta alla dichiarazione,
  quando `T` non esiste, quindi dà `name not found`;
- argomenti con `|`, `!`, `with` o firme scritti direttamente in un'espressione (si usa un alias);
- `verify` sui parametri di tipo (restano sconosciuti).

## Decisions

### D1. Tre pcode nuovi (145-147)

| pcode | operando | effetto |
|---|---|---|
| `GENERIC_CLASS` | `"mia T:0 U:1"`: nome, poi ogni parametro con il numero dei suoi vincoli | toglie dalla pila i tipi dei vincoli (emessi prima, nell'ordine dei parametri), crea il `templateObj`, lo dichiara come costante, **salta** fino all'`ENDCLASS` della classe |
| `GENERIC_INST n` | numero di argomenti | sotto gli `n` tipi c'è il template: li sostituisce con la classe istanziata |
| `LOAD_PARTIPO` | `"mia T"`: classe in cui è scritto, parametro | il valore del parametro, risolto in modo lessicale (D5) |

Alternativa scartata: tenere `CLASS mia` con un pcode `GENERIC` prima. Due pcode da accoppiare, e
`verify`/`asm` vedrebbero un `CLASS` che a runtime non dichiara una classe.

### D2. Il template

`templateObj` (un `obj`, tracciato) contiene:
- `prg`, l'indice di inizio del corpo (subito dopo `GENERIC_CLASS`) e di `ENDCLASS`;
- il contesto dichiarante (il modulo: puntatore grezzo, come `withType`, perché i moduli vivono
  quanto il processo);
- i nomi dei parametri e i vincoli di ciascuno (tipi, tracciati);
- la cache: un vettore di coppie (argomenti, classe), tracciate.

La ricerca in cache confronta ogni argomento con `sottotipo` nei due sensi. È una ricerca lineare:
le istanziazioni di un template sono poche.

`print()`: `<generic class m.mia[T, U]>`.

### D3. L'istanziazione: `istanzia(args, interp)`

1. Controlla il numero di argomenti, che ognuno sia un tipo (`comeTipo()` o `any`) e i vincoli (ogni
   argomento `sottotipo` di ogni vincolo del suo parametro).
2. Cerca in cache. Se c'è, ritorna la classe.
3. Crea una `classObj` con nome `mia[<arg>, ...]`: gli argomenti con `getName()` se sono classi,
   altrimenti con `stampaTipo`. Il superlevel è il contesto dichiarante. Aggiunge ogni parametro come
   **primo** membro, senza tipo dichiarato, costante, e annotato nell'insieme `parametriTipo` della
   classe. Segna `origine = template`.
4. **Mette la classe in cache prima di eseguire il corpo**, così `nodo[T]` dentro `nodo` la trova e non
   ricorre. Funziona come la cache dei moduli.
5. Esegue il corpo in un **`interp` nuovo**, attraverso `eseguiProgramma`, la funzione `noinline`
   che esegue già i moduli, estesa con un inizio e una classe (`interp::preparaIstanza`):
   - il contesto è la nuova classe, quindi le espressioni delle basi vedono i parametri
     (`class [T] B(mia[T])`) e per il resto risalgono al modulo;
   - `prg` è quello del template e `pc` è l'inizio del corpo;
   - `ENDCLASS`, con `istanziando` acceso, fa i suoi controlli e poi `stop = true`.

   Con un interprete separato, `pending_class` e `saved_ctx` di chi istanzia (il corpo di un'altra
   classe, come in `class C(mia[int])`) restano intatti senza bisogno di una guardia, e non c'è un
   nuovo punto di chiamata a `run()`.
6. Se il corpo fallisce, la classe esce dalla cache e l'errore sale: un'istanziazione successiva
   riprova da capo e dà lo stesso errore.

Durante l'applicazione è emerso un difetto preesistente: `classObj::load` non risaliva al modulo, quindi
nel corpo di una classe un nome del modulo usato come tipo (`var punto p`, `proc m(punto q)`) era
`name 'punto' not found in class`. Le classi generiche ne hanno bisogno (`var lista[T] l`, le basi
istanziate). Ora, mentre il corpo gira (`classObj::inCostruzione`, da `CLASS` o dall'istanziazione fino
a `ENDCLASS`), un nome che la classe non ha si cerca nel `superlevel`. Dopo `ENDCLASS`, `C.x` da fuori
dà l'errore di prima.

Sempre durante l'applicazione: `base_nome` registrava come testo della base l'ultimo argomento
(`T` in `der(base[T])`). Ora `nomgen ::= dottedid` salva la catena prima degli argomenti e `nomtipo`
la ripristina dopo (`catenaSalva`/`catenaRipristina`).

### D4. Dove nasce un'istanziazione

- **`GENERIC_INST n`** sostituisce il `COMMENT` in `nomtipo` e in `btype`, e lo usano le nuove regole
  delle espressioni. Le regole verificate con lemon (zero conflitti):
  - `kwt ::= INT | STR | BOOL | FLOAT | DATE | TIME | DATETIME | ANY | QUESTIONMARK | ARRAY LSQ
    type RSQ | DICT LSQ type RSQ | TUPLE LSQ type_list RSQ`, con le stesse azioni dei `btype`
    corrispondenti;
  - `ref ::= ref LSQ kwt RSQ`;
  - `ref ::= ref LSQ kwt COMMA targ_list RSQ`;
  - `ref ::= ref LSQ expr COMMA targ_list RSQ`.

  `targ_list` acquisisce `%type {int}`.
- **`SLICE`** su un template (`mia[punto]`): `templateObj::slice(idx)` istanzia con un argomento. Su
  una `classObj` non generica, `classObj::slice` dà `class m.C is not generic`, lo stesso errore di
  `GENERIC_INST`.

### D5. Il parametro di tipo nei metodi: `LOAD_PARTIPO "mia T"`

Il compilatore emette `LOAD_PARTIPO` per un nome che vale tutte e tre le condizioni:
- è un parametro di tipo della classe che lo racchiude (`scope::partipo` della classe);
- non è locale alla funzione;
- compare in uno scope di funzione direttamente sopra lo scope della classe: metodi e inizializzatori
  degli attributi, compresi i tipi dei parametri dei metodi.

A runtime:
- **Senza istanza.** Se `context->istanzaThis()` è `nullptr` si è nel corpo della classe, mentre gira
  la sua istanziazione: per esempio i tipi dei parametri di un metodo, valutati da `PROC`/`PARM`. In
  quel caso il valore si legge **per nome** nel contesto, cioè dalla classe istanziata, che ha il
  parametro come membro proprio.
- **Con l'istanza.** Il template si trova per nome in `prg->modulo`, come in `LOAD_INHERITED`. Poi si
  cerca, nella classe dell'istanza e nelle sue basi (ricorsivamente), la classe con `origine ==
  template`, e si legge il suo membro `T`. Due classi diverse dello stesso template nella gerarchia
  (un diamante `mia[int]`/`mia[str]`) sono l'errore `T is ambiguous in m.C: it inherits m.mia[int]
  and m.mia[str]`.

La funzione di ricerca, `classeDelTemplate(istanza, template)`, è condivisa con D7. Il pcode può
ricordare l'ultima coppia (classe dell'istanza → classe trovata), come la cache in linea di
`LOADX`, se una misura lo giustifica.

Alternativa scartata: ricordare in ogni `procObj` la classe che lo dichiara e mettere un puntatore nel
frame. Tocca il percorso di chiamata (vedi Context).

Il compilatore dichiara i parametri nello scope della classe come costanti (`nomeCostante`), quindi
`T := ...` nella classe e nei metodi dà già `'T' is a constant and cannot be assigned`. Nel corpo
della classe, fuori dai metodi, `T` resta un `LOAD T` per nome.

### D6. Ereditarietà dei parametri di tipo

In `expandBaseClasses`, un nome che nella base è in `parametriTipo`:
- si **eredita** se la classe non ha quel nome (costante, e annotato anche nei suoi `parametriTipo`);
- si **salta** senza errore se la classe ha già un parametro di tipo con quel nome (proprio, o arrivato
  da una base precedente).

Un attributo o un metodo proprio con lo stesso nome di un parametro ereditato resta l'errore di oggi:
un attributo non si ridefinisce.

### D7. `inherited` e la chiamata qualificata

`pcodeLoadInherited::exec` cerca la classe per nome nel modulo. Se trova un template, usa
`classeDelTemplate` sull'istanza per avere la classe istanziata, e da lì prosegue come prima
(`metodoDelleBasi`, con l'indice della base per la chiamata qualificata). Il compilatore non cambia:
`base_nome` registra già il testo del nome senza gli argomenti.

### D8. Controlli in `INHERIT`/`IMPLEMENTS` e nei controlli di tipo

- **`INHERIT`/`IMPLEMENTS`.** Oggi fanno `static_cast<classObj*>` senza controllare. Ora:
  - un template dà `class m.mia is generic: give its type arguments`;
  - un valore che non è una classe dà `class <classe in costruzione>: <v> is not a class`.
- **`classObj::call`** sul template, cioè `templateObj::call`, dà l'errore "is generic".
- **Controlli di tipo.** `templateObj` non è un `tipo`, quindi le sonde della promozione non lo
  vedono e senza `-c` non succede niente. Il ramo "non è un tipo" di `staIn` (assegnazione con `-c`, e
  `is`) e quello di `CASE_TYPE` riconoscono il template e lanciano l'errore "is generic".

### D9. `verify` e `asm`

- **`asm`.** Prende i nomi dei pcode da `pcodetxt`; `MAX_PCODE` diventa 147.
- **`verify`:**
  - `GENERIC_CLASS` è trattato come `CLASS` nella divisione in unità: i metodi diventano unità
    `mia.m`, e nell'unità del modulo il corpo si salta e si tolgono dalla pila i vincoli;
  - `GENERIC_INST` (toglie `n+1`, mette 1) e `LOAD_PARTIPO` (mette 1) sono righe opache di
    `effetto()`.

## Risks / Trade-offs

- **Prestazioni.** Una nuova `run()` annidata può cambiare le decisioni di inline di gcc sul percorso
  delle chiamate. → Passare per la funzione `noinline` esistente, e misurare `Ir` di `fib(22)` e di un
  ciclo di metodi prima e dopo.
- **Stato condiviso.** `pending_class`/`saved_ctx` sono campi singoli dell'interprete e
  un'istanziazione può avvenire a metà del corpo di un'altra classe. → Il corpo gira in un `interp`
  nuovo (D3). Un test copre `class esterna(interna[str])` con dentro un'altra istanziazione.
- **Costo di `LOAD_PARTIPO`.** Fa una ricerca per nome più una risalita delle basi a ogni lettura di
  `T` in un metodo. → È limitato ai metodi generici che nominano `T`; c'è la cache in linea
  facoltativa di D5.
- **Cache strutturale.** Confrontare con `sottotipo` nei due sensi può considerare uguali due tipi
  `with` diversi solo se sono lo stesso oggetto (l'identità è la regola di `sottotipo`). Quindi
  `mia[int with this>0]` scritto due volte dà **due** classi diverse. → Si documenta e si consiglia un
  alias `type`, che dà un solo oggetto.
- **Messaggi con il nome lungo.** Gli errori dentro il corpo istanziato nominano `m.mia[int]`.
  Accettato.

## Migration Plan

Nessuna migrazione: un sorgente senza generici produce lo stesso p-code (lo si verifica con `cmp` su
ogni fixture). I `.pcd` vecchi con `COMMENT` per una classe generica continuano a fermarsi su
`pcode not implemented`. `test/generici_vincoli.cpl` resta compile-only: le sue classi ora girano o
falliscono con i nuovi messaggi.
