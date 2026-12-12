# Design: variabile dichiarata nella testa dei cicli

## Context

- Le variabili di blocco (change scope-di-blocco) esistono solo nel compilatore: `variabileDiBlocco()`
  in `parser.c` controlla i conflitti (`already declared in/outside this block`), crea il nome
  nascosto `x.<n>`, lo dichiara nello scope di funzione o di modulo (`scopeDichiara`: ne fissa la
  **posizione**) e registra la coppia nome scritto / nome nascosto nel blocco aperto (`vis`/`nas`),
  da cui `nomeRisolto()` la ritrova. Ritorna `NULL` se non c'è un blocco aperto. A runtime
  `BLOCK_VAR`/`BLOCK_VAR_STORE` dichiarano la variabile e la ridichiarano senza errore al giro dopo.
- `catch (T e)` è il precedente: `catchApri` apre il blocco del ramo e dichiara `e` come variabile di
  blocco.
- Ogni accesso a un nome passa da `emitAccessoNome()` (`LOAD_LOCAL x.1 <pos>`, `LOAD_MODULE`, `LOAD`
  ...), che in un metodo aggiunge i nomi non locali a `usati` della classe (per `CLASSUSE`).
- Il layout dei frame è costruito da `makeProcOrFunc` leggendo i `VAR`/`BLOCK_VAR`/... del corpo in
  **ordine di testo del p-code**; il compilatore assegna le posizioni in **ordine di dichiarazione
  nello scope**. Quando i due ordini divergono `LOAD_LOCAL` ricade sulla ricerca per nome: corretto
  ma più lento.
- In una comprehension l'espressione (`e`, oppure `ke : ve`) si scrive **prima** della testa: il suo
  p-code è già emesso quando il compilatore legge `for each int v`, e l'azione finale lo sposta nel
  ciclo con `emit_rotate(S, H.mark)`.

## Goals / Non-Goals

**Goals:** le forme con il tipo dei tre costrutti come da specs, nessun pcode nuovo, p-code delle
forme senza tipo identico byte per byte, nessun costo a runtime oltre a un `BLOCK_VAR` per
esecuzione del ciclo (non per giro).

**Non-Goals:** cambiare le forme senza tipo; dichiarare nella testa di `while`/`repeat`; tipi
dedotti (`for each v in a` che dichiara se `v` non esiste): la dichiarazione è sempre esplicita.

## Decisions

### D1. La variabile di testa è una variabile di blocco, in un blocco di testa

Con il tipo, la testa apre un **blocco di testa** che avvolge tutto il costrutto (testa, corpo,
`with`) e si chiude con esso: dopo l'`end` del ciclo, o nell'azione finale della comprehension. Il
corpo apre il suo blocco come oggi, dentro: una `var v` nel corpo è quindi `already declared outside
this block`. Le forme senza tipo non aprono il blocco di testa, e il loro p-code non cambia.

Alternativa scartata: dichiarare la variabile nel blocco del corpo. Il blocco del corpo si apre dopo
`FOR_TEST`, quando la variabile deve già esistere, e una comprehension non ha corpo.

### D2. Riservare subito, rendere visibile dopo la collezione

`variabileDiBlocco` si divide in due passi:
- **riserva**, alla testa (`FOR [tipo] ID ASSIGN`, `FOR EACH tipo ID ...`): controlla i conflitti
  (compresi due nomi uguali nella stessa testa), crea il nome nascosto e lo dichiara nello scope, che
  ne fissa la posizione. Emette subito `BLOCK_VAR v.<n>`: il p-code del tipo è appena stato emesso ed
  è in cima alla pila, quindi `BLOCK_VAR` lo consuma e **non serve nessuna rotazione**;
- **attiva**, dopo la collezione (`foreach_src`, `dcompr_src`) o dopo inizio/fine/passo (`for_init`):
  aggiunge la coppia `vis`/`nas` al blocco di testa, e da lì `nomeRisolto` vede la variabile.

Così la collezione e le espressioni del `for` sono compilate senza vedere la variabile (specs:
"la collezione vede il nome esterno"). Il nome nascosto, riservato prima, non è scrivibile dal
sorgente, quindi non può catturare niente. L'ordine di riserva coincide con l'ordine del `BLOCK_VAR`
nel p-code, quindi le posizioni del compilatore e del layout coincidono (D5 per l'eccezione).

A runtime il `BLOCK_VAR` viene eseguito **prima** della collezione: è innocuo, perché la collezione
non può nominare la variabile nascosta.

Alternativa scartata: emettere il tipo e poi spostarlo dopo la collezione con `emit_rotate`. Funziona
ma richiede di marcare l'inizio del tipo e non porta niente.

### D3. Comprehension: riscrivere l'espressione quando entra nel ciclo

L'espressione di una comprehension è già compilata quando si legge la testa, quindi i suoi accessi a
`v` sono stati emessi con il nome scritto (`LOAD v`, `LOAD_MODULE v <pos>` ...). L'azione finale
(`array_compr`, `dict_compr`), invece di ruotare soltanto l'intervallo `[S, inizio testa)`:
1. ne copia il testo, lo porta in fondo con `emit_rotate` e tronca il buffer con `emit_tronca`;
2. lo riemette **riga per riga**, sostituendo nei pcode che accedono a una variabile per nome
   (`LOAD`, `LOAD_LOCAL`, `LOAD_MODULE`, `STORE`, `STORE_LOCAL`, `STORE_MODULE`, `LOADREF`,
   `FOREACH_VAR`, `FOREACH_KEY`) l'operando uguale al nome scritto con il nome nascosto e la sua
   posizione (`LOAD_LOCAL v.<n> <pos>`, `STORE_LOCAL ...`, `LOADREF v.<n>`, `FOREACH_VAR v.<n>`).
   `LOADX`/`STOREX` (membri) e le costanti stringa non si toccano.

La sostituzione per testo è esatta. Prima della testa, `v` nell'espressione poteva indicare solo un
nome esterno, e le specs vogliono che lì indichi la variabile nuova (un nome esterno dello stesso
corpo è già un errore di conflitto; un nome del modulo dentro una funzione viene nascosto). Una
comprehension annidata nell'espressione che dichiara a sua volta `v` ha già riscritto i suoi accessi
con un altro nome nascosto (`v.<k>`), quindi non viene toccata. Una annidata senza tipo che usa `v`
la usa come variabile esistente, cioè proprio quella nuova.

La lunghezza del buffer cambia solo in coda, dopo `S`. Le posizioni registrate prima di `S` (la `S`
di una comprehension esterna, gli intervalli dei `post` e degli inizializzatori, `CLASSUSE`)
restano valide, e nessuna posizione dentro la coda serve più dopo l'azione finale.

Il punto in cui finisce l'espressione si prende con un non terminale marcatore sulla testa
(`for_each ::= FOR EACH`, `emit_pos()`), al posto di `emit_pos()` in `compr_in`/`dcompr_in`/
`dcompr_zip`. Senza tipo il valore è lo stesso di oggi (tra `FOR EACH` e `ARRAY 0` non si emette
niente), con il tipo esclude dalla rotazione il tipo e il `BLOCK_VAR`.

Alternative scartate:
- **lookahead sui token** (leggere fino alla `]` per trovare le teste prima di compilare
  l'espressione): una comprehension può stare su più righe, quindi servirebbe un buffer di token e di
  righe nel parser, molto più invasivo;
- **riferimenti in sospeso con posizioni nel buffer**: le rotazioni delle comprehension annidate
  spostano le posizioni prima che la testa esterna le usi;
- **variabile della comprehension con il nome scritto** (niente nome nascosto): servirebbe togliere
  il nome dal contesto alla fine dell'espressione, e non c'è un meccanismo per farlo.

### D4. Effetti collaterali della compilazione anticipata dell'espressione

- `usati` (`CLASSUSE`): in un metodo, gli accessi a `v` nell'espressione hanno aggiunto `v` ai nomi
  della classe come se fosse un nome del modulo. Alla riscrittura si tolgono le voci `v` aggiunte
  dopo la `S` della comprehension: si salva la lunghezza di `usati` in `lsq`/`lbr`, e
  `elencoAggiungi` non duplica, quindi una voce già presente prima resta.
- I controlli di assegnabilità (`'v' is a constant and cannot be assigned`) fatti sull'espressione
  non si possono disfare: vedi Risks.

### D5. Grammatica

```
for_var       ::= FOR ID ASSIGN                    (oggi)
for_var       ::= FOR type ID ASSIGN               riserva
foreach_in    ::= for_each ID IN | for_each ID COMMA ID IN                       (oggi)
              |   for_each type ID IN | for_each type ID COMMA type ID IN        riserva
              |   for_each type ID COMMA ID IN | for_each ID COMMA type ID IN    errore
dcompr_in / dcompr_zip: le stesse quattro forme con COMMA e con COLON
```

Le forme miste sono regole proprie, non errori di sintassi. L'azione stampa `declare both 'v' and
'k' in the loop head, or neither` alla posizione del nome senza tipo, conta l'errore e prosegue
trattando la testa come se avesse il tipo dove c'è. Il p-code è comunque scartato, perché il codice
d'uscita è diverso da 0.

Dopo `for each`/`for`, un `ID` può essere il nome o l'inizio di un tipo (una classe, un alias,
`a.b`, `a[int]`). Lemon decide dal token successivo: `IN`, `COMMA`, `COLON`, `ASSIGN` indicano il
nome; `ID`, `DOT`, `LSQ`, `!`, `|`, `with` il tipo. Il primo compito è **provarlo con lemon**,
compresi `int!`, `int|str`, `array[int]`, `int with this > 0`, `Classe`, `modulo.Tipo`, prima di
scrivere le azioni. Se ci sono conflitti la decisione torna qui: nessun conflitto è ammesso
(AGENTS.md: lemon esce con 0).

### D6. Posizioni: l'unica divergenza

Se l'espressione di una comprehension con il tipo contiene a sua volta una comprehension con il tipo,
la variabile interna è riservata prima (si legge prima), ma il suo `BLOCK_VAR` finisce nel p-code
**dopo** quello esterno (l'espressione viene ruotata nel ciclo). Le posizioni del compilatore e del
layout del frame allora divergono, e per quelle variabili `LOAD_LOCAL` ricade sulla ricerca per
nome: il risultato è corretto e il costo è solo velocità, in un caso raro. Non si corregge.

### D7. verify

`verify` conosce già `BLOCK_VAR`. Il cambiamento utile è che le variabili scritte da
`FOREACH_VAR`/`FOREACH_KEY` diventano "un valore qualunque **del loro tipo dichiarato**" (oggi:
qualunque), così `for each int! v in a` dà `v` non nil e intero. Se `verify` non ricava già il tipo
dal `BLOCK_VAR` precedente, si aggiunge.

## Risks / Trade-offs

- [Conflitti di lemon tra nome e tipo dopo `for`/`for each`] → prova con lemon come primo compito
  (D5), prima di scrivere le azioni.
- [Un controllo di assegnabilità falso nell'espressione di una comprehension: `[v := 1 for each int v
  in a]` dentro una funzione, con una costante `v` nel modulo, dà `'v' is a constant`] → accettato:
  assegnare la variabile della comprehension dentro la sua espressione non ha senso, e basta
  rinominare. Documentato in AGENTS.md.
- [La riscrittura per testo sbaglia un pcode con nome] → l'elenco dei pcode sostituiti è chiuso e
  scritto in un punto solo; il fixture prova lettura, `@v` e comprehension annidate con e senza tipo,
  con lo stesso nome e con nomi diversi.
- [Un pcode nuovo che porta un nome di variabile, aggiunto in futuro, non viene riscritto] → una riga
  in AGENTS.md accanto a "Adding a p-code".
- [Divergenza delle posizioni, D6] → corretta per costruzione (ricaduta per nome), solo più lenta.

## Migration Plan

Nessuna migrazione: le forme senza tipo restano identiche (controllato con `cmp` sul p-code di tutti
i fixture prima e dopo), e i `.pcd` esistenti girano senza cambiamenti. Nessun pcode nuovo, quindi
nessun cambio dell'intestazione `#cpl20.0.1`.
