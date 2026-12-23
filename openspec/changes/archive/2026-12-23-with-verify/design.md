# Design

## Context

In `verify.cpp` un tipo `with` diventa `T_UNK` in due punti: `valutaTipi` (tipi di parametri, risultati,
alias: `case P_WITH_TYPE: pila.back()=tipoD(T_UNK)`) e `passo` (tipi sulla pila di una `var`: `case
P_WITH_TYPE: pop(); ... push(vTipo(T_UNK))`). Uno slot `T_UNK` non dà obblighi, prende un valore
qualunque e conta come una chiamata. Un parametro `T_UNK` è un ingresso qualunque, anche `false`. Da
qui vengono i falsi esiti di `pf.cpl`.

Nel p-code il tipo è `<base> [NOT_TYPE] WITH_TYPE <predicato> ENDWITH`. La forma `int! with` è
`INT_TYPE NOT_TYPE WITH_TYPE`, cioè il `!` sta sulla base. Il predicato legge `this` con `LOAD this` e
i nomi del modulo per nome. Lascia un valore sulla pila, e a runtime gira in un contesto che ha il
modulo come `superlevel`.

`verify` sa già eseguire una condizione su un valore: `condizioneUnita` (stati, invarianti di classe)
lancia un `Esec` figlio in `modoLegge` con `this` legato, con un memo per stato e ricevente, e con
`effetti()` nel chiamante se il figlio esegue codice opaco.

## Goals / Non-Goals

**Goals:**
- Base e predicato come ipotesi su parametri, variabili del modulo lette in una funzione e risultati
  di chiamate risolte; come obbligo `type of x` sulle scritture; in `is`/`switch type`.
- Niente più `refuted` con un valore che la base rifiuta.

**Non-Goals:**
- Tipi `with` dentro unioni o contenitori (`array[pos]`, `pos|str`), attributi di tipo `with`, tipi
  `with` di altri moduli, negli argomenti di un generico o nei vincoli: restano `T_UNK`.
- Le costanti del modulo di tipo `with` restano non portabili (requisito esistente); lette in una
  funzione danno però la nuova ipotesi.
- Il sottotipo fra due tipi `with` diversi: per l'interprete sono uguali solo se sono lo stesso
  oggetto, quindi `sottotipoCerto` risponde sì solo se il predicato è lo stesso.

## Decisions

**D1. Rappresentazione.** `TipoS` riceve `int with=-1`: l'indice del `WITH_TYPE` nel `prg` del modulo
corrente. `t`, `cls` e `args` sono quelli della base. `valutaTipi` e `passo` costruiscono il tipo
completo della base e ci mettono `with=k`. `TipoD`/`Val::tipoS` portano il tipo completo, mentre il
`Ty` dello slot (`Var::t`, `Parm::t`) è quello della base. `ugualiTipi` confronta anche `with`;
`sottotipoCerto(S, T)` con `T.with>=0` è vero solo se `S.with==T.with`; `sottotipo3` (vincoli) dà -1.
*Alternativa:* un nuovo `Ty` `T_WITH`. Scartata perché ogni `switch` sul `Ty` andrebbe toccato, e la
base si perderebbe dove serve.

**D2. Il rischio del solo `Ty`.** Molti percorsi controllano lo slot con il solo `Ty` (`vincolo(t,v)`,
`adatta`, `nuovoVar`). Per le **ipotesi** usare la sola base è sicuro: il predicato restringe soltanto.
Per gli **obblighi** no, perché un `proved` sulla sola base sarebbe sbagliato. Quindi ogni punto che
registra `type of x` deve passare dal tipo completo: `controllaTipo1` (già lo riceve), `risultatoAllaFine`,
gli argomenti in `chiamataRisolta`, `scriviAttributo` (lì resta `T_UNK`, D6). Un test lo verifica per
ogni punto di scrittura.

**D3. Valutare il predicato.** `dividiInUnita` crea per ogni `WITH_TYPE` fuori dalle classi un'`Unita`
nascosta `with@<k>` (corpo `[k+1, fineDi[k])`, non verificata come unità, fuori da `unita`).
`predicatoWith(k, v)` segue `condizioneUnita`: un `Esec` figlio in `modoLegge` con la variabile `this`
legata a `v` (costante, come nell'interprete), le variabili del modulo copiate dal chiamante (`m:` in
una funzione, tutte nel codice del modulo). Il valore è la cima della pila alla fine, e vale `tag 2 ∧
b`. Un cammino morto (un errore certo, per esempio `nil > 0`) dà `false`; un'interruzione o la
profondità dà un booleano nuovo approssimato; effetti nel figlio danno `effetti()` nel chiamante e
l'approssimazione. Memo per `(k, idTermine(v), st.stato)`.

**D4. La condizione completa.** `entra(T, v)` con `T.with>=0` è `entraBase ∧ (¬entraBase ∨ pred)`,
cioè `entraBase ∧ pred` valutato solo dove la base accetta. La valutazione del predicato si fa con
l'ipotesi `entraBase` (come `catena` fa con `quando`), così un `nil` che la base `int!` rifiuta non
raggiunge `nil >= 0`. Per una base che ammette nil (`int with this>0`) il predicato gira con `this`
nil, fallisce, e la scrittura è `refuted`, come nell'interprete. La promozione: con una base `float`
il predicato vede il valore già promosso (`adattaS` prima del predicato).

**D5. Ipotesi.** `preparaUnita`: dopo aver creato un parametro di tipo `with`, `assumi(entra(T, v))`.
`leggiModulo` fa lo stesso per una variabile del modulo `with`, la prima volta che la legge nella
versione corrente; `chiamataRisolta` per il risultato `with`. L'ipotesi è assunta, non segnalata
(`proved`, non `proved assuming ...`): `-c` la garantisce, come la base.

**D6. Fuori.** `valutaTipi` dà ancora `T_UNK` per un `with` dentro `OR_TYPE`, `ARRAY_TYPE`,
`DICT_TYPE`, `TUPLE_TYPE`, argomenti di `GENERIC_INST` e vincoli (`completoD` di un argomento con
`with>=0` -> `T_UNK`). `infoAttributo` rifiuta un attributo con `with>=0`. `tipoDiAltroModulo` non
cambia.

**D7. `is` e `switch type`.** `appartieneS` con `T.with>=0`: la base con le regole di `is` e il
predicato, come in D4. Effetti solo se il predicato li ha.

## Risks / Trade-offs

- [Un percorso di obbligo che usa solo il `Ty`] → il task di revisione (D2) e un test per ogni tipo
  di scrittura con un valore che soddisfa la base ma non il predicato.
- [Predicati ricorsivi o costosi] → profondità massima 3 e memo, come per gli stati.
- [`.ver` che cambiano] → `costanti_modulo` (`cinque` letta in una funzione) e `unioni_alias_enum`
  (il `with` è in un'unione: non deve cambiare); vanno rilette riga per riga.
- [Un predicato che legge una variabile del modulo che cambia fra l'ingresso e la scrittura] → si
  valuta nello stato del momento, come l'interprete.
