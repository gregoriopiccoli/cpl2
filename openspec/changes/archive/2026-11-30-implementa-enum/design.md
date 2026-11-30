# Design

## Context

Motivazione: `proposal.md`; comportamento: `specs/enum-types/spec.md` e i delta di
`switch-statement` e `foreach-statement`.

- Grammatica: `cmd ::= enum EOL.` e `classcmd ::= enum EOL.` esistono; `enum ::= ENUM ID
  enum_list.` emette solo `COMMENT "da fare enum ..."` e butta i nomi.
- Un tipo con nome utente compila a `btype ::= dottedid` (`LOAD alfa` / `LOADX`): il tipo e'
  l'oggetto che il nome vale a runtime. `tipoCompatibile` e `tipoIs` riconoscono i tipi
  base, array/dict/tuple, proc/func, unioni e `not`; per ogni altro tipo (le classi)
  `tipoCompatibile` accetta tutto.
- `pcodeClass` dichiara la classe con `context->add(nome, c, c)` nel contesto corrente (il
  modulo, o la classe in costruzione per le classi annidate); nel corpo di classe il
  contesto e' la classe, e `expandBaseClasses` copia i membri nelle derivate.
- `EQ`/`NE`/`LT`... chiamano i virtuali `eq`/`ne`/`lt`... del primo operando; `CASE`
  confronta `typeid` e `eq`.
- `for each`: `nuovoIter()` crea l'iteratore per tipo; `tupleIter::haChiave()` e' `false` e
  `FOREACH_KEY` lo rifiuta.
- Il compilatore dichiara i nomi nello scope con `scopeDichiara` (posizioni del modulo,
  membri della classe per i nomi bloccati).

## Goals / Non-Goals

**Goals:**
- Riusare `LOADX` (lettura `alfa.a1`), `checkTipo`/`tipoCompatibile` (`--typecheck`),
  `tipoIs`, `CASE` e `FOREACH_*` senza pcode nuovi oltre a `ENUM`.
- Valori unici per identita': confronto e `case` per puntatore, nessuna allocazione dopo la
  dichiarazione.

**Non-Goals:**
- Controllo di tipo nel compilatore; ordinale; enum come chiave identitaria dei dict.

## Decisions

### D1. Un pcode `ENUM` con tutti i nomi nell'operando

`ENUM alfa a1 a2 a3` (125): operando come `CLASSUSE`, nomi separati da spazio internati al
caricamento. L'exec crea l'`enumType`, controlla i duplicati (`domain_error`
`enum gamma: valore g1 ripetuto`) e dichiara il nome con `context->add(nome, tipoNil, e)`
(senza tipo dichiarato: con tipo `e` il controllo rifiuterebbe l'enum stessa). Dichiarare in
`context` copre modulo e corpo di classe con la stessa riga di codice, come `pcodeClass`.

Alternativa scartata: `STR_CONST` per ogni valore + `ENUM n` + `VAR_STORE alfa`. Piu' pcode
per riga, e `VAR_STORE` vuole un tipo sulla pila; la dichiarazione resterebbe una variabile
riassegnabile come le altre senza vantaggi.

### D2. Rappresentazione: `enumType` ed `enumVal`

- `enumType : obj` — nome (internato), `vector<enumVal*>` in ordine, mappa nome -> indice.
  `print()` = nome (`alfa`, cosi' i messaggi di `--typecheck` dicono `tipo alfa`);
  `load(n)` = il valore o `domain_error("name 'a4' not found in enum alfa")`; `store` =
  `domain_error("enum alfa: i valori non si assegnano")`; `contestoPosizionale()` resta
  `nullptr` (niente inline cache: `LOADX` va per nome, una ricerca in una mappa piccola).
  `trace` dei valori.
- `enumVal : obj` — puntatore all'`enumType` e nome. `print()` = `alfa.a1`;
  `eq`/`ne` per identita' (`theTrue`/`theFalse`, mai eccezioni, anche con `nil` o altri
  tipi); `lt`/`le`/`ge`/`gt` = `domain_error("enum: solo = e <> sono ammessi")`; aritmetica e
  `not` restano quelli di `obj` (errore). `trace` del tipo.

I valori sono creati una volta in `ENUM` e raggiungibili dal tipo, che e' raggiungibile dal
contesto che lo dichiara.

### D3. Tipi, `is`, iterazione

- `tipoCompatibile`: ramo `enumType` prima del `return true` finale — vero se il valore e'
  un `enumVal` di quel tipo (il `nil` e `not` sono gia' gestiti prima). Unioni e `not`
  funzionano senza altro codice; `adattaTipo` non cambia (un'enum non accetta la sonda float).
- `tipoIs`: stesso ramo (il `nil` e' gia' `false` per ogni tipo che non sia `any`).
- `nuovoIter`: `enumIter` come `tupleIter` (`haChiave()` false), sui valori in ordine.

### D4. Compilatore

- `%type enum_list {char*}`: accumula `"a1 a2 a3"` (stringa allocata, liberata
  nell'azione di `enum`). `enum ::= ENUM ID(n) enum_list(L).` emette
  `ENUM "<n> <L>"` e `scopeDichiara(sState,n)` — il nome entra nello scope del modulo (con
  posizione, quindi `LOAD_LOCAL`/`LOAD_MODULE` funzionano) o tra i membri della classe.
- `case_const ::= dottedid DOT ID(v). {emit_s(P_LOADX,v);}`: almeno un punto, quindi `case x`
  resta un errore di sintassi; `dottedid` emette gia' `emitLoadNome` + `LOADX`.
  `lemon` deve restare senza conflitti.
- Un'enum in un metodo/func: `enum` non e' uno `stm`, quindi resta possibile solo al livello
  del modulo e nel corpo di classe (come oggi).

### D5. Tipi dei parametri: superlevel del procParm e ripristino del contesto

Emerso implementando (scenario `proc p(alfa x)`): `procObj::procObj` esegue la lista dei
parametri con `i.context=prm`, e `procParm` nasce con il superlevel di default (i builtin),
quindi `LOAD Px`/`LOAD alfa` fallisce per qualunque tipo utente; l'eccezione esce da `i.run()`
senza ripristinare `i.context`, e il rapporto d'errore finisce in un segfault. Correzione:
`procParm` riceve come superlevel il contesto che dichiara la func/proc (`i.context`), e il
ripristino di `i.context` avviene anche su eccezione (try/catch che ripristina e rilancia).
Il `procParm` contiene solo i parametri e non e' usato per le ricerche durante le chiamate
(i frame sono separati), quindi il superlevel cambia solo la valutazione dei tipi e dei
default dei parametri, che ora vedono il modulo come ogni altra espressione.

## Risks / Trade-offs

- [`case_const ::= dottedid DOT ID` crea conflitti LALR] -> verificato al task 3.1; in
  alternativa `case_const ::= ID DOT ID` (copre `alfa.a1`, non `C.colore.rosso`).
- [Due enum con lo stesso nome in moduli diversi stampano uguale (`alfa.a1`) ma sono diverse]
  -> accettato; `=` le distingue.
- [Una chiave di dict con un valore enum diventa la stringa `alfa.a1`] -> comportamento
  attuale dei dict per ogni chiave; fuori perimetro.
- [L'enum in una classe usata da un metodo come nome nudo e' un membro: non viene bloccata;
  usata dal modulo e' un nome di modulo come gli altri] -> nessuna regola nuova.

## Migration Plan

I `.pcd` vecchi contengono al posto di ogni `enum` un `COMMENT`: continuano a girare come
prima (il nome non esiste). Ricompilando, il nome esiste.
