# Design: quantificatori `all` ed `exists`

## Context

- `purefunctions.cpl` §15.1 ha deciso la forma A: `all v in a : p`, `all int i := 0 to n : p`,
  `exists ...`. `all` ed `exists` sono predicati, non cicli: cortocircuito come `and`/`or`, dominio
  vuoto neutro (`true` per `all`, `false` per `exists`).
- La change `variabile-nella-testa` ha introdotto le variabili dichiarate nella testa dei cicli:
  - `testa_var ::= type ID`: riserva il nome nascosto ed emette `BLOCK_VAR v.<n>` + `POP`;
  - `testa_nome ::= ID`;
  - `foreachVariabili`: entrambe le variabili o nessuna, con l'errore delle forme miste;
  - attivazione delle variabili in `foreachTesta`, dopo la collezione;
  - `forTesta`/`forVariabile` per il `for`;
  - blocco di testa aperto da `bloccoApri` e chiuso da `foreachFine`.
- Le espressioni logiche sono a livelli nella grammatica (`lexpr` per `implies`, `oexpr` per `or`,
  `lexpra` per `and`, `rexpr` per i confronti). Il secondo operando di `implies` è `lexpr`, quindi si
  estende a destra.
- `IF_FALSE` dà già `the condition is not a bool: <v>` per ogni costrutto (`condizioneNonBool`).

## Goals / Non-Goals

**Goals:** le due forme (collezione, intervallo) come da specs; nessun pcode nuovo; nessun costo per
i programmi senza quantificatori; `verify` che non si ferma.

**Non-Goals:**
- il dominio tipo (`all point z : ...`), che non è eseguibile e servirà solo a `verify`;
- tradurre i quantificatori in formule SMT (servono array e contenitori nel modello di `verify`,
  §15.4);
- i predicati di libreria (§15.2) e `old` che fotografa il contenuto (§15.3);
- la forma parallela `v : w in A : B` delle dict comprehension;
- il tipo facoltativo: in un predicato la variabile è sempre nuova, quindi il tipo si scrive sempre
  (regola di `variabile-nella-testa`: un tipo nella testa dichiara). Questo cambia §15.1, che lo dava
  facoltativo; il paragrafo va aggiornato.

## Decisions

### D1. Grammatica: un prefisso di `lexpr`

```
lexpr       ::= quant_testa lexpr.                         fine: esito, etichette, foreachFine
quant_testa ::= quant_in expr COLON.                       collezione: FOREACH_INIT, variabili attive
quant_testa ::= quant_da expr TO expr [STEP expr] COLON.   intervallo: FOR_TO, variabile attiva
quant_testa ::= quant_da expr DOWNTO expr [STEP expr] COLON.
quant_in    ::= quant_q testa_var IN
              | quant_q testa_var COMMA testa_var IN
              | quant_q testa_var COMMA testa_nome IN      errore delle forme miste
              | quant_q testa_nome COMMA testa_var IN.
quant_da    ::= quant_q testa_var ASSIGN.
quant_q     ::= ALL | EXISTS.                              apre il blocco di testa
```

Provato con lemon su una copia della grammatica: nessun conflitto, né nella forma in linea né in
quella divisa. Il predicato è `lexpr`, il livello più basso. Così si estende a destra come il secondo
operando di `implies`, e `x implies all ...` funziona senza parentesi. Come operando di `and`, `or` o di
un confronto serve la parentesi (`fact ::= LPAR expr RPAR`). Una testa senza tipo (`all v in a`) è un
errore di sintassi: dopo `quant_q` un `ID` seguito da `IN` non ha una regola.

`quant_q` apre il blocco di testa **prima** del tipo. `testa_var` riserva la variabile ed emette
`BLOCK_VAR` prima della collezione o degli estremi, che quindi non la vedono. La testa la attiva dopo
la collezione o dopo gli estremi, e la chiusura del blocco la toglie. Sono le funzioni esistenti
(`foreachVariabili`, `foreachTesta`, `forVariabile`, `bloccoAttiva`, `foreachFine`). Il predicato si
compila **dopo** la testa, quindi, a differenza delle comprehension, non c'è niente da riscrivere.

Alternativa scartata: metterlo in `fact` (operando di qualunque operatore). La regola `fact ::= ALL
... COLON expr` va in conflitto con ogni operatore binario che segue il predicato: dove finisce?
Serve la regola "fino in fondo" di `lexpr`.

### D2. P-code: il ciclo del `for each` o del `for`, con due uscite

Collezione (`all`):
```
<T> BLOCK_VAR v.<n>  POP            [<U> BLOCK_VAR k.<m>  POP]
<collezione>  FOREACH_INIT  FOREACH_VAR v.<n>  [FOREACH_KEY k.<m>]
LABEL Lt  FOREACH_NEXT Lfine
<predicato>  IF_FALSE Lno  GOTO Lt
LABEL Lno   POP  FALSE  GOTO Lesito
LABEL Lfine POP  TRUE
LABEL Lesito
```
`exists` scambia i ruoli: `<predicato> IF_FALSE Lt`, poi `POP TRUE GOTO Lesito` (trovato), e a
`Lfine` `POP FALSE`. Ogni `POP` toglie l'iteratore. Intervallo: `<T> BLOCK_VAR i.<n> POP`, gli estremi e
il passo (`INT_CONST ±1` se manca), `FOR_TO`/`FOR_DOWNTO i.<n>`, `LABEL Lt LOAD_LOCAL i.<n> FOR_TEST
Lfine`, il predicato, `IF_FALSE Lno` (o `Lsi` per `exists`), `FOR_NEXT i.<n> GOTO Lt`. Le uscite fanno
`POP POP`: fine e passo.

- **Cortocircuito:** l'uscita anticipata salta fuori dal ciclo; il predicato degli elementi
  successivi non si valuta.
- **Non bool:** `IF_FALSE` dà il messaggio comune, sulla riga del predicato.
- **Valore a ogni giro:** `FOREACH_NEXT`/`FOR_TO`/`FOR_NEXT` assegnano con le regole di `STORE`
  (promozione, `--typecheck` con `nomeVisibile`).
- **Eccezioni:** un errore nel predicato lascia l'iteratore sulla pila, che il `try` tronca come
  sempre.

Alternativa scartata: pcode dedicati (`ALL_NEXT`, ...). Non serve niente che il `for each` e il `for`
non abbiano già, e un pcode nuovo andrebbe anche in `verify`.

### D3. verify

I pcode sono tutti modellati, e lo schema è quello di una comprehension: un ciclo dentro
un'espressione, con la pila non vuota. Il `GOTO Lt` all'indietro fa della `LABEL Lt` la testa di un
ciclo. Lì le variabili scritte diventano qualunque e il percorso è approssimato, quindi l'esito è un
bool approssimato. La variabile ha il valore del tipo dichiarato a ogni giro (`FOREACH_NEXT`, change
`variabile-nella-testa`). Per l'intervallo `FOR_TEST` dà `i <= fine` nel predicato.

Il primo compito di `verify` è un caso di prova. Se un pcode dentro un'espressione con la pila non
vuota manca (per esempio `FOR_TO` dentro un'espressione, mai visto finora), si aggiunge il modello.

### D4. Parole riservate

`all` ed `exists` in `getTokenCodeFromString` e in `testiToken[]` (`reserved word 'all'`; l'hint
esistente dice che non si possono usare come nomi). Nessun fixture né sorgente le usa come nomi:
controllato con `grep -w`. Non vanno in `tracciaBlocchi`, perché non hanno un `end`.

## Risks / Trade-offs

- [Il predicato "fino in fondo" sorprende: `all ... : p and q` quantifica `p and q`] → è la scelta di
  §15.1 e di `implies`; documentata con lo scenario e con l'esempio fra parentesi.
- [`FOR_TO` e `FOR_NEXT` in un'espressione: il `for` finora era solo un'istruzione] → il fixture prova
  un intervallo dentro `pre`/`post`/`if` e annidato; `verify` ha un caso.
- [Il blocco di testa nel `post` di una funzione o di un `begin`] → i blocchi sono solo nel
  compilatore e si chiudono prima della fine dell'espressione; il `post` spostato in fondo porta con
  sé `BLOCK_VAR` e ciclo. Un caso nel fixture.
- [**BREAKING** `all`/`exists` riservate] → nessun uso nel repository; l'hint della parola riservata
  spiega l'errore.

## Migration Plan

Nessuna: i programmi senza quantificatori hanno lo stesso p-code (controllato con `cmp`). Non ci sono
pcode nuovi, quindi l'intestazione resta `#cpl20.0.1`.
