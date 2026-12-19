# Design

## Context

`=` e `<>` sono `pcodeEq`/`pcodeNe`: con un `nil` a destra rispondono confrontando i puntatori,
altrimenti chiedono `obj1->eq(obj2)` / `obj1->ne(obj2)` (`obj::ne` di default e' `not eq`).
`instanceObj` non ridefinisce `eq`, quindi resta `obj::eq`: `eq not implemented`. I metodi speciali
esistenti (`Init`, `Slice`, `Storeslice`) hanno una posizione in `classObj` calcolata a `ENDCLASS`
da `checkMetodiSpeciali()`, e `instanceObj::slice` chiama il metodo sullo stack di `interpCorrente`
(`legaMetodo`, `call(1, in)`). Decisioni del proprietario (2026-12-19): il metodo si chiama `Eq`;
senza `Eq` vale l'identita'; `Eq` non deve essere per forza `pure`.

## Goals / Non-Goals

**Goals:**
- `a = b` / `a <> b` su istanze: `Eq` se la classe lo ha, altrimenti identita'.
- Forma di `Eq` controllata a `ENDCLASS`, con i messaggi degli altri metodi speciali.
- Nessun costo per `=` fra valori che non sono istanze (int, stringhe, ...): `fib(22)` invariato.
- `verify` resta corretto: un `=` che puo' eseguire codice conta come una chiamata.

**Non-Goals:**
- Istanze come chiavi di dict (todo 26: la chiave e' il `print()`), un `Hash`.
- Ordinamento (`<`, `Compare`), uguaglianza strutturale automatica, `=` fra array/dict/funzioni.
- Simmetria: `1 = p` non chiama `p.Eq(1)` (niente operazioni "riflesse").
- Controllo di purezza della chiamata implicita in un contesto puro.

## Decisions

### D1. Il metodo `Eq`, posizione in `classObj::posEq`
`checkMetodiSpeciali()` aggiunge `posEq=controlla(iEq, 2, 1, "Eq must be a func with one parameter")`
(`2` = func): la lambda esistente controlla gia' genericita' (`Eq cannot be generic`), genere e
numero di parametri, e vede i membri ereditati (gira dopo `expandBaseClasses`). Un attributo `var
int Eq` e' quindi l'errore di forma, come per `Init`. Alternative scartate: `Equal` (piu' lungo, il
proprietario ha scelto `Eq`), un operatore dichiarato (`func bool "="(...)`: grammatica nuova).

### D2. `instanceObj::eq`: Eq o identita'
Override di `eq` (e non di `ne`: il default `not eq` da' `<>`):
- `posEq < 0`: `o == this ? theTrue : theFalse` (identita', mai un errore, anche con `o` non istanza).
- altrimenti come `instanceObj::slice`: `legaMetodo(posEq, this)`, metodo e argomento sullo stack di
  `interpCorrente`, `call(1, in)`, risultato preso dallo stack; se non e' `theTrue`/`theFalse`,
  `Eq: the result is not a bool: <v>` (funzione `noinline`/`cold`).
`eq` e' `const` in `obj`: `const_cast` come gli altri punti che legano un metodo da un valore.

### D3. `pcodeEq`/`pcodeNe` lasciano gli operandi sullo stack durante `eq`
Oggi fanno `sp--` prima di chiamare `eq` e `pop_back()` dopo: una chiamata dentro `eq` che fa
`push_back` + `sp++` scriverebbe sopra l'operando destro, e il GC non vedrebbe piu' gli operandi.
Come fu fatto per `pcodeSlice` (change metodi-speciali), leggono `obj1`/`obj2` senza toccare `sp`,
chiamano `eq`, poi scrivono il risultato al posto di `obj1` e tolgono `obj2`. Il ramo `nil` a destra
non cambia. `EQ`/`NE` non sono in `pcodejump[]`, quindi basta cambiare le due `exec`. Va misurato con
callgrind: `fib(22)`, il ciclo di metodi e un ciclo di `i = 7`.

### D4. Decide l'operando sinistro
`1 = p` resta `intObj::eq` (`int op = with a non int`), `"a" = p` l'errore delle stringhe. Rende `=`
non simmetrico fra tipi diversi, ma e' gia' cosi' oggi (`1 = 1.0` passa, gli errori dipendono dal
sinistro) e non serve un secondo protocollo. `nil = p` e `p = nil` restano `false` senza chiamare `Eq`.

### D5. `Eq` non deve essere pure
Deciso dal proprietario. Conseguenza: in un contesto puro (`pre`, `post`, `assert`, `assume`, leggi a
una riga, func `pure`, condizione di un `with` di classe) `a = b` puo' eseguire un `Eq` non puro senza
errore: e' la stessa lacuna gia' documentata per le chiamate implicite (accessori, `Slice`, predicati
`with`), elencata nei "Not done" di funzioni-pure. Se servira', una change sulle chiamate implicite la
chiudera' per tutte insieme (per esempio un controllo in `instanceObj::eq` quando il codice chiamante
ha `PURE`).

### D6. `verify`
`uguale()` oggi con un operando opaco da' un bool nuovo e nessun effetto. Ora, nel caso `P_EQ`/`P_NE`
di `passo()`, se l'operando sinistro e' opaco (tag 3 possibile) e il suo genere (`Val::di`) non e' un
genere di base noto (`#str`, `#float`, `#date`, `#datetime`, `#clocktime`, `#array`, `#dict`,
`#tuple`) si applicano `effetti()` come per una chiamata non risolta, e il risultato e' sconosciuto.
Un'istanza esatta di una classe del modulo senza `Eq` (`classiModulo` conosce i membri? se no: sempre
effetti) potrebbe restare senza effetti: ottimizzazione facoltativa, non richiesta.

### D7. P-code
Nessun pcode nuovo e nessun cambio di formato: `PCODE_VERSIONE` resta. Un `.pcd` vecchio che
confrontava istanze si fermava con `eq not implemented`; ora confronta (identita' o `Eq`). E' un
cambio di comportamento di un errore in un risultato, come quello di uguaglianza-nil; nessun
`.pcd` conservato in `test/pcd_vecchi/` confronta istanze.

## Risks / Trade-offs

- Una classe esistente con un membro chiamato `Eq` che non e' una func con un parametro smette di
  dichiararsi (errore di forma): nessun sorgente del repository ha un membro `Eq` (controllato).
- L'identita' come default nasconde una classe che ha dimenticato `Eq`: scelta del proprietario
  (comodita', `p = p`, coerenza con le enum).
- Il cambio di `pcodeEq`/`pcodeNe` tocca un pcode caldo: va misurato (D3).
- `Eq` non puro in un contesto puro (D5).
