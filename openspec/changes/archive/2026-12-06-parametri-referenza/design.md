# Design

## Context

- La grammatica ha già `pardecl ::= type AT ID` (emette `PARM_REF x`) e `ref ::= AT ID` (emette
  `LOADREF nome`); entrambi i pcode cadono in `pcodeNotImpl`.
- I contesti sono posizionali e le posizioni non si spostano mai: contesto + indice è un indirizzo
  stabile di una variabile. I frame vivono in una pila LIFO per tipo: il frame del chiamante esiste
  per tutta la durata della chiamata.
- Il compilatore sa, per ogni nome nudo in un corpo, se è locale (`scopePosizione`) ed emette
  `LOAD_LOCAL`/`STORE_LOCAL` (in `pcodejump[]`, caldi).
- Il binding posizionale è `initParms`: confronta `parmCnt>limite` e manda tutto il resto nei rami
  freddi `noinline` (`initParmsVariadici`, `valoreDefault`); il binding per nome è
  `initParmsPerNome` + `abbinaArgomenti`, freddo. Le chiamate con nomi hanno `CALL 1000000+n` e
  passano da `pcodeCallNamed` -> `callPerNome`.

## Goals / Non-Goals

**Goals:** referenza vera a variabili (locali, modulo, campi), costo zero altrove, passaggio per
posizione e per nome.

**Non-Goals:** referenze a elementi (`@a[i]`) e a membri qualificati (`@o.campo`, `@q1.x`);
copia-in/copia-out; un modo per sapere nel corpo se il parametro è stato passato; parametri per referenza nei built-in e nei
tipi firma scritti (`(int@)`); un parametro per referenza come variabile di ciclo (errore, D7).

## Decisions

### D1. Il valore di una referenza: `refObj{contextObj* ctx; int pos}`
`LOADREF nome` risale la catena dei contesti da quello corrente fino al primo che ha `nome`
dichiarato (`posizioneDi`), materializzando il campo se è un'istanza, e spinge un `refObj` nuovo
(traccia `ctx`). Se lo slot trovato contiene già un `refObj` (il nome è un parametro per referenza)
spinge **quello**: una referenza punta sempre alla variabile originale. Contesti senza slot
assegnabili rispondono `nullptr` a `contestoPosizionale()` (classi, builtin, moduli nativi, enum):
`@<nome>: not a variable`. Il `refObj` non può sopravvivere alla chiamata (D2), quindi `ctx` (un
frame più in basso nella pila, un modulo o un'istanza) è sempre vivo.
*Alternativa:* copia-in/copia-out — scartata (scelta dell'utente: la scrittura deve vedersi subito).

### D2. `@nome` solo negli argomenti: `par_expr ::= AT ID`
Si toglie `ref ::= AT ID` e si aggiunge `par_expr(N) ::= AT ID` (e la forma per nome
`par_expr_named AT ID`) con il **flag dei parametri per nome** (`N=1000001`, `1000002` per nome).
Così ogni chiamata con una referenza è `CALL 1000000+n` e passa già da `callPerNome`: nessuna nuova
codifica di `CALL`, nessun controllo sul percorso posizionale. Una referenza non può finire in una
variabile, in un contenitore o in un risultato. Un `CALL` senza flag con un `LOADREF` (p-code a
mano) legherebbe il `refObj` come valore: lo si accetta come rischio (vedi Risks).

### D3. Accessi nel corpo decisi dal compilatore
La voce di scope del parametro ha un flag "per referenza" (`scopeDichiaraRif`, chiamato dall'azione
di `type AT ID`). `emitAccessoNome` per un nome locale con quel flag emette `LOAD_REF_LOCAL x pos` /
`STORE_REF_LOCAL x pos` (pcode 129/130, non in `pcodejump[]`) al posto di `*_LOCAL`. A runtime:
slot `pos` del frame (con la stessa regola `slotDichiarato` dei `*_LOCAL`, altrimenti per nome), che
contiene il `refObj`; la lettura è `ctx->slot(pos)`, la scrittura `ctx->storeSlot(pos, v)`
(promozione, `--typecheck` della variabile). `LOAD_LOCAL`/`STORE_LOCAL` non cambiano.
*Alternativa:* controllare "è un refObj?" in `LOAD_LOCAL` — costo su ogni accesso, scartata.

### D4. Binding: le proc con referenze vanno sempre nel ramo lento
`PARM_REF x` registra il parametro come `PARM` (tipo dallo stack) e ne segna la posizione in
`procParm::perRif` (vettore di flag, vuoto senza referenze). `calcolaLimite()` mette `limite=-1`
quando c'è almeno un parametro per referenza, così `parmCnt>limite` è sempre vero e la chiamata
posizionale va in `initParmsVariadici` (rinominato `initParmsLento`), che controlla ogni
parametro. `procParm` ricorda anche il nome della proc (`nomeProc`, impostato in
`makeProcOrFunc`) perché i messaggi del ramo lento lo nominino; il ramo caldo non lo legge.
`abbinaArgomenti` riceve `perRif` (nullptr per i built-in) e rifiuta un `refObj` destinato a un
parametro normale, a un variadico o a un built-in.

Nel ramo lento, per un parametro per referenza: assente -> variabile privata (D8); valore che non è un
`refObj` -> `pass @name`; tipo dichiarato della variabile (`ctx->tipoSlot(pos)`) non uguale al tipo
del parametro (`sottotipo` nei due versi; `any` = `theNil`) -> `parameter 'x' is int@, @f is float`.
Il `refObj` si mette nello slot **senza** adattamento né check (`dichiaraParametro(..., false)` con
tipo dichiarato del frame `any`, così il check non vede il `refObj`).

### D5. Firma e stampa
`parametroFirma` guadagna `bool perRif`; `firmaType::print` e `procParm::print` scrivono `T@`.
`accettaSottotipo`: in ogni posizione `perRif` deve coincidere; per due referenze il tipo è
invariante (`sottotipo` nei due versi). I tipi firma scritti non hanno referenze: una proc con
referenze si assegna solo a `any`.

### D6. Messaggi
In inglese come gli altri errori dei parametri (`... calling <proc>`): `is by reference: pass
@name`, `is not by reference`, `is <T>@, @<nome> is <U>`,
`@<nome>: not a variable`. Il ciclo (D7) è in italiano come gli altri errori di `for`.

### D7. Cicli
`FOR_TO`/`FOR_DOWNTO`/`FOREACH_VAR`/`FOREACH_KEY` scrivono per nome: su un parametro per referenza
sovrascriverebbero il `refObj`. All'inizio del ciclo (una volta, non a ogni iterazione) controllano
se lo slot contiene un `refObj` e falliscono. Supportarlo richiederebbe un controllo in
`FOR_NEXT`/`FOREACH_NEXT` a ogni giro.

### D8. Parametro per referenza non passato: una variabile privata
Il ramo lento (`valoreDefault` per la posizione per referenza) crea una **cella**: un `contextObj`
di un solo slot, dichiarato con il tipo `T` del parametro e con il valore iniziale (il default
valutato come oggi, o `nil`) attraverso le stesse regole di un parametro non passato
(`adattaTipo`, check sotto `-c`). Poi lega a `x` un `refObj{cella, 0}`: il corpo non distingue i due
casi, `LOAD_REF_LOCAL`/`STORE_REF_LOCAL` sono gli stessi. La cella è raggiungibile solo dal `refObj`
nello slot del frame, quindi il GC la libera dopo la chiamata (il frame viene svuotato da
`rilascia`). Costo: due allocazioni, solo nel ramo lento e solo quando il parametro manca. Un `@x`
ripassato dal corpo passa la cella, come ogni altra referenza.
*Alternativa:* errore `must be passed` — scartata: i parametri di uscita opzionali sono il caso
d'uso (`divmod(17, 5, @q)`), e un valore passato senza `@` resta comunque un errore.

### D9. Il default: `PARM_REF_DEFAULT`
La regola `pardecl ::= pardeclra ASSIGN expr` con `pardeclra ::= type AT ID` (come
`pardecla`/`pardecl ::= type ID`: la scelta tra le due si fa col lookahead `ASSIGN`, nessun
conflitto) emette `PARM_REF_DEFAULT x` (pcode 131), l'espressione e `ENDPARM_DEFAULT`.
`pcodeParmRefDefault` fa quello che fa `PARM_DEFAULT` (registra, ricorda l'intervallo, salta
l'espressione) e segna la posizione per referenza. Nuovo pcode invece di un operando su `PARM_REF`:
l'operando è già il nome, e `PARM_DEFAULT` decide il salto dal codice del pcode.

## Risks / Trade-offs

- [`limite=-1` porta le proc con referenze nel ramo lento anche per i parametri normali] → costo
  solo per chi usa le referenze; misura callgrind su `fib(22)` e sul ciclo di metodi per le altre.
- [Un `refObj` in uno slot normale da p-code scritto a mano] → si comporta come un valore opaco
  (le operazioni falliscono); il compilatore non lo produce mai.
- [Referenza a un campo di un'istanza] → l'istanza è viva perché raggiungibile dal frame del metodo
  chiamante (`this`); la referenza è tracciata dal frame del chiamato durante la chiamata.
- [`ctx->tipoSlot(pos)` di una variabile `from import` o di un `var any`] → tipi dichiarati normali,
  la regola "uguali" vale com'è (`any` solo con `any@`).
