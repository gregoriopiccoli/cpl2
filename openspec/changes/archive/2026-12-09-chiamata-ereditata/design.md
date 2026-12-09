# Design: chiamata del metodo ereditato

## Context

- Grammatica: `ref ::= INHERITED. {emit(P_LOAD_INHERITED);}`, senza operando. Copre già
  `inherited(args)` (`ref` seguito dalla chiamata) e `inherited.m(args)` (`ref DOT ID` → `LOADX`).
- `LOAD_INHERITED` (63) cade in `pcodeNotImpl`.
- A runtime:
  - il `procObj` di un metodo ha `ctx` = la classe che lo definisce;
  - `methObj`/`methFuncObj` tengono `orig` e l'istanza, con `ctx` = il modulo;
  - il frame (`methVars`/`methFuncVars`) conosce l'istanza (`istanzaThis()`) ma non la classe;
  - `expandBaseClasses` copia nella derivata gli slot della base; una ridefinizione resta nella
    derivata, e lo slot della base conserva la sua versione.
- Il compilatore sa sempre in quale classe e in quale metodo si trova (`classname`, `procname`/
  `funcname`, `scopeInMetodo`), e sa se la classe ha basi (`classinherit` con N > 0).

## Goals / Non-Goals

**Goals:** le due forme, risolte sulla classe lessicale; errori chiari; costo zero per le chiamate
che non usano `inherited`.

**Non-Goals:**
- scegliere la base con l'ereditarietà multipla (`inherited(B1).p()`);
- gli accessori della base (`inherited.x` con `get_x`), che restano raggiungibili come
  `inherited.get_x()`;
- `local` sui membri e le restrizioni fra moduli;
- i metodi `abstract`, che non girano ancora.

## Decisions

### D1. La classe lessicale arriva dal compilatore, non dal frame

`LOAD_INHERITED "<Classe> <metodo>"`: il compilatore scrive il nome della classe e quello del metodo
in cui `inherited` compare. A runtime la classe si cerca per nome nel contesto di
`interpreter.prg->modulo`, cioè il modulo del sorgente. È lessicale per costruzione, come
`THISMODULE`, anche per un metodo ereditato da una classe di un altro modulo, perché `prg` è sempre il
programma del sorgente in esecuzione. Il nome non può essere stato riassegnato: i nomi di classe sono
costanti (change `nomi-dichiarati-costanti`).

Alternativa scartata: un puntatore alla classe in `methVars`/`methFuncVars`, impostato da `mkVars`.
Costerebbe uno store in ogni chiamata di metodo (e `recycle` è sul percorso caldo) per una funzione
rara. Con D1 il costo è solo dove si usa `inherited`: una ricerca per nome nel modulo, un'allocazione
e la ricerca nelle basi.

Il nome della classe non passa da `emitAccessoNome`, quindi non finisce in `CLASSUSE` e non blocca
niente.

### D2. Compilatore

- Lo scope di classe ricorda il nome della classe e se ha basi; lo scope di funzione il nome del
  metodo. Due campi nuovi in `scope`, assegnati in `classname`/`classinherit` e in
  `procname`/`funcname`.
- `emitInherited(s)` nell'azione di `ref ::= INHERITED`:
  - con `scopeInMetodo` falso: `inherited outside a method`;
  - con la classe senza basi: `inherited in a class without base classes`;
  - altrimenti `LOAD_INHERITED "C m"`.

  Gli errori sono contati e posizionati sul token, come quelli di `this`. Il p-code si emette
  comunque, per tenere la pila bilanciata.
- Il metodo nascosto `campi.init` (gli inizializzatori degli attributi) è un metodo per il
  compilatore. `inherited` lì dentro va rifiutato come "fuori da un metodo", perché per chi scrive
  il codice è nel corpo della classe: lo scope ha un flag che lo distingue (`varInitApri`).

### D3. Runtime: `inheritedObj`

`pcodeLoadInherited::exec` cerca la classe, prende l'istanza (`context->istanzaThis()`, sempre
presente perché il compilatore garantisce un metodo) e spinge un `inheritedObj{istanza, classe,
nome del metodo}`. L'oggetto è tracciato dal GC (istanza e classe) e non si vede da fuori.
- `call(n)` / `callPerNome(n)`: `cercaNelleBasi(nome del metodo)`. Il metodo trovato si lega
  all'istanza (`methObj`/`methFuncObj`, come `legaMetodo`), prende il posto dell'`inheritedObj`
  sulla pila, e si chiama con `call(n)`/`callPerNome(n)`. Le regole di argomenti, default, tipi,
  `@` e `!` sono quindi quelle di una chiamata di metodo normale. `pcodeCallRibalta` raggiunge
  `call`/`callPerNome` dopo l'espansione, senza casi speciali.
- `load(nome)`: `cercaNelleBasi(nome)` legato all'istanza; `LOADX` lo spinge come valore, e
  `inherited.m(1)` è `LOADX m` + `CALL`. `contestoPosizionale()` resta `nullptr`, quindi la cache
  di `LOADX` non lo tocca. `store` dà l'errore `inherited: names cannot be assigned`.
- `cercaNelleBasi(k)`: per ogni base, in ordine, `posizioneDi(k)`. La base vede anche i suoi membri
  ereditati, quindi trova la versione giusta del nonno. Esiti:
  - nessuna: `no base class of <m>.C defines k`;
  - un valore che non è un metodo (`eMetodo`): `k is not a method`;
  - due `procObj` diversi: `k is ambiguous in <m>.C`; lo stesso `procObj` arrivato per due strade
    non è ambiguo, come in `expandBaseClasses`.
- `print()`: `<inherited <m>.C.p>`. `inherited` è un `ref` come `this`, quindi `var any x :=
  inherited` è accettato; il valore resta legato all'istanza e alla classe lessicale.

### D4. Ricorsione: nessun caso speciale

`A ← B ← D`, `B.area` chiama `inherited.area()`: in `D` lo slot `area` è il `procObj` di `B`, il cui
codice emette `LOAD_INHERITED "B area"`. Quindi le basi sono quelle di `B`, cioè `A`, e si esegue
`A.area`. Con la classe dinamica (`D`) si sarebbe tornati a `B.area`. Il fixture ha il caso.

### D5. verify

`LOAD_INHERITED` ha una riga in `effetto()`, nessun pop e un push: è opaco, conta come una chiamata
ed è sempre corretto. La `CALL` che segue è già una chiamata non risolta.

### D6. p-code vecchio

Un `LOAD_INHERITED` senza operando (p-code compilato prima) resta `pcode not implemented`:
`makePCode` lo crea solo con un operando di due nomi. Non serve cambiare l'intestazione: il p-code
vecchio con `inherited` non girava comunque.

## Risks / Trade-offs

- [Un'allocazione per ogni `inherited` (l'`inheritedObj` e il metodo legato)] → come gli accessori
  e i metodi built-in; se servisse, `inheritedObj` potrebbe chiamare direttamente il `procObj` con
  un frame di metodo.
- [Ereditarietà multipla: errore runtime invece che di compilazione] → il compilatore non conosce i
  membri di una base importata; la sintassi per scegliere la base resta aperta.
- [Ricerca della classe per nome a ogni esecuzione] → non è un percorso caldo; una cache nel pcode
  è possibile più avanti (attenzione a `-b`, che ricrea i moduli).

## Migration Plan

Nessuna: i programmi senza `inherited` hanno lo stesso p-code (controllato con `cmp`).
