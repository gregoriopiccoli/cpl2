# Design: const in coda

## Context

Motivazione: `proposal.md`. Requisiti: `specs/constant-variables/spec.md`, `specs/local-names/spec.md`.

Oggi (`cpl2.gram`, `parser.c`):

```
vardecl    ::= VAR type var_list local(L).          {varLocaleChiudi(sState,L);}
vardecl    ::= const_apri type var_list local(L).   {constChiudi(sState);varLocaleChiudi(sState,L);}
const_apri ::= CONST.                               {constApri(sState);}   -- inConst=1
```

Con `const` davanti il compilatore sa che la lista è costante **prima** di ridurre ogni `ID`, e le
azioni di `var_list` emettono subito il p-code giusto (`variabili-const`, D1):

- fuori dalle classi `varInitChiudi` emette `VAR_STORE x` (o `BLOCK_VAR_STORE x.<n>`), poi
  `costanteDichiara`: `CONST x` subito dopo e il nome nel `cost` dello scope;
- in un corpo di classe l'intervallo dell'inizializzatore finisce con `STORE_INIT k` (non `STORE
  k`) e davanti all'intervallo vanno `VAR k` + `CONST k`; il nome va nel `cost` della classe;
- `varSenzaValore` segnala `constant 'b' needs a value`; `varInitApri` in un `with` di classe
  segnala `a constant attribute cannot be inside a with` invece di `an attribute inside a with
  cannot have an initializer`;
- `controllaAssegnabile` rifiuta un'assegnazione (o `@`) a un nome che è nel `cost`: in `const int
  a := 1, b := (a := 2)` la `a` è già costante quando si compila l'inizializzatore di `b`.

Con `const` in coda tutto questo è già successo quando lemon vede `CONST`: le riduzioni di
`var_list` avvengono prima dello shift del token. La change variabili-const aveva scartato
`var ... const` proprio per questo (D1, "lascia un buco"), indicando come alternativa più costosa
"riscrivere i `VAR_STORE` a posteriori con `emit_pos`". È quella che si adotta qui.

## Goals / Non-Goals

**Goals:**
- `var ... const` è un sinonimo **esatto** di `const ...`: stesso `.pcd` byte per byte, stessi
  errori di compilazione. Così interprete, `verify`, formato e `PCODE_VERSIONE` non cambiano, e non
  c'è un secondo comportamento da specificare e testare a runtime.
- I sorgenti che non usano `const` in coda producono lo stesso `.pcd` di prima.

**Non-Goals:**
- Altre forme di `cpl` (`const` dopo i parametri di una func, `const` sui parametri).
- Rendere `const` in coda accettabile dopo altre dichiarazioni (`enum`, `type`, func/proc).

## Decisions

### D1. Grammatica: una lista di modificatori, come `modif_funz`

```
vardecl   ::= var_apri type var_list modif_var(L).    {varChiudi(sState,L);}
vardecl   ::= const_apri type var_list modif_var(L).  {varChiudi(sState,L);}
var_apri  ::= VAR.                                    {varApri(sState);}
%type modif_var {int}
modif_var(N) ::= .                                    {N=0;}
modif_var(N) ::= modif_var(P) LOCAL.                  {N=modificatoreVar(sState,P,1);}
modif_var(N) ::= modif_var(P) CONST.                  {N=modificatoreVar(sState,P,2);}
```

Il nonterminale `local` sparisce (lo usava solo `vardecl`). `modificatoreVar` segnala `'const' is
repeated` se il bit 2 c'è già **o** se la lista è stata aperta da `const_apri` (`inConst`), e
`'local' is repeated` per il bit 1, alla posizione dell'ultimo token (`passaToken` registra già
`localRiga`/...; si aggiunge `constRiga`/`constColonna`/`constByte` per `TOK_CONST`). Messaggi e
conteggio come `modificatoreFunzione`. `var_apri` serve ad aprire lo stato della lista (D3) anche
per `var`; `const_apri` lo apre allo stesso modo e alza `inConst`. `varChiudi` sostituisce le due
azioni attuali: completa la costanza in coda (D2-D4), poi `constChiudi` e `varLocaleChiudi(L&1)`,
nell'ordine attuale (così `LOCAL` e `GUARD` seguono i `CONST`, come oggi).

Lemon: `CONST` dopo un `lexpr` o un `ID` di `var_list` non è nel FIRST di un'espressione, quindi
non ci si aspettano conflitti; va confermato (lemon esce con 0, nessun conflitto).

*Alternativa scartata:* far guardare avanti lo scanner, al `var` di inizio istruzione, fino alla
fine dell'istruzione per cercare un `const` finale. Le istruzioni possono continuare su più righe
dentro le parentesi, e il lexer dovrebbe conoscere la struttura delle dichiarazioni.

### D2. Il p-code si completa alla fine, inserendo dove `const` davanti avrebbe emesso

Le azioni di `var_list`, quando la lista non è `inConst`, registrano per ogni nome un elemento di
`parserState::declVar`: il nome da marcare (quello nascosto `x.<n>` per una variabile di blocco),
l'indice dello scope in cui è dichiarato, se ha un valore, la posizione del nome (riga, colonna,
byte) e due posizioni del buffer:

- `ins`: dove andrebbe `CONST <nome>`. Fuori dalle classi, subito dopo il `VAR_STORE`/
  `BLOCK_VAR_STORE` (`emit_pos()` dopo l'emissione). In una classe, subito dopo `VAR k` davanti
  all'intervallo (`initInizio` + lunghezza della riga `VAR k`, dopo l'`emit_rotate`).
- `store`: solo in una classe, la posizione della riga `STORE k` nell'intervallo.

Se in coda c'è `const`, `varChiudi`:
1. riscrive ogni `STORE k` in `STORE_INIT k`: nel `.pcd` binario il pcode è un solo carattere
   (`pcode + 31`) e l'operando non cambia, quindi è una sostituzione di un byte sul posto
   (`emit_cambiaPcode(pos, P_STORE_INIT)`, nuovo in `emit.c`), senza spostare nulla;
2. inserisce `CONST <nome>` a ogni `ins`, **dall'ultimo al primo**, con `emit_inserisci(pos,
   pcode, operando)` (nuovo in `emit.c`: emette in fondo e ruota con `emit_rotate`). Andando a
   ritroso le posizioni ancora da usare precedono l'inserimento e restano valide;
3. aggiorna le posizioni registrate che seguono un inserimento: le coppie di `initInt` della lista
   (attributi: l'intervallo si sposta di una riga per ogni `CONST` inserito prima) ed
   `emit_ultimaLinea` (lo aggiorna `emit_inserisci` stesso, perché `campiInitChiudi` lo usa).
   Al momento della riduzione di `vardecl` le altre posizioni vive del parser (cornici dei
   contratti, blocchi, `intMinPendente`, marche delle comprehension) sono prima della lista o già
   chiuse: un compito di `tasks.md` le ricontrolla tutte (`grep emit_pos`).
4. aggiunge ogni nome al `cost` del suo scope (`costanteDichiara` senza emissione; per gli
   attributi `nomeCostante` nel `cost` della classe), come avrebbero fatto le azioni.

Il risultato è il p-code di `const` davanti: `VAR_STORE a, CONST a, <init b>, VAR_STORE b, CONST
b`; in una classe `VAR k, CONST k, [LINE, <init>, STORE_INIT k, POP]`. Il test confronta i `.pcd`.

*Alternativa scartata:* emettere tutti i `CONST` dopo la lista (`VAR_STORE a, VAR_STORE b, CONST
a, CONST b`). Più semplice, ma il `.pcd` differisce, `a` è assegnabile a runtime durante
l'inizializzatore di `b` (il "buco" di variabili-const) e in una classe servirebbe comunque la
riscrittura `STORE` -> `STORE_INIT`.

### D3. Gli errori di compilazione della lista si danno alla fine

Con la lista aperta e non `inConst`, i controlli che dipendono dalla costanza si rimandano a
`varChiudi`, che li esegue solo se c'è `const` in coda:

- **valore mancante**: un elemento senza valore dà `constant '<nome>' needs a value` alla
  posizione registrata del nome;
- **attributo in un `with`**: `varInitApri` non stampa più subito l'errore del `with` in una lista
  non `inConst`; registra la posizione e `varChiudi` stampa `a constant attribute cannot be inside
  a with` (con `const` in coda) o `an attribute inside a with cannot have an initializer` (senza),
  una volta per inizializzatore come oggi;
- **assegnazioni dentro la lista**: `controllaAssegnabile`, mentre una lista `var` è aperta,
  registra ogni scrittura che controllerebbe (indice dello scope trovato e nome risolto, `perRif`,
  posizione) con il numero di nomi della lista già dichiarati in quel momento. In `varChiudi` una
  scrittura che coincide (stesso scope, stesso nome risolto) con un elemento dichiarato **prima**
  di lei dà `'a' is a constant and cannot be assigned` / `... passed by reference`. Il confronto
  per scope e nome risolto è quello che `controllaAssegnabile` fa sul `cost`, quindi rifiuta
  esattamente ciò che rifiuterebbe con `const` davanti: `var int a := (a := 1) const` assegna la
  `a` di fuori (la nuova non è ancora dichiarata) e resta lecito come con `const`.

Gli errori stampati alla fine possono comparire in un ordine diverso rispetto a `const` davanti
(dopo quelli degli inizializzatori successivi); testo, posizione e conteggio sono gli stessi.
`mostraSeCorrente` mostra la riga quando la dichiarazione sta su una riga sola, il caso normale.

### D4. Nessun effetto sui sorgenti senza `const` in coda

Senza `const` in coda `varChiudi` scarta quanto registrato e stampa solo l'eventuale errore del
`with` rimandato (stesso testo di oggi). Con `const` davanti (`inConst`) le azioni fanno quello che
fanno oggi e non registrano nulla. Il p-code delle fixture resta identico (verificato ricompilando
tutto `test/` e confrontando con un riferimento preso prima).

## Risks / Trade-offs

- [Un'altra posizione del buffer registrata dal parser e ancora viva supera un punto di
  inserimento e non viene aggiornata] → Il compito di audit di `emit_pos()`; i test di identità
  del p-code coprono modulo, funzione, blocco, ciclo, classe con più attributi (anche `local` e
  `with`), una comprehension in un inizializzatore e una funzione con `old` e contratti.
- [`emit_cambiaPcode` presuppone il formato binario (un carattere per pcode)] → `emit_asm` è
  fisso a 0 in `parse()`; la funzione lo verifica con un `assert`.
- [Ordine dei messaggi diverso da `const` davanti con più errori nella stessa dichiarazione] →
  Accettato, documentato in D3.
- [Il comportamento di `var ... const` di `cpl` potrebbe differire in qualche dettaglio] → Qui è
  definito come sinonimo di `const` davanti; eventuali differenze di `cpl` si valuteranno sui
  sorgenti reali quando emergeranno.

## Migration Plan

Nessuna: il formato del `.pcd` non cambia, nessun `.pcd` esistente cambia significato, e i
sorgenti che compilavano producono lo stesso p-code. `AGENTS.md` va aggiornato dove dice che
`var ... const` è un errore di sintassi.
