# Design

## Context

Motivazione: vedi proposal.md. Lo stato attuale rilevante (dopo le change classi-generiche e
funzioni-generiche):

- **Compilatore.** `genericoFunzione` (azione di `generic`) emette `GENERIC_FUNC "U:k"` solo se l'unico
  scope è il modulo; in una classe emette il `COMMENT`. I parametri di tipo di una func del modulo
  stanno in `scope::partipo` della funzione e si emettono come `LOAD` per nome
  (`parametroDiTipoFunz`); quelli di una classe, nei metodi, come `LOAD_PARTIPO "<classe> T"`.
  Le forme `o.m[int](x)`, `m[U](x)`, `inherited.m[U](x)`, `A.m[U](x)` si analizzano già e diventano
  `LOADX`/`LOAD`/`LOAD_INHERITED` seguiti da `SLICE` o `GENERIC_INST`.
- **Runtime delle func generiche.** `templateObj` (genere classe/func/proc) con `istanzia`; per le
  funzioni `istanziaFunzione` crea un `contestoTipi` sopra il contesto dichiarante, riesegue la firma
  in un `interp` nuovo (`eseguiProgramma`, flag `dichiarando`) e prende la func che `FUNC`/`PROC` ha
  dichiarato in quel contesto. Il `ctx` della func è il `contestoTipi`.
- **Metodi a runtime.** Un metodo è un `procObj` nello slot della classe con `ctx` = la classe.
  `instanceObj::loadDirect` lo lega all'istanza al primo accesso (`methObj`/`methFuncObj`, in base a
  `procType()`); `classObj::loadDirect` lo avvolge come non legato. Il frame di un metodo
  (`methVars`) cerca: frame → **istanza** → `home` (il `ctx` del metodo).
- **`inherited`.** `LOAD_INHERITED` crea un `inheritedObj`; `metodoDelleBasi` cerca lo slot nelle
  basi e rifiuta tutto ciò che non ha `procType()` (`inherited: m is not a method`).
- **`ENDCLASS`.** `expandBaseClasses` distingue metodi (`procType()!=0`) e attributi;
  `checkMetodiSpeciali` e `checkAccessori` cercano `Init`/`Slice`/`Storeslice`/`get_X`/`set_X`.

## Goals / Non-Goals

**Goals:**
- metodi generici in classi normali e generiche, con il meccanismo delle func generiche;
- `U` lessicale, ricorsione dinamica, `inherited` con gli stessi argomenti;
- nessun costo sulle chiamate e sugli accessi ai metodi normali;
- il p-code dei sorgenti senza metodi generici identico byte per byte.

**Non-Goals:**
- inferenza degli argomenti di tipo;
- controllo delle firme nelle ridefinizioni (oggi non c'è per nessun metodo): solo il genere;
- metodi generici nelle interfacce (`<I>` continua a non controllare le firme);
- `abstract` generico (`abstract` non gira).

## Decisions

### D1. Compilatore: `GENERIC_FUNC` anche in una classe, `U` come `LOAD_PARTIPO "U"`
`genericoFunzione` emette `GENERIC_FUNC` quando lo scope in cima è il modulo **o una classe** (che sta
direttamente sopra il modulo: le classi non si annidano). In un metodo, `parametroDiTipoFunz` vale per
il tipo del risultato (parametri in attesa) e per lo scope della funzione; `emitAccessoNome` emette
`LOAD_PARTIPO "U"` (un nome solo) invece di `LOAD U` quando lo scope sotto è una classe. Il controllo
viene prima di quello dei parametri della classe, quindi un `U` del metodo nasconde un `U` della
classe. Gli errori di compilazione (`'U' is a constant ...`, `'U' is a type parameter and cannot be
declared`) sono quelli già fatti per le func.

### D2. `LOAD_PARTIPO "U"`: il primo contesto dei parametri risalendo
Con un nome solo, `pcodeLoadPartipo` risale dal contesto corrente fino al primo contesto con
`trasparente()` (il `contestoTipi`) e legge il nome lì. Il contesto corrente è:
- nel corpo, il frame del metodo, la cui `home` è il `contestoTipi` (`ctx` del metodo);
- nella firma, `procParm`, con `superlevel` il `contestoTipi`;
- nel tipo del risultato, il `contestoTipi` stesso.

Non passa dall'istanza, quindi un campo `U` non lo nasconde. Con due parole (classe e nome) il pcode fa
quello di oggi.

### D3. Template di metodo e template legato
`GENERIC_FUNC` in una classe crea un `templateObj` con `modulo` = la classe (così `nomeLungo()` è
`m.C.m` e il `contestoTipi` di un'istanziazione sta sopra la classe, come il `ctx` di un metodo) e
un flag `metodo`. `istanzia` dà la func **grezza** (dichiarata con `ctx` = `contestoTipi`), in cache.

- **`templateLegato`** (istanza + template, tracciato): lo crea `instanceObj::loadDirect` al primo
  accesso, nel ramo di materializzazione, quando lo slot della classe è un template di metodo. Il test
  è solo lì: gli accessi già materializzati non cambiano. `slice`/`GENERIC_INST` istanziano e legano
  (`methObj`/`methFuncObj`); `call`/`callPerNome` danno "is generic"; stampa come il template.
- **Dalla classe** (`C.m`): `classObj::loadDirect` lascia il template com'è; `GENERIC_INST`/`slice`
  su un template di metodo avvolgono la func grezza come non legata (`unboundMethObj`/
  `unboundMethFuncObj`).
- `GENERIC_INST` accetta un `templateLegato` oltre a un `templateObj`. Su un metodo non generico
  (legato o no) dà `func m.C.q is not generic`.

### D4. `inherited`
- `metodoDelleBasi` accetta un template di metodo come metodo (ambiguità e "same through two paths"
  per puntatore, come ora) e lo restituisce **legato** (`templateLegato`): così `inherited.m[U](x)`
  e `A.m[U](x)` funzionano.
- `inheritedObj::call`/`callPerNome` (`inherited(args)`): se il metodo trovato è un template legato e
  il frame corrente ha come `home` un `contestoTipi`, lo istanzia con gli **argomenti di quel
  contesto** (che `contestoTipi` conserva) e chiama il risultato. Un numero diverso di parametri dà
  l'errore di `istanzia` (`func m.A.m takes 1 type arguments, got 2`); in un metodo non generico il
  template legato dà "is generic".

### D5. `ENDCLASS`
- `expandBaseClasses`: "è un metodo" diventa `procType()!=0` **o** template di metodo; `daDove` di un
  template è la sua classe (`modulo`). Quando un nome proprio ridefinisce uno della base e uno è
  template e l'altro no: `class m.B: f is generic in m.A but not in m.B` (o l'inverso).
- `checkMetodiSpeciali`/`checkAccessori`: uno slot `Init`/`Slice`/`Storeslice`/`get_X`/`set_X` che è un
  template di metodo è `class m.C: Init cannot be generic`, prima degli altri controlli.

### D6. `verify`
Oggi l'unità di un metodo generico si ferma sul `COMMENT`. Con `GENERIC_FUNC` la divisione in unità
lo tratta come per le func (il tipo del risultato si ferma a `GENERIC_FUNC`, nome `C.m`); `U` è
`LOAD_PARTIPO`, già opaco. Il corpo della classe nell'unità del modulo è saltato come ora.

## Risks / Trade-offs

- **Materializzazione.** Il test "è un template di metodo?" nel ramo di materializzazione di
  `loadDirect` è un `dynamic_cast` (o un virtuale) a ogni **primo** accesso di un membro per
  istanza. Callgrind sul ciclo di metodi (che crea istanze) prima e dopo; se costa, un virtuale
  `procType()`-like sul template.
- **Lookup dinamico della ricorsione.** `m[U](x)` cerca `m` nell'istanza e poi in cache: ~qualche
  centinaio di istruzioni per chiamata ricorsiva, come `max[int]` in un ciclo per le func.
- **Due cache.** Il template di metodo di una classe generica è uno per istanziazione della classe:
  `c3[int].m[str]` e `c3[float].m[str]` sono istanziazioni diverse, giustamente (il corpo vede `T`).

## Migration Plan

Nessuna: un `.pcd` vecchio con il `COMMENT` continua a fermarsi come prima; ricompilando gira.

## Open Questions

Nessuna: le tre scelte (errore sul genere nelle ridefinizioni, `inherited` con gli stessi argomenti,
ricorsione dinamica) sono decise nell'esplorazione.
