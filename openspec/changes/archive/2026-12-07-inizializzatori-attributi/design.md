# Design

## Context

- Grammatica: `classcmd ::= vardecl EOL {POP}`, `vardecl ::= VAR type var_list ...`,
  `var_list ::= ID ASSIGN lexpr {VAR_STORE}` (anche dopo la virgola). Il tipo resta sullo stack per
  tutti i nomi della lista, la `POP` finale lo toglie.
- Il corpo della classe gira una volta, a `CLASS` ... `ENDCLASS`, con il contesto sulla `classObj`.
  Un'istanza usa il layout della classe; un membro è `theUninit` finché non lo si legge o scrive, poi
  `loadDirect`/`storeDirect` lo copiano dallo slot della classe ("materializzazione pigra").
- Nel corpo della classe `emitAccessoNome` emette `LOAD` per nome e non registra niente; nei metodi
  (scope di funzione sopra lo scope di classe) i nomi non locali vanno in `usati` e diventano
  `CLASSUSE` (nomi bloccati), e `this` emette `THIS`.
- `expandBaseClasses` vieta di ridefinire un attributo in una derivata; uno stesso attributo che
  arriva per due strade dalla stessa definizione (diamante) non è un conflitto.
- `costruisci<NOMI>` (con `Init`) e `classObj::call` (senza) creano l'istanza; `legaMetodo` lega un
  metodo all'istanza senza materializzarne lo slot.
- I contratti spostano già intervalli di p-code con `emit_rotate` (`intervallo`, `spostaInFondo`,
  `contrattiChiudi`), e `postApri` mette un `LINE` all'inizio dell'intervallo spostato.

## Goals / Non-Goals

**Goals:** inizializzatori valutati per istanza, prima di `Init`, con la visibilità di un metodo;
nessun costo per le classi senza inizializzatori e nessun costo sulle chiamate.

**Non-Goals:** attributi di classe (statici); inizializzatori che vedono i parametri di `Init`;
chiamata automatica dell'`Init` delle basi; ottimizzare gli inizializzatori costanti.

## Decisions

### D1. Il compilatore: un metodo nascosto con gli inizializzatori
In un corpo di classe, `var T x := e` diventa:

- nel corpo, al posto di `<e> VAR_STORE x`: `VAR x` (il tipo resta sullo stack come oggi; lo slot
  della classe vale `nil`);
- in un intervallo spostato in fondo: `LINE <riga>`, `<e>`, `STORE x`, `POP`.

Un nonterminale fra `ASSIGN` e `lexpr` (`var_init_apri`), quando lo scope in cima è di una classe,
ricorda la posizione, emette il `LINE` della riga e **apre uno scope di funzione**: l'espressione si
compila come nel corpo di un metodo (`THIS` per `this`, i nomi non locali in `usati` e quindi in
`CLASSUSE`, `LOAD`/`STORE` per nome per gli attributi). La riduzione di `var_list` chiude lo scope,
emette `STORE x`/`POP`, emette `VAR x` e con `emit_rotate` lo porta davanti all'intervallo. Fuori dalle
classi il nonterminale non fa niente e il p-code resta identico.

Alla chiusura della classe (azione di `classdecl`, prima di `scopeChiudiClasse`), se ci sono
intervalli: si spostano in fondo nell'ordine del testo, si mette davanti a loro l'intestazione
`PROC campi.init` + `ENDPARM` e si chiude con `ENDPROC`. Il nome ha un punto: il sorgente non lo può
scrivere né usare (come `old.x` e `catch.e`). Una classe senza inizializzatori emette il p-code di
oggi (salvo `VAR` al posto di `VAR_STORE` per gli attributi senza valore, già così).

### D2. Il runtime: l'elenco degli inizializzatori della gerarchia
A `ENDCLASS`, **prima** di `expandBaseClasses`, la classe cerca fra i propri membri `campi.init` e lo
tiene in `classObj::campi` (`procObj*`, nullptr se non c'è). `expandBaseClasses` non eredita i nomi
con un punto (ogni classe ha il suo `campi.init`). Poi la classe calcola `inizializzatori`
(`vector<classObj*>`): per ogni base, nell'ordine della dichiarazione, gli elementi del suo elenco non
ancora presenti; poi sé stessa se ha `campi`. Così ogni classe della gerarchia compare una volta sola
(diamante), le basi prima delle derivate.

### D3. La costruzione
`costruisci` e `classObj::call`, creata l'istanza e messa sullo stack (il GC la vede), se
`inizializzatori` non è vuoto chiamano `eseguiInizializzatori` (`noinline`): per ogni classe dell'elenco
lega `campi` all'istanza (`methObj`, come `legaMetodo`) e lo chiama senza argomenti; poi, se c'è,
`Init` come oggi. Un `STORE x` nel metodo nascosto risale dal frame all'istanza: lo slot si
materializza dalla classe (tipo dichiarato) e si assegna con `storeSlot` (promozione int -> float,
check `-c`, marcatura dei contenitori). Un errore in un inizializzatore interrompe la costruzione:
`Init` non gira e l'errore cita la riga dell'inizializzatore.

Le classi senza inizializzatori pagano un test di vettore vuoto per costruzione; le chiamate non
cambiano.

### D4. Cosa vede un inizializzatore
È il corpo di un metodo dell'istanza:
- gli attributi già inizializzati, nell'ordine del testo e prima quelli delle basi; un attributo
  inizializzato più avanti vale ancora `nil`;
- i metodi della classe (legati all'istanza), `this`, i nomi del modulo (bloccati come per gli altri
  metodi);
- non i parametri di `Init`, che gira dopo.

### D5. La classe e la stampa
`C.x` letto dalla classe vale `nil` (solo la dichiarazione). Un'istanza appena costruita ha
materializzati tutti gli attributi inizializzati, quindi la sua stampa li mostra subito (nell'ordine
dei membri); gli attributi senza inizializzatore restano pigri come oggi.

## Risks / Trade-offs

- [Cambiano le stampe di istanze appena costruite e i valori letti dalla classe] → i `.out` toccati si
  ricontrollano uno per uno; nessuna fixture legge oggi un attributo dalla classe.
- [Un errore di tipo in un inizializzatore scatta a ogni costruzione, non alla dichiarazione] →
  accettato: l'inizializzatore gira lì.
- [Comprensioni in un inizializzatore] → come in un metodo, la variabile del `for each` deve essere
  dichiarata nel contesto corrente, cioè il frame del metodo nascosto; oggi doveva essere un membro.
- [Il blocco `with` nei corpi di classe (`classcmd ::= WITH expr EOL ...`)] → incompleto; i `var`
  dentro seguono la stessa regola.
