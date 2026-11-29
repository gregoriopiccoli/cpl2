# Design

## Context

Vedi proposal.md per il perche'. Stato attuale rilevante:

- Il compilatore non ha tabella dei simboli: `ref ::= ID`, `dottedid ::= ID` e `for_head`
  emettono `LOAD <nome>`, `aexpr ::= ID ASSIGN expr` emette `STORE <nome>`. `parserState`
  (`parser.c`) ha solo `labelCnt`, `errors`, `lineNo`; le azioni lo vedono come `sState`.
- A runtime il frame di una chiamata (`procVars`/`funcVars`/`methVars`/`methFuncVars`) riceve
  i nomi in quest'ordine: i parametri (`initParms`, posizione j = parametro j), poi ogni
  dichiarazione **eseguita** dal corpo: `VAR`, `VAR_STORE`, `PROC`/`FUNC` (`makeProcOrFunc`),
  `CLASS`, `IMPORT` (first-wins: un nome gia' presente non viene aggiunto).
- Un `var` eseguito due volte (dentro un ciclo) e' gia' oggi un errore (`name already in
  context`), quindi in pratica l'ordine di esecuzione delle dichiarazioni coincide con quello
  del testo, salvo i rami `if`/`switch` non eseguiti.
- `pcode` ha un solo campo intero (`value`); `interningpcode` ci mette il nome internato.
- `run()` ha il percorso veloce `pcodejump[]` con `p_load` per `LOAD`.
- `contextObj` (change precedente) espone `dimensione()`, `nomeSlot(pos)`, `slot(pos)` e
  `storeSlot(pos,v)`, tutti non virtuali.

## Goals / Non-Goals

**Goals:**
- Leggere e scrivere i locali di func/proc/metodi senza ricerca in hash map nel caso normale.
- Correttezza indipendente dall'esattezza delle posizioni calcolate dal compilatore.
- Modifica minima del compilatore: una tabella di scope, nessuna seconda passata.

**Non-Goals:**
- Frame pre-dimensionati / hoisting dei nomi (eliminerebbe il controllo, non serve ora).
- Accessi posizionali al modulo, ai campi, a `for`/`for each`.
- Cambi di formato o di intestazione del `.pcd`.

## Decisions

### D1. Nome + posizione con verifica a runtime, invece della sola posizione

`LOAD_LOCAL n 0` controlla `pos < ctx->dimensione() && ctx->nomeSlot(pos)==nome`; se vale
legge `slot(pos)`, altrimenti fa esattamente `ctx->load(nome)`. Poiche' i nomi sono unici
per livello, se il nome e' in quella posizione `load` per nome troverebbe lo stesso slot
(`contextObj`, `methVars`/`methFuncVars` e `instanceObj` cercano prima a questo livello):
l'equivalenza con `LOAD` vale sempre, anche quando il compilatore sbaglia la posizione
(rami non eseguiti, default dei parametri valutati in un altro contesto, costrutti non
contati). Unica eccezione teorica: `classObj::loadDirect` avvolge i metodi in
`unboundMethObj`, ma il compilatore non emette `LOAD_LOCAL` nel corpo di una classe (D3).

Alternativa scartata: sola posizione, fidandosi del compilatore. Richiede frame
pre-dimensionati con tutti i nomi del corpo (hoisting, `purelexical.cpl` 7) e una sentinella
per i non inizializzati: e' il passo successivo, non questo. Il costo del controllo e' un
confronto fra interi in memoria gia' in cache.

### D2. Operando `<nome> <pos>` su una riga

Nel `.pcd` l'operando e' `n 0` (nome, spazio, posizione): un identificatore non contiene
spazi, quindi e' non ambiguo, e `asm` lo stampa e lo riconverte verbatim senza modifiche.
Stessa forma suggerita per `LOADX limite ~0` in `purelexical.cpl` 14.2. In memoria
`pcodeLoadLocal` estende `interningpcode` (nome internato in `value`) con un campo
`int pos`; il percorso veloce lo legge con `static_cast<const pcodeLoadLocal&>(ppp)`.

### D3. Pila di scope nel compilatore

```c
typedef struct scope {
  int funzione;          /* 1 = corpo di func/proc/metodo, 0 = corpo di classe */
  int n, cap;
  char** nomi;           /* nomi del frame, in ordine di posizione */
} scope;
/* in parserState: scope* scopi; int nScopi, capScopi; */
```

Funzioni in `parser.c`:
- `scopeApri(s,funzione)` / `scopeChiudi(s)`
- `scopeDichiara(s,nome)` — aggiunge in coda allo scope in cima se e' un corpo di funzione e
  il nome non c'e' gia'; a livello di modulo o di classe non fa nulla
- `scopePosizione(s,nome)` — posizione nello scope in cima se e' di funzione, altrimenti -1
- `emitLoadNome(s,nome)` / `emitStoreNome(s,nome)` — `LOAD_LOCAL nome pos` se la posizione
  e' >= 0, altrimenti `LOAD`/`STORE`

Ricerca lineare: i corpi hanno pochi nomi. Solo lo scope in cima conta: i locali di un corpo
esterno sono visti da un corpo annidato tramite il `superlevel`, quindi restano `LOAD`.
La pila si libera alla fine di `parse()` per ogni sorgente, anche dopo errori di sintassi
(uno scope rimasto aperto da un errore non deve trapelare nel sorgente successivo).

### D4. Dove si aggancia la grammatica

| regola | azione aggiunta |
|---|---|
| `funcname`, `procname` | `scopeDichiara(nome)` nello scope esterno, poi `scopeApri(1)` |
| `funcdecl`/`procdecl` (`END` e `ABSTRACT`) | `scopeChiudi` |
| `classname` | `scopeDichiara(nome)`, poi `scopeApri(0)` |
| `classdecl` | `scopeChiudi` |
| `pardecl` (tutte le forme), `pardecla` | `scopeDichiara(nome)` |
| `var_list` (4 regole) | `scopeDichiara(nome)` **dopo** l'emissione (l'inizializzatore e' gia' compilato: `var int x := x+1` legge l'`x` esterno) |
| `import` | per ogni importid, `scopeDichiara(ultimo componente)` |
| `ref ::= ID`, `dottedid ::= ID`, `for_head` | `emitLoadNome` |
| `aexpr ::= ID ASSIGN expr` | `emitStoreNome` |

Oggi la grammatica non ammette func/proc/class/import dentro un corpo (`stm` non li
contiene: si compilano con errore di sintassi), quindi in pratica un corpo dichiara solo
parametri e `var`; le azioni su `funcname`/`procname`/`classname`/`importid_list` restano
comunque, cosi' se un giorno verranno ammessi le posizioni saranno gia' contate. `eventname`
apre uno scope "non funzione" (chiuso in `procdecl ::= eventname procparlist`), cosi' i suoi
parametri non finiscono nel frame che lo contiene. L'ordine delle riduzioni LALR segue il testo:
`funcname` si riduce prima dei parametri, i `var` nell'ordine in cui compaiono.
Per `import`, l'`importid_list` va arricchito per ricordare l'ultimo componente di ogni id
(oggi i token vengono liberati in `importid`): basta dichiarare il nome nell'azione di
`importid ::= ID` e sostituirlo in `importid ::= importid DOT ID`, cioe' tenere l'ultimo
componente come valore del non terminale.

### D5. Esecuzione

Nel percorso veloce:

```cpp
p_load_local:{
  const pcodeLoadLocal& l=static_cast<const pcodeLoadLocal&>(ppp);
  int pos=l.getPos();
  obj* v=(pos<context->dimensione() && context->nomeSlot(pos)==l.getIntValue())
         ? context->slot(pos) : context->load(l.getIntValue());
  stack.push_back(v);sp++;
} goto endpcode;
p_store_local: analogo con storeSlot(pos,stack[sp]) / context->store(nome,stack[sp])
```

`exec()` delle due classi fa la stessa cosa (serve senza `RUN_WITH_SWITCH`).

## Risks / Trade-offs

- [Guadagno piccolo su `fib`: per chiamata cambiano solo tre `LOAD n`; il frame si costruisce
  ancora con inserimenti in mappa e `LOAD fib` resta per nome] → misurare e riportare; il
  passo con il guadagno grosso e' il frame pre-dimensionato.
- [Il compilatore dimentica un costrutto che dichiara nomi] → solo piu' lento (D1); i test
  di equivalenza lo coprono.
- [Fixture con p-code atteso nei commenti diventano obsolete] → aggiornarle nel change.
- [Scope lasciati aperti da errori di sintassi] → reset a ogni sorgente (D3).
- [`.pcd` vecchi + interprete nuovo, `.pcd` nuovi + interprete vecchio] → il primo caso
  funziona; il secondo da' `not impl!` sul nuovo pcode (stessa situazione di ogni pcode
  aggiunto finora, nessun cambio di intestazione).

## Migration Plan

Ricompilare i sorgenti per usare i nuovi pcode; nessuna migrazione obbligatoria.
