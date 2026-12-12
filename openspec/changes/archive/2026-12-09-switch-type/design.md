# Design: `switch type`

## Context

- Lo `switch` per valore (`cpl2.gram`, `switch_stm`) lascia il selettore sulla pila. Ogni costante
  di un `case` è `<costante>` + `CASE Lbody` (`pcodeCase`: toglie la costante, salta se è uguale al
  selettore, che resta), poi `GOTO Lnext`. Ogni corpo e l'`else` (implicito se manca) cominciano con
  `POP` e i corpi finiscono con `GOTO Lend`. I rami sono blocchi (`bloccoApri`/`bloccoChiudi`).
- `is` (`pcodeIs`) chiama `staIn(tipo, valore, verifica)` con `regolaIs` e l'interprete corrente
  (`intp`, per i predicati `with`). Con un non-tipo `staIn` lancia `is: <T> is not a type`. Il
  `catch (T e)` usa le stesse regole.
- `verify` modella `IS` per `int`/`int!`/`bool`/`bool!`/`any` (un test sul tag del valore) e rende
  opachi gli altri tipi. `CASE` è un salto condizionato (`salta`) con la condizione di uguaglianza.
- Un tipo nel sorgente (`type` in `cpl2.gram`) compila in p-code che lascia il tipo sulla pila: le
  costanti di tipo, `LOAD` per una classe, un alias o un'enum, `OR_TYPE`, `NOT_TYPE`, `WITH_TYPE`...
  `ENDWITH`.

## Goals / Non-Goals

**Goals:** `switch type` come da specs, con lo stesso schema di p-code dello `switch` (un pcode nuovo
al posto di `CASE`), lo `switch` per valore invariato byte per byte, e `verify` che usa il test di
tipo nei rami.

**Non-Goals:**
- **legare una variabile al valore ristretto** (`case int i`), come nei pattern di altri linguaggi:
  a runtime non serve (i valori portano il loro tipo) e per `verify` basta il fatto sul selettore;
  si può aggiungere dopo senza cambiare questa forma;
- **controllo di esaustività** (un `switch type` su `int|str` senza `case str` né `else`) e **`case`
  irraggiungibili** (dopo `case any`): servono i tipi statici delle espressioni, che il compilatore
  non ha;
- il controllo in compilazione che un `case` sia un tipo: un nome può valere un tipo o no solo a
  runtime (come per `is`).

## Decisions

### D1. Grammatica: una testa e una lista di case propri

```
switch_stm      ::= type_case_list(N) case_else END.                (etichetta di fine, come switch)
type_case_list  ::= SWITCH TYPE expr EOL.
type_case_list  ::= type_case_list type_case_head stm_list.         (bloccoChiudi, GOTO fine, LABEL)
type_case_head  ::= type_case_test EOL.                             (GOTO next, LABEL body, POP, bloccoApri)
type_case_test  ::= CASE case_tipo.
type_case_test  ::= type_case_test COMMA case_tipo.
case_tipo       ::= type.                                           CASE_TYPE <label del ramo>
case_tipo       ::= NIL.                                            NIL, CASE <label del ramo>
```

Le azioni sono quelle dello `switch` per valore, cambia solo il test, e `case_else` è lo stesso
non terminale. `TYPE` dopo `SWITCH` non può cominciare un'espressione, quindi le due teste non
dovrebbero andare in conflitto. Il primo compito è provarlo con lemon, insieme alle forme di tipo
(`int!`, `int|str`, `array[int]`, `int with this > 0`, una classe, `modulo.Tipo`, una firma).

`NIL` non è un tipo nella grammatica (`any` è `theNil` a runtime, quindi `NIL` come tipo vorrebbe
dire `any`), per questo ha una regola sua che emette il test di uguaglianza esistente.

Alternativa scartata: un `case` che accetta sia costanti sia tipi in uno `switch` unico, deciso a
runtime dal valore del `case`. Mescola due semantiche nello stesso costrutto, e `case nil` sarebbe
ambiguo.

### D2. Il pcode `CASE_TYPE`

`CASE_TYPE <label>`: legge il tipo in cima alla pila e il selettore sotto, toglie il tipo, e salta
alla label se `staIn(tipo, selettore, verifica)` con `regolaIs` e `intp = &interpreter`, come
`pcodeIs`. Il selettore resta sulla pila. Il numero è il primo libero all'implementazione: 142 se
`blocco-begin` non è ancora stata fatta (prenota 142 e 143), altrimenti 144. Va fuori da
`pcodejump[]` e non ha operando di tipo.

Il messaggio per un non-tipo è `switch type: <valore> is not a type`. `staIn` lancia il messaggio di
`is`, quindi `pcodeCaseType` controlla `comeTipo()` (e `theNil`, cioè `any`) prima di chiamarlo,
oppure intercetta l'errore. Si sceglie il controllo prima: è un test su un puntatore, mentre
intercettare un'eccezione costerebbe di più e coprirebbe anche errori diversi.

Attenzione: un tipo alias che vale `any` (`type any a`) è `theNil`, che è un tipo valido. Il controllo
"è un tipo" deve quindi accettare `theNil` come `any`, come fa `staIn`.

Alternativa scartata: compilare `case T` in `DUP, <T>, IS, IF_TRUE Lbody`. `IF_TRUE` non è
implementato e non c'è un `DUP`; in più servirebbero tre pcode per ogni tipo e il messaggio d'errore
sarebbe quello di `is`.

### D3. verify

- `eSalto`: `CASE_TYPE` è un salto, come `CASE`.
- `effetto()`: toglie 1 (il tipo); il selettore resta.
- `passo()`: toglie il tipo `t`, guarda il selettore `s` in cima e salta con la condizione che `IS`
  calcola per `(s, t)`: `tagE(s,1)` per `int`/`int!`, `tagE(s,2)` per `bool`/`bool!`, `true` per
  `any`, altrimenti un booleano fresco con il percorso approssimato e `effetti()`, perché un `with`
  esegue codice. Il ramo che non salta assume la negazione. Si mette in un punto solo, condiviso con
  `IS`.
- Il fatto sulla variabile vale perché i valori di `verify` sono termini: il selettore letto con
  `LOAD_LOCAL v` è lo stesso termine del valore di `v` finché `v` non viene riassegnata.
- `case nil` usa `CASE`, già modellato.

### D4. Diagnostica

Niente di nuovo: `switch` è già nella pila dei blocchi di `tracciaBlocchi`, e `TYPE` ha già il suo testo
in `testiToken[]`. Un errore di sintassi nella lista dei `case` elenca `a type` fra gli attesi grazie
alla sintesi per categorie esistente.

## Risks / Trade-offs

- [Conflitti di lemon fra le due teste o fra i tipi e la virgola della lista] → prova con lemon come
  primo compito; la virgola nei tipi compare solo dentro parentesi (tuple, firme), quindi la lista
  dei `case` non dovrebbe essere ambigua.
- [Il predicato di un tipo `with` in un `case` ha effetti o è costoso] → è la stessa regola di `is`
  (predicato sempre eseguito), documentata; il predicato si esegue solo quando quel `case` viene
  provato.
- [Numero del pcode in conflitto con `blocco-begin`] → si sceglie all'implementazione (D2) e si
  aggiorna `AGENTS.md` con il conteggio.
- [Il p-code dello `switch` per valore cambia per sbaglio] → `cmp` del p-code di tutti i fixture
  prima e dopo.

## Migration Plan

Nessuna: è un'istruzione nuova, `type` era già una parola riservata, i `.pcd` esistenti non cambiano.
Intestazione `#cpl20.0.1` invariata, come per gli altri pcode aggiunti.
