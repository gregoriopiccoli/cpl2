# Design

## Context

`invariant_stm ::= INVARIANT expr` (in `classcmd` e in `stm`) emette `COMMENT "da fare invariant
..."`, che a runtime e' `pcode not implemented`. I pezzi da riusare ci sono gia':
- le condizioni dei `with` di classe (change stati-classi): una funzione nascosta `with.<k>` compilata
  come il corpo di un metodo (`withClasseApri`/`withClasseTesta`), un pcode che la registra
  (`CLASS_WITH`), `cercaStati()` a `ENDCLASS`, la valutazione con `statoVale` (chiamata sullo stack
  come `eseguiInizializzatori`);
- la testa di un corpo (`testaCorpo` in `passaToken`: i `pre` solo in testa, chiusa dalla prima
  istruzione che non e' un `pre`/`post`) e lo spostamento del p-code con `emit_rotate` (i `post`,
  `contrattiChiudi`; `riscriviCoda` per i nomi delle variabili di blocco, change blocco-begin);
- `ASSERT`/`PRE`/`POST`/`ASSUME`: `pcodeAssert` con un altro `code`, operando 1 o 2 (messaggio);
- il contesto puro delle condizioni (`contrattoApri`, flag `P` nelle chiamate);
- in `verify` le teste dei cicli (`teste`: LABEL raggiunte da un salto all'indietro) dove le
  variabili scritte diventano qualunque.

Decisioni del proprietario (2026-12-19): classe e ciclo, runtime e `verify`; invariante di classe ai
confini pubblici; invariante di ciclo in testa al corpo.

## Goals / Non-Goals

**Goals:**
- Invarianti di classe controllati dopo la costruzione, all'uscita delle chiamate esterne e dopo le
  scritture esterne; ereditati.
- Invarianti di ciclo controllati a ogni valutazione della condizione; in `verify` obblighi induttivi
  e ipotesi alla testa.
- Nessun costo per le classi senza invarianti e per i cicli senza invarianti (callgrind su `fib(22)`,
  ciclo di metodi, ciclo di `o.x :=`).

**Non-Goals:**
- Invarianti di classe in `verify` (D8), invarianti delle interfacce (`<I>`) e loro eredita'.
- `invariant` agganciato a una funzione astratta: sono le leggi (`law`, change leggi-e-test).
- Varianti di terminazione (`decreases`), invarianti di modulo, quantificatori SMT.
- Un controllo all'ingresso dei metodi (scelto: solo all'uscita).

## Decisions

### D1. Grammatica
`invariant_stm ::= invariant_apri expr` e `invariant_apri expr COLON expr` (come `assert`);
`invariant_apri ::= INVARIANT` chiama `contrattoApri` (contesto puro, flag `P`). Restano in `classcmd`
(invariante di classe) e in `stm` (invariante di ciclo). L'azione decide dal contesto: scope di classe
-> D3, testa di un corpo di ciclo aperta -> D2, altrimenti l'errore contato `'invariant' must be at the
start of a loop body or in a class body` (il p-code emesso resta bilanciato e viene scartato con
`emit_tronca`). Dentro un `with` di classe: `an invariant cannot be inside a with`.

### D2. Invariante di ciclo: pcode `INVARIANT` e spostamento prima del test
`INVARIANT 1|2` (158, non in `pcodejump[]`) e' un `pcodeAssert` con `code=P_INVARIANT`: messaggi
`invariant failed`, `invariant: <msg>`, `invariant: the condition is not a bool: <v>`.
- **Testa del corpo** (come `testaCorpo`): i token di `while`/`for`/`for each`/`repeat` aprono nel
  `parserState` una testa di ciclo alla EOL della loro riga; la prima istruzione che non e' un
  `invariant` la chiude; un `invariant` con la testa chiusa e' l'errore di D1. Le azioni di testa dei
  cicli (`while_expr`, `for_head`, `foreach_head`, `repeat_tok`) registrano la posizione del buffer
  dove deve finire il codice (`dopo LABEL Ltest`: prima della condizione del `while`, di `LOAD i
  FOR_TEST`, di `FOREACH_NEXT`; per `repeat` la fine del corpo, prima della condizione di `until`).
- **Spostamento**: alla chiusura della testa, l'intervallo degli invarianti (ognuno con il suo `LINE`)
  si sposta con `emit_rotate` subito dopo `LABEL Ltest`, seguito da un `LINE <riga del ciclo>` cosi'
  che gli errori della condizione restino sulla riga del ciclo. Per `repeat` si sposta alla fine del
  corpo (nell'azione di `until_tok ::= UNTIL`, prima del codice della condizione), seguito dal `LINE`
  della riga di `until`. Senza `riscriviCoda`: come per gli altri cicli l'invariante non vede le
  variabili dichiarate nel corpo (requisito "Cosa vede un invariante di ciclo").
- Le posizioni del buffer tenute dal parser mentre il corpo e' aperto (contratti, comprehension) non
  cadono fra la testa del ciclo e la fine degli invarianti: lo spostamento avviene prima che il corpo
  emetta altro.

### D3. Invariante di classe: funzione nascosta e `CLASS_INVARIANT`
Come la condizione di un `with` di classe: la condizione si compila come il corpo di un metodo
(`withClasseApri`) dentro `ANY_TYPE FUNC invariant.<k> ENDPARM PURE <cond> STORE_RESULT POP ENDFUNC`
(`k` conta gli invarianti della classe da 1; nome puntato: il sorgente non lo scrive, non e' in `Dict`,
non si eredita come membro). Con il messaggio, una seconda funzione `invariant.<k>.m` con `<msg>`
(eseguita solo quando l'invariante e' falso). Poi `CLASS_INVARIANT "<k> <riga>"` (159, `MAX_PCODE`
159): registra `k` e la riga in `classObj`. A `ENDCLASS`, prima di `expandBaseClasses`,
`cercaInvarianti()` prende le funzioni proprie; `calcolaInvarianti()` costruisce la lista
(classe, k) delle basi (ogni classe una volta) e poi della classe stessa, come `inizializzatori`.
`classObj::invariantiValgono(ist, interp)` (`noinline`) chiama ogni funzione come `methFuncObj` sullo
stack (come `statoVale`) e lancia: `<chi>: the invariant of line <n> of <m>.<C> is false`, `<chi>:
invariant: <msg>`, `invariant: the condition is not a bool: <v>` (`<C>` la classe che dichiara
l'invariante, `<chi>` il metodo, il nome della classe per la costruzione, l'attributo per una scrittura).

### D4. Dove si controlla l'invariante di classe
`classObj::haInvarianti` (lista non vuota) e' l'unico test sui percorsi comuni.
- **Costruzione**: `costruisci` e il ramo senza `Init` di `classObj::call`, dopo `Init` (o dopo gli
  inizializzatori), se `haInvarianti`.
- **Uscita di una chiamata esterna**: nella chiamata di un metodo legato (`methObj`/`methFuncObj`,
  il punto in cui `procObj::call` gira su un'istanza): prima della chiamata, se la classe
  dell'istanza `haInvarianti`, si guarda se il chiamante e' interno (`interpreter.context->istanzaThis()
  == inst`); dopo un ritorno normale, se esterno, `invariantiValgono`. Le classi senza invarianti
  pagano un test; va misurato (`procObj::call` e' fragile: AGENTS.md, inlining). Se il test costa,
  va in una sottoclasse del metodo legato creata solo per le classi con invarianti (`legaMetodo`
  sceglie), cosi' che le altre non paghino niente.
- **Scrittura esterna**: a `ENDCLASS` una classe con invarianti marca `FLAG_INVARIANTE` (8) su ogni
  attributo del suo layout (propri ed ereditati). Il test di un byte gia' presente sui flag (`STOREX`
  hit, `instanceObj::storeDirect`) prende il ramo freddo: dopo la scrittura, se lo scrittore non e' un
  metodo della stessa istanza (`interpCorrente->context->istanzaThis() != this`),
  `invariantiValgono` con il nome dell'attributo. `STORE_INIT` (inizializzatori) non controlla: lo fa
  la costruzione. Una scrittura interna in una classe con invarianti paga il ramo freddo (il confronto
  dell'istanza), le altre classi niente.

### D5. Rientro
Un metodo `a.m` che chiama `b.n` che richiama `a.p` dall'esterno di `a` (il chiamante di `a.p` e' un
metodo di `b`) controlla l'invariante di `a` all'uscita di `a.p`, anche se `a.m` lo ripristinerebbe
dopo. E' la regola dei confini pubblici presa alla lettera; documentato come limite.

### D6. Eredita' e ridefinizioni
Gli invarianti delle basi valgono nella derivata (D3); una derivata ne aggiunge, non ne toglie. I
metodi ereditati eseguiti su un'istanza derivata controllano gli invarianti della classe
dell'istanza. Nessuna regola sui metodi ridefiniti.

### D7. P-code e versioni
Due pcode nuovi, nessun formato cambiato: `PCODE_VERSIONE` resta. Un `.pcd` vecchio con `invariant`
contiene `COMMENT` e si ferma come prima. Un sorgente senza `invariant` compila nello stesso p-code.

### D8. `verify`
- `INVARIANT` in una testa di ciclo (`teste`): al primo arrivo sulla LABEL, il segmento degli
  invarianti (dalla LABEL all'ultimo `INVARIANT` consecutivo) si esegue sullo stato d'ingresso con
  `INVARIANT` come **obbligo** `invariant`; poi le variabili scritte diventano qualunque e il segmento
  si riesegue con `INVARIANT` come **ipotesi**. A ogni salto all'indietro verso quella LABEL il
  segmento si esegue sullo stato del salto come obbligo, poi il percorso finisce. E' l'induzione: i
  `proved` restano corretti (il percorso dopo la testa e' approssimato come oggi, ma ora vincolato).
- `INVARIANT` altrove (`repeat`, il cui invariante sta prima di `until` e non alla LABEL): un obbligo
  `invariant` seguito dall'ipotesi, come `assert`.
- Invarianti di classe: nessun obbligo nuovo. Gli attributi sono opachi per `verify` (`LOADX`/
  `STOREX`): ipotesi all'ingresso dei metodi e obblighi all'uscita resterebbero quasi sempre `not
  proved`, solo rumore. `CLASS_INVARIANT` e' un no-op, `invariant.<k>` un'unita' come `with.<k>`. Da
  rivedere quando `verify` modellera' gli attributi.

## Risks / Trade-offs

- Il controllo all'uscita dei metodi tocca il percorso delle chiamate (D4): misurare, e se serve la
  sottoclasse del metodo legato.
- Lo spostamento del p-code nei cicli: le posizioni del buffer tenute dal parser (D2) e le righe degli
  errori della condizione; i fixture senza `invariant` devono compilare byte per byte uguali.
- In `for each` alla prima valutazione la variabile del ciclo non ha ancora un elemento: un invariante
  sulla variabile deve accettarlo (spec `loop-invariants`).
- Rientro (D5).
