# Design: le costanti del modulo nelle funzioni

## Context

Vedi proposal.md - Why. Oggi in `verify.cpp`:

- l'unità del modulo gira per prima e lascia alle funzioni solo tabelle di **tipi** (`tipiModulo`,
  `valoriModulo`, `clsModulo`, `tsModulo`) e le istanziazioni (`istModulo`, filtrate da
  `argomentiPortabili`, perché ogni unità ha il suo contesto SMT e un termine dell'unità del modulo
  non esiste nelle altre);
- `P_CONST` marca `cost` sulla `Var` dell'unità corrente: nel modulo basta, `effetti()` e `havoc()`
  non toccano le costanti;
- in una funzione `leggiModulo(n)` (`LOAD_MODULE`) crea lo slot `m:<n>` con `nuovoVar(x, x.tv)`, un
  valore qualunque del tipo, approssimato, e lo aggiunge a `ingressi`; `effetti()` e `havoc()`
  cancellano gli slot `m:` (la prossima lettura ne crea uno nuovo);
- `P_LOAD` in una funzione di un nome che solo il modulo dichiara dà un valore ignoto approssimato.

## Goals / Non-Goals

**Goals:** il valore noto di una costante raggiunge le funzioni, con le stesse garanzie di
`proved`/`refuted` degli altri valori.

**Non-Goals:** contenitori costanti (lunghezza, elementi: il const profondo non è modellato), istanze,
valori calcolati non letterali, costanti di altri moduli (`q.k`, `from q import k`), il valore di un
`float` (solo il genere: `verify` non modella i float).

## Decisions

### D1. Il valore si cattura a `CONST`, nell'unità del modulo

In `P_CONST` con `!funzione`, se la `Var` esiste, il suo tipo dichiarato non è `T_UNK` (esclude i
`with`, il cui predicato esegue codice) e il valore è **portabile**, lo si copia in una nuova tabella
`costModulo[n]` (svuotata con le altre in `riassunti()`). Portabile (`valorePortabile`, accanto ad
`argomentiPortabili`):

- non `approx`;
- tag `"0"`; oppure tag `"1"` con `interoLetterale(i)`; oppure tag `"2"` con `b` `true`/`false`;
- oppure tag `"3"`, `esatta`, `di` uno fra `#str`, `#float`, `#date`, `#datetime`, `#clocktime`; di
  una stringa si tengono `haTesto`/`testo` se ci sono.

Si salva un valore ripulito (niente `id`, `elementi`, `dich`, `ric`, `func`): un `id` è un nome
dell'unità del modulo. Alternativa scartata: ricalcolare l'espressione della costante in ogni unità
(rieseguire il p-code tra `LINE` e `VAR_STORE`): costoso, e con chiamate darebbe comunque un valore
ignoto.

**Perché la lettura vede proprio quel valore**: `LOAD_MODULE`/`LOAD` di `zzz` riescono solo se lo
slot è dichiarato; prima della dichiarazione la lettura è `name not found`, un errore precedente che
non conta come violazione. Fra `VAR_STORE` e `CONST` non gira codice (i tipi `with` sono esclusi), e
dopo `CONST` nessuno scrive il nome (invariante del compilatore e controlli per nome
dell'interprete). Un `.pcd` 0.0.2 ha il const superficiale: irrilevante per valori non contenitori.

### D2. La lettura in una funzione

In `leggiModulo(n)`, con `costModulo` che ha `n` e prima di costruire `nuovoVar`: la `Var` `m:<n>`
prende `cost=true` e come valore la copia portabile, con un `id` nuovo dell'unità (`vOpacoDi` per il
tag 3, così le applicazioni delle func pure funzionano); niente `ingressi.push_back`. Non è
approssimato: un obbligo che ne dipende può essere `refuted`.

### D3. Gli effetti non toccano gli slot `m:` costanti

`effetti()` e `havoc()` cancellano oggi ogni `m:`: si salta quello con `cost`. Così la stessa
costante ha lo stesso `id` per tutta l'unità (meno valori distinti nelle applicazioni pure).

### D4. Le letture per nome

- In una func/proc (non metodo) `P_LOAD` di un nome che la funzione non dichiara e che è in
  `costModulo` usa `leggiModulo(n)`: una func dichiarata prima della costante la legge per nome, e
  quando la lettura riesce la costante è già dichiarata (D1).
- In un metodo, solo se la classe dell'unità (`Unita::classe`) ha il nome fra i suoi `CLASSUSE`
  (`InfoClasse`, letti da `leggiClassi`): l'interprete rifiuta a `ENDCLASS` ogni classe della
  gerarchia con un membro di quel nome, e `verify` ha l'obbligo `class C` per lo stesso caso. Senza
  `CLASSUSE` (un `.pcd` vecchio, una classe generica) resta il comportamento di oggi. Alternativa
  scartata: guardare solo la tabella dei membri, che non vede le classi derivate.

## Risks / Trade-offs

- [Un `.ver` cambia] → molti `not proved` diventano `proved` o `refuted`: confronto vecchio/nuovo
  `verify` su tutte le fixture, e ogni nuova confutazione con ingressi eseguita in
  `controesempi.cpl` con l'interprete prima di rigenerare.
- [Un valore portabile sbagliato renderebbe falso un `proved`] → la regola è restrittiva (solo
  valori non approssimati con termini letterali o genere esatto) e il test copre i casi di confine:
  costante calcolata, tipo `with`, func dichiarata prima della costante, metodo senza `CLASSUSE`.
- [Il modulo con un errore certo prima di `CONST`] → dopo un errore certo il valore dello slot è
  "un valore qualunque del tipo", approssimato: non portabile, nessuna cattura.
