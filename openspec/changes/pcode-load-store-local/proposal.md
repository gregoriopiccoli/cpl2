# Proposal

## Why

Con il change `contesti-vettori-posizionali` ogni nome di un frame ha una posizione stabile,
ma i pcode non la usano ancora: ogni `LOAD n` / `STORE n` dentro una funzione fa una
ricerca in hash map, e un nome che non e' locale paga anche il mancato ritrovamento nel frame
prima di risalire al `superlevel`. `purelexical.cpl` (12.2, 15.2) indica come primo passo
gli accessi posizionali ai locali, dove il compilatore conosce la posizione: e' anche il
punto in cui si spera nel guadagno maggiore (`fib`).

## What Changes

- Due nuovi pcode:
  - `LOAD_LOCAL <nome> <pos>` — legge il nome dal frame corrente in posizione `pos`
  - `STORE_LOCAL <nome> <pos>` — lo assegna (stesse regole di `STORE`: adattamento int ->
    float, check di tipo con `--typecheck`, il valore resta sulla pila)
- Ogni accesso porta **nome e posizione**: a runtime si controlla che in quella posizione del
  contesto corrente ci sia proprio quel nome (un confronto fra interi); se non c'e' si ripiega
  sulla ricerca per nome di `LOAD`/`STORE`. Il risultato e' quindi sempre identico a quello di
  `LOAD`/`STORE`: una posizione sbagliata rallenta, non sbaglia (`purelexical.cpl` 14.2).
- Il compilatore impara a tenere una pila di scope: per ogni func/proc/metodo l'elenco dei nomi
  che il frame ricevera', in ordine (parametri, poi `var`, func/proc/class annidate e simboli
  di `import`, nell'ordine del testo). Dentro il corpo di una func/proc/metodo, un nome nudo
  gia' dichiarato **in quello stesso corpo, prima** dell'uso si compila in
  `LOAD_LOCAL`/`STORE_LOCAL`; tutto il resto resta `LOAD`/`STORE`.
- I due pcode entrano nel percorso veloce `pcodejump[]` dell'interprete.
- `asm` li mostra (`LOAD_LOCAL n 0`) e li riconverte senza modifiche al suo codice oltre alla
  tabella dei nomi.
- **Il p-code generato cambia** per ogni funzione che usa i propri locali: i `.pcd` gia'
  compilati restano validi (i vecchi `LOAD`/`STORE` funzionano come prima), ma ricompilando
  si ottengono i nuovi pcode. Nessun cambio dell'intestazione `#cpl20.0.1`.

Fuori da questo change: `LOAD_MODULE`, layout condiviso / frame pre-dimensionato (hoisting),
inline cache di `LOADX`, accesso posizionale a `for`/`for each` (`FOR_TO`, `FOR_NEXT`,
`FOREACH_*` restano per nome).

## Capabilities

### New Capabilities
- `local-variable-access`: come il compilatore riconosce gli accessi ai nomi locali di
  func/proc/metodi e come l'interprete esegue `LOAD_LOCAL`/`STORE_LOCAL`, con l'equivalenza
  garantita rispetto a `LOAD`/`STORE`.

### Modified Capabilities
(nessuna: `interpreter-contexts` gia' garantisce le posizioni stabili su cui si appoggia questo
change; `type-checking` resta invariata e vale anche per `STORE_LOCAL`)

## Impact

- `pcodes.h`, `pcodes.c`: `P_LOAD_LOCAL` 118, `P_STORE_LOCAL` 119, `MAX_PCODE` 119.
- `parser.c`: pila di scope in `parserState`, funzioni di supporto per dichiarare un nome ed
  emettere un accesso.
- `cpl2.gram`: azioni di `funcname`/`procname` (apre lo scope), `funcdecl`/`procdecl`
  (chiude, anche nella forma `ABSTRACT`), `classname`/`classdecl`, parametri, `var_list`,
  `import`, `ref ::= ID`, `dottedid ::= ID`, `aexpr ::= ID ASSIGN expr`, `for_head`; quindi
  rigenerazione di `cpl2.c`/`cpl2.h`.
- `pcodeinterp.h`, `interpreter.cpp`: classi `pcodeLoadLocal`/`pcodeStoreLocal`,
  `makePCode`, `pcodejump[]`.
- `asm`: va ricompilato (`touch asm.c && make`).
- Test: le fixture che incorporano il p-code atteso nei commenti (es. `test/parm_default.cpl`)
  vanno aggiornate a mano dove compaiono funzioni; `./runtest` deve restare verde.
- Prestazioni: `./interpreter` su `fib(32)` prima e dopo. In `fib` i guadagni sono i tre
  `LOAD n` per chiamata; `LOAD fib` non e' locale e resta per nome, e la costruzione del frame
  (inserimenti in mappa) non cambia: il guadagno atteso e' misurabile ma limitato.
- `AGENTS.md`: sezioni "Adding a p-code"/"Wiring" (nuovi pcode, scope nel compilatore).
