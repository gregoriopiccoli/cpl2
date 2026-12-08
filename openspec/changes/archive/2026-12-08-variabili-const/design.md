# Design: variabili const

## Context

Motivazione: `proposal.md`. Requisiti: `specs/constant-variables/spec.md`. L'idea di partenza è in
`purelexical.cpl` §16.2 (`CONST_STORE`, controllo in `contextObj::store`), scritta prima dei
contesti posizionali.

Oggi:
- `vardecl ::= VAR type var_list const local.`, con `const ::= CONST. {emit(P_CONST);}`: `CONST`
  arriva dopo i `VAR_STORE`, senza operando, ed è `pcode not implemented`.
- Le scritture di una variabile passano per due strade:
  - **veloci, per posizione**: `STORE_LOCAL`, `STORE_MODULE`, `STORE_REF_LOCAL` e il colpo di cache
    di `STOREX` vanno dritti a `contextObj::storeSlot(pos)`, che è inline nel percorso caldo;
  - **per nome**: `contextObj::store(intern)` (`STORE`, fallback dei `*_LOCAL`/`*_MODULE`,
    `FOR_TO`/`FOR_DOWNTO`/`FOR_NEXT`, `FOREACH_NEXT`), `STOREX` a cache mancata, `LOADREF`.
- Il compilatore ha una pila di scope (`parser.c`) che conosce ogni nome dichiarato in modulo,
  funzione e blocco, con attributi per nome (`rif` per le referenze). I nomi di `from` sono
  dichiarati nello scope del modulo (`fromid_list`), ma il compilatore non conosce gli attributi
  che hanno nel modulo di origine.

## Goals / Non-Goals

**Goals:**
- Nessun costo sulle scritture veloci: il controllo sta solo dove si paga già una ricerca per nome
  o dove il pcode non è caldo (`STOREX`).
- Ogni scrittura che il compilatore può vedere è rifiutata prima di eseguire.
- Nessun pcode nuovo.

**Non-Goals:**
- Campi di classe costanti, `const` profondo, parametri `const`, `local`.
- Conoscere a compile time le costanti di un altro modulo (servirebbe l'interfaccia dei moduli,
  `purelexical.cpl` §14).

## Decisions

### D1. Sintassi: `const` al posto di `var`

```
vardecl    ::= VAR type var_list local.
vardecl    ::= const_apri type var_list local.
const_apri ::= CONST.                    {constApri(sState);}   -- prima degli ID
```

Via il nonterminale `const` in coda. Il compilatore sa che la lista è costante prima di ridurre
qualunque `ID`, quindi le azioni di `var_list` (`varSenzaValore`, `varInitChiudi`) emettono subito
il p-code giusto e registrano l'attributo nello scope. Il flag si spegne alla riduzione di
`vardecl`. Lemon: 0 conflitti su una copia; l'accettazione va confermata dalla fixture.

*Alternative scartate:* tenere `var ... const` con un `CONST <nome>` per ogni nome dopo la lista
(lascia un buco: in `var int a := 1, b := f() const` la `f()` gira con `a` non ancora costante), o
riscrivere i `VAR_STORE` a posteriori con `emit_pos` (stesso risultato, più lavoro nella grammatica).

### D2. P-code: `VAR_STORE`/`BLOCK_VAR_STORE` + `CONST <nome>`

```
const int a := 1, b := f()  ->  INT_TYPE, INT_CONST 1, VAR_STORE a, CONST a,
                                <f()>, VAR_STORE b, CONST b
```

`CONST` (pcode 80, già definito) prende il nome come operando (internato al caricamento) e segna
come costante la posizione del nome nel contesto corrente. Riusarlo invece di un `CONST_STORE`
evita anche un `BLOCK_CONST_STORE`: dichiarare (`VAR_STORE`, `BLOCK_VAR_STORE x.1`) e marcare
restano due istruzioni distinte, e ogni combinazione funziona. `CONST` non è in `pcodejump[]`.
`makeProcOrFunc` non deve scandirlo: il nome è già nel layout grazie al `VAR_STORE` che lo precede.

### D3. Il flag sta nel `layout`

`struct layout` ottiene un `vector<char> costante` parallelo a `nomi`, che cresce con
`aggiungi`. Il frame di una funzione usa il layout condiviso: `CONST` vi scrive alla prima
chiamata, e le successive riscrivono lo stesso bit (idempotente; stesso nome, stessa posizione).
Moduli e classi hanno il proprio layout.

*Alternativa scartata:* un tipo "costante" che avvolge il tipo dichiarato in `tipi[pos]`.
`tipoSlot` lo leggono `from`, la materializzazione dei membri, le firme e le referenze: il wrapper
arriverebbe ovunque.

Il bit si legge con `costanteSlot(pos)` di `contextObj`. `BLOCK_VAR_STORE` su uno slot già
costante è una dichiarazione (`dichiaraBlocco`), quindi non lo controlla: un nuovo giro di ciclo
ridichiara la costante con il valore nuovo.

### D4. Controlli a runtime, solo fuori dal percorso caldo

```
  contextObj::store(intern)      pos trovata e costante  -> erroreCostante(intern)
  pcodeStoreX                    colpo di cache: controllo del bit prima di storeSlot
                                 (var any m := ...; m.k: stessa riga e posizione, moduli diversi)
                                 cache mancata: passa da store(intern)
  pcodeLoadRef                   slot costante -> @k: a constant cannot be passed by reference
  pcodeFrom                      copia anche il bit (aggiungi + marca)
  storeSlot                      INVARIATO
```

`erroreCostante` è `noinline`/`cold`, come `erroreGiaDichiarato`, per non gonfiare `store`.
`STOREX` non è in `pcodejump[]`: misurato, il controllo sul colpo di cache costa 5 `Ir` per
`STOREX` (circa il 10% del pcode, +0,24% su un ciclo che fa una scrittura qualificata per giro);
un ciclo di sole chiamate di metodo e `fib(22)` restano invariati.

`svuota()` (rilascio di ogni frame) **non** azzera i bit: farlo costava 2-3 `Ir` per chiamata
(misurato). Un bit rimasto vale solo per una posizione del layout proprio riusata dopo `svuota`, e
`aggiungi` lo azzera quando aggiunge un nome nuovo in quella posizione.

### D5. Compilatore: attributo nello scope, errori dove il nome è lessicale

Lo scope registra per ogni nome un attributo "costante" (come `rif`). Gli errori, contati, con la
posizione del nome (`ultimoId`):
- `emitStoreNome`/`aexpr ::= ID ASSIGN expr`: `'k' is a constant and cannot be assigned`;
- `for_init` e `foreachTesta`: la stessa;
- `par_expr ::= AT ID`: `'k' is a constant and cannot be passed by reference`;
- `thismodule.k :=` (`STOREX` dopo `THISMODULE`, con lo scope del modulo): la stessa;
- `varSenzaValore` con il flag acceso: `constant 'k' needs a value`;
- `constApri` dentro uno scope di classe: `const is not allowed in a class body`.

L'invariante che rende sicuro il percorso veloce è questa: **il compilatore non emette mai
`STORE_LOCAL`/`STORE_MODULE`/`STORE_REF_LOCAL` per un nome che potrebbe essere costante**. Le
costanti dichiarate nel sorgente le rifiuta; i nomi di `from` sono l'eccezione (D6).

### D6. I nomi di `from` si scrivono per nome

Il compilatore non sa se un nome importato con `from` è costante nel modulo di origine. Per questo
lo scope marca i nomi di `fromid_list` come "esterni", ed `emitStoreNome` per loro emette `STORE`
(per nome) invece di `STORE_LOCAL`/`STORE_MODULE`, così il controllo di `store()` li copre. Le
letture restano `LOAD_LOCAL`/`LOAD_MODULE`. Costo: una ricerca per nome solo sulle scritture di nomi
importati con `from`, che sono rare. Cambia il p-code solo dei sorgenti che assegnano un nome di
`from`.

*Alternativa scartata:* lasciare `STORE_LOCAL` e controllare in `storeSlot`. Romperebbe il
percorso caldo per tutti.

## Risks / Trade-offs

- [Un percorso di scrittura per posizione non elencato in D4 (oggi o futuro) bypassa il
  controllo] → L'invariante D5/D6 è documentato in `AGENTS.md`: chi aggiunge un pcode di scrittura
  per posizione deve controllare il bit o garantire che il compilatore non lo emetta per una
  costante.
- [Sessione interattiva: un pezzo successivo non vede le costanti dei pezzi precedenti] → Emette
  `STORE` per nome (il nome non è nello scope), quindi lo copre il runtime. Lo scenario della spec
  lo verifica con `repl_test.sh`.
- [Una costante di modulo in un ramo non preso sposta le posizioni dei nomi di modulo successivi
  (già vero per le variabili di blocco)] → I `*_LOCAL` ricadono sulla ricerca per nome, che
  controlla il bit.
- [L'inlining in `run()` e `procObj::call` è fragile] → `storeSlot` non cambia; callgrind su
  `fib(22)` e sul ciclo dei metodi prima e dopo.
- [BREAKING: `var ... const` diventa un errore di sintassi] → Non è mai girata; si aggiornano gli
  esempi in `classi.cpl` e `purelexical.cpl` §16.

## Migration Plan

Nessuna. Un `.pcd` vecchio con `CONST` senza operando (`var ... const`) falliva a runtime con
`pcode not implemented`; ora fallisce a runtime perché il nome vuoto non è dichiarato nel contesto
(`CONST` lo tratta come `name not found`). Nessun programma che girava cambia comportamento.

## Open Questions

- `Dict` elenca le costanti come le altre variabili: resta così finché qualcuno non chiede di
  distinguerle (un eventuale accessore a parte non cambierebbe questa change).
