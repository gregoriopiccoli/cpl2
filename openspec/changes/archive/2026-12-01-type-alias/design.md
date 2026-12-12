# Design

## Context

Motivazione: `proposal.md`; comportamento: `specs/type-alias/spec.md`.

- Grammatica: `cmd ::= typedecl EOL` esiste gia', `typedecl ::= TYPE type ID` oggi emette solo
  `COMMENT "da fare user type ..."`. `type` non compare in `stm` ne' in `classcmd`, quindi la
  dichiarazione e' gia' confinata al livello del modulo.
- Un tipo e' un oggetto runtime del contesto. `btype ::= dottedid` emette
  `emitLoadNome` (`LOAD`/`LOAD_LOCAL`/`LOAD_MODULE`) e `dottedid DOT ID` emette `LOADX`: un
  nome utente diventa il valore che quel nome ha a runtime. E' il meccanismo con cui le
  `enum` funzionano gia' come tipo.
- La dichiarazione di un nome e' `contextObj::add(nome, tipo, valore)`; il tipo dichiarato
  `theNil` significa "nessun tipo" (nessun controllo). `P_VAR`/`P_VAR_STORE` sono il percorso
  di `var`; `ENUM` e' il precedente di un p-code dedicato che dichiara un tipo con
  `context->add(nome, theNil, oggettoTipo)`.
- Il compilatore tiene le posizioni nello scope con `scopeDichiara`; `LOAD_LOCAL`/
  `LOAD_MODULE` usano la posizione solo se lo slot contiene proprio quel nome
  (`slotDichiarato`), altrimenti tornano alla ricerca per nome. Una posizione sbagliata costa
  velocita', non correttezza.

## Goals / Non-Goals

**Goals:**
- Riusare gli oggetti tipo e il percorso di lettura esistenti: nessuna modifica a
  `tipoCompatibile`, `tipoIs` o `adattaTipo`.
- Un solo p-code nuovo; p-code dei sorgenti senza `type` byte per byte identico.
- Uso qualificato tra moduli (`q.int_a`) senza copiare il nome ne' toccare `LOADX`.
- Top-level only, come `enum` prima del change sulle classi.

**Non-Goals:**
- Tipi nominali/distinti, parametrici/generici, raffinati o dipendenti.
- Alias nel corpo di una classe o di una func/proc (richiederebbe `classcmd`/frame layout).
- Protezione del nome: readonly, rifiuto dell'assegnazione, controllo statico nel compilatore.
- Controllo profondo dei contenitori nelle assegnazioni: resta il comportamento di
  `tipoCompatibile` (superficiale), mentre `is` resta profondo.

## Decisions

### D1. Un p-code `TYPEDECL <nome>`

`TYPEDECL` (126, operando internato) consuma l'oggetto tipo in cima allo stack e fa
`context->add(nome, theNil, tipo)`, poi decrementa `sp`. Il tipo non ha tipo dichiarato: e'
solo un valore, cosi' `LOAD` lo restituisce com'e' e tutte le regole esistenti lo trattano
come il tipo che contiene.

Alternative scartate:
- `ANY_TYPE <tipo> VAR_STORE <nome> POP`: nessun p-code nuovo, ma tre istruzioni per riga e un
  listing che descrive l'alias come una variabile (`VAR_STORE`) invece che come una
  dichiarazione di tipo. `ENUM` ha gia' scelto il p-code dedicato per lo stesso motivo.
- Sostituzione a compile time (registrare i p-code del tipo e ricopiarli a ogni uso): non
  funziona tra moduli, perche' il compilatore del modulo importatore non vede il sorgente
  importato; `q.int_a` deve risolversi a runtime.
- `P_VAR <nome>`: dichiarerebbe il nome con tipo = il tipo e valore `nil`, quindi leggere
  `int_a` darebbe `nil`, non il tipo.

### D2. L'alias e' un nome senza tipo che vale l'oggetto tipo

Il nome e' dichiarato con tipo `theNil` e valore l'oggetto tipo. Da qui, senza altro codice:

- `int_a` vale `arrayType(theIntType)`; usarlo come tipo e' il `LOAD` gia' emesso da
  `btype ::= dottedid`;
- `--typecheck` vede il tipo sottostante (l'oggetto), non il nome: regole e messaggi sono
  quelli di `array[int]`;
- `is` riceve lo stesso oggetto tipo e resta profondo;
- `? int_a` stampa `array[int]`, perche' `print()` dell'oggetto tipo non conosce il nome;
- due alias dello stesso tipo sono lo stesso oggetto: indistinguibili.

Conseguenza accettata: il nome e' un nome di modulo come gli altri. Puo' essere riassegnato
(`int_a := 5`) e puo' essere coperto da un locale omonimo in una func; in entrambi i casi
usarlo come tipo smette di funzionare. Non introduciamo una protezione in questo change.

### D3. Compilatore: azione di `typedecl` e scope

L'azione diventa `{emitTipoAlias(sState,value);dispose(&value);}`; l'helper in `parser.c`
emette `emit_s(P_TYPEDECL,nome)` e chiama `scopeDichiara(sState,nome)`. Il p-code del tipo e'
gia' stato emesso prima dell'azione (il tipo e' a sinistra del nome), quindi non serve
`emit_rotate`. `scopeDichiara` da' al nome la posizione del modulo, cosi' gli usi successivi
prendono `LOAD_LOCAL`/`LOAD_MODULE` come gli altri nomi di modulo; gli usi precedenti restano
`LOAD` per nome e funzionano lo stesso.

`typedecl` e' gia' solo un comando di `cmd`: nel corpo di una classe o di una func la riga
`type ...` non ha produzioni e resta un errore di sintassi, senza toccare `classcmd` ne'
`stm`. Nessun conflitto nuovo per `lemon` (la forma della produzione non cambia).

### D4. Moduli e nomi bloccati

`btype ::= dottedid` non cambia: `q.int_a` e' `LOAD q` + `LOADX int_a` e funziona appena il
modulo `q` ha eseguito la sua `TYPEDECL`. Un metodo che usa `int_a` nudo passa da
`emitAccessoNome`, quindi il nome finisce in `usati` e `inserisciClassUse` lo tiene perche' il
modulo lo dichiara: un membro della classe con quel nome e' bloccato, come per ogni altro nome
di modulo. Nessuna regola nuova.

### D5. Errori

- Nome gia' presente: `contextObj::add` chiama `posizioneDi` e lancia
  `name already in context`.
- Uso prima della dichiarazione: `load` arriva ai builtin e lancia `<nome> name not found`.
- Nessun controllo nel compilatore: come per `enum` e `var`, la dichiarazione e' un'operazione
  di runtime, non un fatto statico.

## Risks / Trade-offs

- [`type int with(this>=0) positive` e i tipi dipendenti] -> fuori perimetro (todo n. 4). Oggi
  il predicato viene emesso inline e non conservato: `TYPEDECL` legherebbe il valore del
  predicato invece del tipo, lasciando il tipo sullo stack. Il change non lo implementa ne' lo
  peggiora rispetto a `var int with(...) x`, gia' non funzionante; il todo dei tipi dipendenti
  dovra' occuparsene (e valutare una diagnostica dedicata).
- [Alias coperto da un locale/parametro/campo omonimo: usato come tipo prende quel valore] ->
  conseguenza di risolvere il nome a runtime, come per le enum; documentato, non corretto.
- [Riassegnazione del nome] -> un alias e' un valore; renderlo readonly richiede un flag sullo
  slot o un bit "nome di tipo" nello scope del compilatore. Change separato.
- [Contenitori: `--typecheck` superficiale, `is` profondo] -> limite preesistente di
  `tipoCompatibile`, non dell'alias; la spec fissa solo il comportamento profondo di `is`.
- [`.pcd` nuovo su interprete vecchio] -> `pcode not implemented`, come per ogni p-code nuovo;
  i `.pcd` vecchi continuano a girare.
- [`asm` non si ricostruisce da solo dopo `pcodes.h`] -> `touch asm.c && make`, noto quirk del
  Makefile.

## Migration Plan

Nessun cambio di header (`#cpl20.0.1`): il p-code nuovo e' un'istruzione in piu', non un nuovo
formato. I `.pcd` compilati prima del change contengono `COMMENT` al posto della dichiarazione
e continuano a fallire su `type` come oggi; ricompilando il sorgente l'alias esiste. Non serve
ricompilare le fixture, ma il confronto byte per byte dei `.pcd` senza `type` e' il test di
non-regressione.

## Open Questions

- Se e quando rendere il nome non assegnabile (readonly) o rifiutare `type ... with ...` con
  una diagnostica: entrambe sono decisioni di un change successivo, non cambiano la spec ne'
  l'approccio di questo.
