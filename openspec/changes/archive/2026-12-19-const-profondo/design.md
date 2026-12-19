# Design

## Context

`const k := e` compila in `VAR_STORE k` + `CONST k`; `pcodeConst` marca `FLAG_COSTANTE` nel layout
del contesto, e l'invariante "nessuna scrittura per posizione raggiunge una costante" lo garantisce
il compilatore (AGENTS.md, "Constants run"). Il contenuto non e' protetto: `STORESLICE`, `Append`,
`o.x :=` su un valore costante funzionano (spec `constant-variables`, "Il const è superficiale").
Gli attributi costanti si scrivono con `STORE_INIT` negli inizializzatori. `purelexical.cpl` 16.2
proponeva il const superficiale e un eventuale const profondo **come tipo**; il 2026-12-19 (risposte
in 16.3) la risposta era stata "const profondo no". Ora il proprietario ha deciso (2026-12-19): `const`
diventa profondo, congelando il valore.

Questa e' la prima change che cambia il significato di pcode esistenti dalla regola "l'interprete
esegue il p-code di ogni versione precedente" (AGENTS.md): serve il salto di `PCODE_VERSIONE` e il
caricamento della `0.0.2`.

## Goals / Non-Goals

**Goals:**
- Il valore di una costante non cambia mai, da nessun alias.
- I `.pcd` `0.0.2` girano con il const superficiale con cui sono stati compilati.
- Nessun costo per le scritture sugli attributi delle istanze non congelate; un test per scrittura
  su array e dict.

**Non-Goals:**
- Il const profondo come tipo (`array[int]` immutabile sottotipo): non serve con il congelamento.
- Parametri `const`, valori congelati senza dichiarare una costante (un `Freeze()` built-in), copie
  profonde (`const a := copia di b`).
- Modellare il congelamento in `verify` (contenitori e attributi sono opachi).
- Congelare oggetti con stato esterno (`File`) o i contesti (moduli, classi).

## Decisions

### D1. `congela(obj*)`: un virtuale di `obj`
`obj::congela()` di default non fa niente (numeri, stringhe, date, bool, funzioni, classi, tipi,
moduli, enum, `File`). `arrayObj`/`dictObj`: se gia' congelato ritorna, altrimenti mette il bit e
congela ogni elemento/valore (il bit prima di scendere: un contenitore che contiene se stesso si
ferma). `tupleObj`: congela gli elementi (tiene un bit per non ripetere la visita). `instanceObj`:
D3. Alternative scartate: un tipo "immutabile" (piu' lavoro nel modello dei tipi, non protegge gli
alias); il controllo solo attraverso il nome (non basta alle funzioni pure).

### D2. Array e dict: un bit e il controllo nei mutatori
`arrayObj`/`dictObj` prendono `bool congelato` (dove c'e' padding, o accanto a `marchio`). Il test
sta nei mutatori: `storeslice` (`a[i] :=`, `d[k] :=`) con `array: the value is constant and cannot
be modified` / `dict: ...`, e nei corpi dei built-in `Append`, `Insert`, `Remove` (array e dict),
`Clear` con il nome del metodo (`Append: the value is ...`). Lanciato da una funzione `noinline`/
`cold`. `COMPR_APPEND` scrive solo su un risultato appena creato: nessun test.

### D3. Istanze: una copia privata del layout con `FLAG_COSTANTE`
Le istanze usano il layout della classe; il test di un byte sui flag e' gia' su tutte le scritture
di un attributo (`STOREX` hit, `instanceObj::storeDirect`, `inizializzaCostante` no). Un'istanza
congelata passa a una **copia privata** del layout della sua classe (stesse posizioni e nomi, il
meccanismo di `layoutModificabile` dei frame) con `FLAG_COSTANTE` su ogni attributo: ogni scrittura
prende il ramo freddo esistente. `erroreCostante` (gia' freddo) distingue un'istanza congelata e dice
`x: the instance is constant and cannot be modified`. Le istanze non congelate non pagano niente.
Restano permessi i riempimenti interni degli slot (materializzazione pigra dei membri,
`loadDirect`), che non passano dai controlli. Poi congela i valori degli attributi gia'
materializzati (uno slot non materializzato vale il `nil` della classe). Da verificare
nell'implementazione: che la cache inline di `LOADX`/`STOREX` legga i flag dal layout dell'oggetto
e non da quello della classe.

### D4. Dove si congela
- `pcodeConst` (forma profonda): dopo `marcaCostante`, `congela` del valore dello slot. Copre
  `const`, `var ... const`, le costanti di blocco ridichiarate a ogni giro.
- `pcodeStoreInit` (forma profonda): congela il valore scritto nell'attributo costante.
- `FROM` copia un valore gia' congelato: niente da fare. I nomi dichiarati costanti (func, class,
  type, enum, import) non passano da `CONST`: non si congela niente.

### D5. Versione `0.0.3` e caricamento della `0.0.2`
`PCODE_VERSIONE` diventa `"0.0.3"`. `loadPcd` legge l'intestazione e accetta una tabella di versioni
note, `{"0.0.2", "0.0.3"}`; per la `0.0.2` traduce a load time `CONST` e `STORE_INIT` nella forma
superficiale: le stesse classi `pcodeConst`/`pcodeStoreInit`, con il campo `profondo=false` messo da
`loadPcd` (implementato cosi' invece dei codici interni `P_CONST_SUPERFICIALE`/
`P_STORE_INIT_SUPERFICIALE` previsti: lo stesso effetto, stampano come `CONST`/`STORE_INIT`).
`run()` e i percorsi caldi non vedono versioni. Un'altra versione: `p-code version
<v>, expected 0.0.3`. `verify` accetta entrambe (il congelamento non cambia niente per lui). `--jit`
non cambia: si aspetta l'intestazione corrente, quindi ricompila un `0.0.2` che ha il `.cpl` accanto
(da quel momento con il const profondo: e' il sorgente a decidere); senza `.cpl` il `0.0.2` gira
cosi' com'e'. `asm` stampa gia' qualunque versione. La spec `pcode-format` perde i requisiti della
`0.0.2` e prende quelli della `0.0.3`.

### D6. La prova della `0.0.2`
Prima di toccare il compilatore si scrive `test/pcd_vecchi/const_0_0_2.cpl` (modifica di un array
costante di modulo, `Append` su un attributo costante, una costante di blocco in un ciclo) e lo si
compila con il compilatore di oggi in `const_0_0_2.pcd`, con il suo `.out`: `runtest` lo esegue
senza ricompilare. `generici_0_0_2.pcd` deve continuare a passare.

### D7. Funzioni pure
Nessun cambio al compilatore: una funzione `pure` leggeva gia' le costanti di modulo; ora il valore
e' stabile (todo 45). Un valore congelato passato come argomento resta congelato anche dentro una
funzione non pura.

## Risks / Trade-offs

- **Cambio per i sorgenti**: un programma che modificava il contenuto di una costante si ferma
  (`test/costanti.cpl` ha il caso: diventa un errore nel `try`). Le classi e le librerie che
  ricevono un valore congelato possono fallire lontano dalla dichiarazione; il messaggio dice che il
  valore e' costante.
- **Alias presi prima**: `const c := b` congela anche `b` (spec). Per una copia serve `ToArray()`
  delle tuple o una copia scritta a mano: un `Copy()` built-in e' fuori da questa change.
- **Costo** del congelamento: proporzionale al contenuto, una volta per dichiarazione (in un ciclo,
  a ogni giro per le costanti di blocco).
- **Prima versione nuova**: la tabella delle versioni in `loadPcd` e `verify` e' nuova; i test di
  formato (`asm`, `--jit`, `repl_test.sh`) vanno rieseguiti.
- `purelexical.cpl` 16 e `purefunctions.cpl` vanno aggiornati: la risposta "const profondo no" e' superata.
