# Design

## Context

Motivazione: `proposal.md`; comportamento: `specs/this-keyword/spec.md`.

- Il compilatore ha gia' una pila di scope (`SCOPE_MODULO`, `SCOPE_CLASSE`,
  `SCOPE_FUNZIONE`) e `scopeInMetodo()` (funzione subito sopra una classe), usata per i nomi
  bloccati. Il compilatore sa quindi, per ogni `this`, se e' in un metodo, nel corpo di una
  classe o fuori dalle classi.
- `thismodule` (pcode `THISMODULE` 123) esiste e fa gia' tutto cio' che serve fuori dalle
  classi.
- A runtime il frame di un metodo e' un `methVars`/`methFuncVars` con un campo `inst`
  (l'istanza a cui e' legato il `methObj`) e `frameDiMetodo=true`; durante il corpo e'
  `interpreter.context`.
- `this` oggi e' un `ID`: nei predicati `with_type` compila a `LOAD this` (`e.cpl`,
  `dep_types.cpl`, `errori.cpl`, `sanitizedSql.cpl` nella radice; nessuna fixture di `test/`).

## Goals / Non-Goals

**Goals:**
- Decidere istanza / modulo / errore **a compile time**, senza test a runtime sul tipo di
  frame.
- Nessuna modifica al p-code dei sorgenti esistenti (predicati `with` compresi).

**Non-Goals:**
- Ottimizzare `this.x` in un accesso per posizione (resta `LOADX` con inline cache).
- `this` dentro funzioni al volo / closure (non esistono).

## Decisions

### D1. La scelta si fa nel compilatore, con due pcode

Nell'azione di `ref ::= THIS.` (funzione `emitThis()` in `parser.c`):

1. se si e' dentro un predicato `with` di tipo (D3) -> `emitLoadNome(s,"this")`: stesso
   p-code di oggi;
2. se lo scope piu' interno e' una funzione e quello sotto una classe (`scopeInMetodo`) ->
   `THIS` (nuovo, 124);
3. se lo scope piu' interno e' una classe (corpo di classe, parametri di `event`) -> errore:
   `diag("this fuori da un metodo nel corpo di una classe at line %d!\n")`, `errors++`, e si
   emette comunque `THIS` per non sbilanciare la pila del p-code (il `.pcd` di un sorgente con
   errori non arriva a `PCODEEND` e non viene eseguito);
4. altrimenti (modulo, func/proc del modulo) -> `THISMODULE`.

Alternativa scartata: un solo pcode `THIS` che a runtime guarda `frameDiMetodo` e altrimenti
restituisce il modulo. Funzionerebbe, ma sposterebbe a runtime una decisione che il
compilatore conosce gia', non darebbe l'errore nel corpo di classe a compile time e
dipenderebbe dal flag che ogni frame futuro deve impostare correttamente.

### D2. A runtime: l'istanza dal frame del metodo

`contextObj` riceve un virtuale `obj* istanzaThis() const` che restituisce `nullptr`;
`methVars` e `methFuncVars` lo ridefiniscono restituendo `inst`. `pcodeThis::exec` spinge
`interpreter.context->istanzaThis()` e, se e' `nullptr` (p-code scritto a mano, `THIS` fuori
da un metodo), lancia `domain_error("this: non e' dentro un metodo")`. Non va in
`pcodeJump[]`. L'istanza e' gia' tenuta viva dal frame (`trace` di `inst`), e dopo il push
dalla pila.

Alternativa scartata: leggere `inst` con un `dynamic_cast` nel pcode — piu' lento e lega il
pcode alle due classi di frame; il virtuale le lascia libere (e un futuro frame di closure
potra' ridefinirlo).

### D3. Predicati `with` dei tipi: contatore nel parserState

`with_type ::= WITH lexpr.` diventa `with_type ::= with_apri lexpr.` con
`with_apri ::= WITH. {sState->inWithTipo++;}` e l'azione di `with_type` che decrementa.
`emitThis()` controlla `inWithTipo>0` per primo. I `WITH` di `for each`, delle comprehension
e di `classcmd` non toccano il contatore: li' `this` segue le regole normali. Rischio: un
nuovo nonterminale puo' creare conflitti LALR; `lemon` deve chiudere a exit 0 senza conflitti
(`WITH` in posizione di tipo e' in stati diversi da quelli dei filtri).

### D4. Lexer e grammatica

`"this"` -> `TOK_THIS` nel ramo `'t'` di `getTokenCodeFromString`. `ref ::= THIS.` accanto a
`THISMODULE`: lettura (`LOADX`), scrittura (`STOREX`), chiamata e valore vengono dalle regole
esistenti di `ref`. Nessuna regola `THIS ASSIGN`, quindi `this := x` e `var int this` sono
errori di sintassi.

### D5. Nomi bloccati

`this.limite` emette `THIS` + `LOADX limite`: `emitAccessoNome` non vede `limite`, quindi non
entra in `usati` ne' in `CLASSUSE`. Nessun codice, solo un test.

## Risks / Trade-offs

- [`this` riservato rompe sorgenti che lo usano come nome] -> fuori dai predicati `with`
  nessuno lo fa (grep su `test/` e radice); BREAKING segnato nella proposta.
- [Conflitti `lemon` dal nonterminale `with_apri`] -> verificato al task 3.1; in alternativa
  il contatore si puo' alzare nell'azione di un nonterminale gia' presente in testa al tipo.
- [`this.x` nel metodo e' dinamico: trova anche membri aggiunti da una derivata] -> e' la
  semantica voluta per un accesso esplicito all'istanza; i nomi nudi restano lessicali.
- [Un futuro frame che esegue un metodo senza `methVars`/`methFuncVars`] -> deve ridefinire
  `istanzaThis()`; da annotare in `AGENTS.md`.

## Migration Plan

Nessuna: i `.pcd` vecchi non contengono `THIS`; quelli nuovi richiedono l'interprete nuovo.
