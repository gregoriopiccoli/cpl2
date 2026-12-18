# Design

## Context

`verify.cpp` modella i valori come terne `tag`/`i`/`b` più il **genere** (`Val::di`: `#str`,
`#array`, ...; per un tipo dichiarato `Var::cls`/`Parm::cls`), che `segnaClasse` copia dallo slot
al valore. Prima di questa change:

- `dividiInUnita` dava a un parametro `PARM_VA`/`PARM_VD` il tipo `T_OTHERN` e nessun genere;
- `LOADX` non aveva un caso in `passo()`: finiva nel ramo generico (valore opaco, `effetti()`);
- `LOAD_PARTIPO` idem; in `valutaTipi` è un tipo sconosciuto.

L'interprete: `dichiaraVariadico` registra lo slot con `arrayType(T)`/`dictType(T)` (senza `!`) e
il valore non è mai nil (`[]`/`{}` quando non arriva niente); `istanzia` controlla l'argomento di un
parametro valore con `staIn` e `regolaIs` (mai nil); `LOAD_PARTIPO` con un'istanza trova
l'istanziazione nella gerarchia, che non cambia durante la chiamata.

## Goals / Non-Goals

**Goals:** dimostrare l'esempio di `deptypes.cpl`; non perdere mai la correttezza (`proved` mai
sbagliato, `refuted` solo su cammini esatti con ingressi veri).

**Non-Goals:** un modello degli altri built-in; i parametri valore delle func generiche.

## Decisions

### D1. Il variadico: tipo dichiarato nullable, valore iniziale non nil
`Parm::t = T_OTHER` e `Parm::cls = "#array"` (`...`) o `"#dict"` (`*`); `preparaUnita` crea il valore
con `nonNil(p.t)`. Alternativa scartata: `T_OTHERN` anche come tipo dichiarato, che renderebbe un
`v := nil` un errore di tipo che l'interprete non dà (sarebbe un `refuted` sbagliato). Le chiamate a
func con variadici restano non risolte, quindi `Parm::t` non serve altrove.

### D2. `Len` senza effetti, valore approssimato
Caso `P_LOADX` in `passo()`: con operando `Len` e genere in cima alla pila fra `#str`, `#array`,
`#dict`, `#tuple`, pop, `assumi(tag = 3)` e push di un `Int` nuovo con `nelRange` e `>= 0`,
`approx = true`. Il genere esclude le istanze, quindi nessun `get_Len` di una classe. Il valore è
approssimato perché non è funzione degli ingressi: un controesempio che ne dipendesse non sarebbe
riproducibile. Ogni altro `LOADX` resta com'era (`break` verso il ramo opaco). Il pre-esame dei cicli
(`LOADX` marca `mod`) non cambia: è solo più prudente.

### D3. Il parametro valore come ingresso costante dell'unità
`leggiParametriValore(g)` per ogni `GENERIC_CLASS` con un `=` nell'operando: valuta con
`valutaTipi` i pcode fra il `LINE` della dichiarazione e `g` (i vincoli e i tipi dei parametri, nel
loro ordine, `k` oggetti ciascuno) e, se la pila ha esattamente `vincoliGenerico(op)` elementi,
registra in `parametriValore["<Classe> <nome>"]` il tipo di ogni parametro `nome=1` che sia `int`,
`bool` o un `T_OTHER` con genere e senza tipo completo, reso non nil. In `passo()`, `LOAD_PARTIPO`
con un operando della tabella dà il valore di `Esec::valoriParametri` (creato alla prima lettura con
`nuovoDi`, il genere in `di`, aggiunto a `ingressi` col nome del parametro, come le variabili di
modulo lette da una func); gli altri `LOAD_PARTIPO` restano opachi. Non è approssimato: ogni
valore del tipo è un'istanziazione possibile (`vector[int,0]`, `vector[int,-5]`), quindi un
controesempio con `dim = 0` è vero. Una classe derivata che legge `vector dim` trova la stessa
istanziazione (un'ambiguità è un errore a runtime, che il cammino assume assente).

### D4. Le istanziazioni nei valori
`Val` ha `modello` (il template di una classe generica del modulo, dato dalla dichiarazione
`GENERIC_CLASS` nel codice di modulo), `istTempl`/`istArgs` (un'istanziazione: i valori sulla pila
di `GENERIC_INST`) e `istTipo` (il tipo, o un'istanza esatta). `GENERIC_INST` su un `modello` con
il numero giusto di argomenti mantiene gli effetti di una chiamata (il corpo della classe può girare
la prima volta, un parametro valore `with` esegue il predicato) e dà il tipo; `CALL` su quel tipo
dà un'istanza esatta (effetti: `Init`, inizializzatori). Un `VAR`/`VAR_STORE` con un tipo
`istTipo` crea uno slot `Var::modello`: un'istanza non si adatta e il controllo di `-c` su una
classe non esegue codice, quindi il valore resta (prima `adatta(T_UNK)` lo rendeva arbitrario e la
scrittura contava come una chiamata). `ugualiVal` confronta i campi nuovi; `unisciVal` con valori
diversi li perde. L'istanza è **esatta**: la classe è l'istanziazione stessa, quindi
`deduciModello` trova proprio i suoi argomenti (una classe derivata da `vector[int,20]` e
`vector[int,10]` messa in `v1` non può esserci: `v1` è scritta solo con il valore del costruttore).

### D4b. Il tipo di uno slot dichiarato con un'istanziazione
`Var::modello` tiene anche `istTempl`/`istArgs` del tipo dichiarato (`dichiara` riceve il tipo).
Scrivendo (`dichiara` con valore, `scrivi`) un'istanza esatta (`istArgs`, tag 3, non `istTipo`),
`valoreModello` dà l'obbligo `type of x`, come la cache di `istanzia`: template diverso o numero di
argomenti diverso è `false`; un argomento valore si confronta come in D5; un argomento di tipo con
`stessoTipo`: due tipi base (`int`, `int!`, `bool`, i generi `#str`...) sono lo stesso tipo solo se
`ty` e genere coincidono (sottotipo nei due versi: `int` e `int!` sono classi diverse, verificato
con l'interprete), due classi del modulo solo se hanno lo stesso nome, due container uguali sono
uguali e diversi non si sa (covarianza, alias); unioni, alias (`LOAD` di un `type`), `with`,
istanziazioni annidate non si sanno. Con un argomento ignoto l'obbligo è approssimato, ma un
argomento certamente diverso basta per l'errore certo. Dopo un errore certo lo slot ha un valore
qualsiasi senza istanziazione (come gli altri slot dopo un errore certo). Nil e i valori senza
istanziazione nota non danno obblighi, come prima. È un errore solo con `-c`, come ogni `type of x`.

Nelle funzioni: l'unità del modulo registra l'istanziazione di ogni variabile del modulo in
`istModulo`, accanto a `clsModulo`, e `leggiModulo`/`scrivi` la mettono nello slot `m:<nome>`
(`istanziazioneModulo`). Ogni unità ha il suo contesto SMT, quindi si portano solo gli argomenti
che non ne dipendono (`argomentiPortabili`): tipi senza termini e letterali interi o booleani; gli
altri diventano un valore ignoto (approssimato). Un argomento letto da una variabile (`vector[int,m]`)
vale quello che aveva alla dichiarazione: l'istanziazione è fissata lì e non cambia se `m` cambia
dopo. `leggiModulo` dà anche `modello` a una classe generica del modulo e `generica` a una func
generica con parametri valore letti con `LOAD_MODULE`, come già faceva con `classe` e le generiche
senza vincoli.

### D5. L'obbligo `infer n of p`
`leggiModelli` (in `dividiInUnita`, per ogni func/proc generica del modulo, non metodi): i parametri
valore (`n=1` nell'operando di `GENERIC_FUNC`) e, per ogni parametro, il modello se il suo tipo è
esattamente `LOAD C`, un pcode per argomento, `GENERIC_INST m`, `NOT_TYPE` facoltativo, con `C` in
`classiGeneriche` (ogni parametro di classe: valore o tipo); con un parametro `@`, `...` o `*` la
func non si modella. In `chiamata`, un `CALL` senza flag su un template (`generica`, non
`istanziata`) con un modello chiama `controllaInferenza`: per ogni parametro valore `n`, i valori
in ogni posizione scritta `n` di un parametro di classe valore. Un argomento nil (`tag 0`) non
deduce niente (`deduci` su nil); un'istanza esatta dello stesso template con un int o un bool noto
dà quel valore; ogni altro caso è ignoto. Nessun valore noto, o meno di due contributi: nessun
obbligo. `ok` = i noti uguali (stesso tag, `=` sul valore: `valoriUguali`, niente allargamenti);
con ignoti `ok` è anche un booleano nuovo e l'obbligo è approssimato (mai confutato, mai
dimostrato). Il nome riprende il messaggio dell'interprete. La chiamata poi resta non risolta come
prima. I parametri di tipo (`cannot infer T`) non si controllano: un errore su `T` prima di `n` è
un errore a runtime che non viola l'obbligo.

### D6. Variabili del modulo stabili
`calcolaStabili` (alla fine di `dividiInUnita`): nessuna se il programma ha un `IMPORTID`/
`IMPORTIDX` diverso da `time` e `file` (un modulo importato potrebbe importare questo e scriverne
le variabili: un ciclo di import ammesso, il programma principale è in cache col suo nome).
Altrimenti stabili i nomi dichiarati da `VAR`/`VAR_STORE`/`BLOCK_VAR*` nel codice di modulo, meno
quelli che compaiono in una scrittura (`STORE*`, `VAR*`, `FOR_*`, `FOREACH_*`, `CATCH`, `LOADREF`,
`STORE_INIT`) dentro `FUNC`/`PROC`, `CLASS`/`GENERIC_CLASS`, `GENERIC_FUNC` o `WITH_TYPE`, e quelli
di un `STOREX` ovunque. Un nome locale omonimo in una funzione basta a escluderlo (prudente).
`effetti()` nell'unità del modulo salta le stabili (non i parametri `@`). Le scritture del codice
di modulo le segue l'esecuzione simbolica: un ciclo che scrive una stabile la rende qualsiasi con
`havoc` sui nomi scritti, un `@x` passato a una chiamata dal codice di modulo con il ramo `rif` di
`chiamata`. Il valore conservato non cambia significato: tag, intero, genere, istanziazione sono
immutabili, e gli `elementi` di un letterale sono già tolti alla scrittura.

### D7. Al più un'istanziazione per template in una gerarchia (interprete)
Il tipo dichiarato di uno slot `vector[int,10]` dice, con `-c`, che il valore è nil o un'istanza di
una classe che deriva da `vector[int,10]` o vi si conforma. Ma `deduciModello` prendeva la prima
classe con `origine` il template nella visita delle basi: con `class D(vector[int,10],
vector[int,20])` un'istanza di `D` in quello slot faceva dedurre 20 (provato: `p(v1, v3)` stampava
`p: 20`). Alternative: (a) vietare queste gerarchie, (b) in `verify` solo `not proved`, (c) assumerlo
in `verify`. Scelta (a) dal proprietario del progetto: una classe così era già difettosa (un metodo che
legge `dim` dà `dim is ambiguous`). `classObj::checkIstanziazioni()` a `ENDCLASS`, **prima** di
`expandBaseClasses` (che con membri omonimi darebbe un messaggio meno chiaro sul conflitto di
attributi): visita basi e classi di conformità, una mappa `origine -> classe`, due classi diverse con lo
stesso `origine` sono `domain_error`. Costo solo a `ENDCLASS`; callgrind: `fib(22)` 55.243.678 ->
55.243.556, ciclo di metodi 310.499.530 -> 310.500.092 (avvio).

### D8. La deduzione segue la conformità (interprete)
`-c` accetta in uno slot `vector[int,10]` un'istanza di `class E <vector[int,10]>` (`derivaDa` segue
anche `implementClasses`), ma `deduciModello` seguiva solo `basi()`: da `E` non si deduceva niente, e
`p(e1, e2)` falliva con `cannot infer T`. Ora segue anche `conformita()` (nuovo accessore). Per D7
l'istanziazione raggiungibile è una sola, quindi l'ordine della visita non conta. Un programma che
prima falliva qui ora deduce; uno che deduceva da un'altra base e ignorava una conformità diversa
ora è vietato da D7.

### D9. Il tipo dichiarato per i valori in `verify`
`Val::istDich` (un'istanza con l'istanziazione dichiarata, non esatta) e `istNonNil`.
`valoreDichiarato(x, approx)` dà nil o un'istanza (`T_OTHER`/`T_OTHERN`) con gli argomenti dello
slot; `nuovoVar` lo usa per uno slot `modello` (letture di `m:x` nelle funzioni, `effetti()`, teste
dei cicli), `preparaUnita` per un parametro con un'istanziazione. `valutaTipi` capisce `LOAD` di un
template (`TipoD::modello`), i letterali (`TipoD::valore`) e `GENERIC_INST` (`istTempl`/`istArgs`, i
tipi convertiti in valori come quelli di `passo`; un parametro di tipo o un'istanziazione annidata è
ignota), e `NOT_TYPE` (`istNonNil`, anche in `passo`). `controllaInferenza`: per ogni coppia di
argomenti noti `(non nil a ∧ non nil b) → uguali`, e senza altre fonti `qualcuno non nil`; un
parametro non modello che nomina un parametro della func (`ModelloParm::altro`) è una fonte ignota.
Un obbligo letteralmente falso non è approssimato anche se gli argomenti lo sono (valori qualsiasi ma
con l'istanziazione certa). `valoreModello`: `ok = (nil ∧ slot senza !) ∨ (non nil ∧ stessa
istanziazione)`; un `istDich` di un altro template è ignoto (una classe può derivare da istanziazioni
di template diversi). `interoLetterale` riconosce anche `(- 5)`.

## Risks / Trade-offs

- Un parametro valore di tipo `with` resta opaco: il predicato non è modellato (`valutaTipi` dà
  `T_UNK`).
- `nil.Len` non dà un obbligo: il cammino lo assume assente, come i controlli impliciti.
- Le variabili stabili rendono più precise anche verifiche già presenti: in
  `freccia_contratti.cpl` due `not proved` diventano `proved` (corretti: `y` vale 2). Un programma
  che importa un modulo non nativo non ne beneficia.
- L'obbligo `infer` si elenca solo nel codice di modulo con variabili stabili e istanze costruite
  lì: in una funzione gli argomenti sono di solito parametri o variabili del modulo arbitrarie.

## Compatibilità del p-code

Il formato non cambia (nessun cambio di `PCODE_VERSIONE`) e `test/pcd_vecchi/generici_0_0_2.pcd` gira
con la stessa uscita. Il comportamento cambia per due casi rari, per decisione esplicita (eccezione
alla regola di AGENTS.md sul p-code delle versioni precedenti): un `.pcd` che dichiara una classe con
due istanziazioni dello stesso template ora si ferma a `ENDCLASS` (D7), e una chiamata inferita con
un'istanza solo conforme a un'istanziazione ora deduce dai suoi argomenti (D8).
