# Design: interi a 64 bit

## Context

Motivazione: `proposal.md`. Requisiti: `specs/integer-width/spec.md` e i tre requisiti modificati.

Stato attuale:
- `intObj` (`basetypes.h`) ha `int value`; si crea solo con `nuovoInt(int)` (`always_inline`,
  tabella `theInteriPiccoli` da -1 a 20 controllata con un confronto senza segno, poi
  `theIntRecycler`).
- Gli operatori sono in `basetypes.cpp`. `uminus` e `quozienteIntero` fanno già il giro passando
  da `unsigned`; `plus`/`minus`/`mult` hanno il comportamento indefinito del C++.
- I built-in leggono un parametro `int` come `int` o `optional<int>` C++ (`BI_CTIPO_bi_int`,
  `BI_CTIPO_bi_notint`) e restituiscono con `RETURN_INT` → `nuovoInt`.
- Diversi punti leggono `static_cast<const intObj*>(o)->value` verso un `int` C++: indici
  (`indiceValido`), `for` (`FOR_TO`/`FOR_NEXT`), metodi.
- `risultatoInt` (in `datetime`) e `Size` controllano l'intervallo a 32 bit.

## Goals / Non-Goals

**Goals:**
- Un solo tipo intero, a 64 bit, con giro definito fino a `interi-senza-trabocco`.
- Nessun troncamento silenzioso a 32 bit da nessuna parte.

**Non-Goals:**
- Il trabocco come errore (`interi-senza-trabocco`).
- Interi a precisione arbitraria; un tipo `long` separato.
- I numeri degli operandi del p-code (`CALL n`, `LINE`, posizioni): restano `int` C++.

## Decisions

### D1. `int64_t` in `intObj` e in `nuovoInt`

`int64_t value;`, `explicit intObj(int64_t)`, `nuovoInt(int64_t v)`. Il test della tabella dei
piccoli interi diventa `(uint64_t)(v-INT_PICCOLO_MIN) <= (uint64_t)(INT_PICCOLO_MAX-INT_PICCOLO_MIN)`,
calcolato in `uint64_t` per non traboccare. `print()` resta `to_string`. `theIntSonda` e la
tabella non cambiano.

### D2. Il giro definito

`plus`/`minus`/`mult` calcolano in `uint64_t` e riconvertono (`(int64_t)((uint64_t)a+(uint64_t)b)`).
La conversione da `uint64_t` a `int64_t` fuori intervallo è definita dal C++20 e da gcc in ogni
modo. `uminus` e `quozienteIntero` (`b==-1`) usano la stessa forma. È uno stato provvisorio:
`interi-senza-trabocco` lo sostituisce con il controllo.

### D3. I built-in: `int64_t` e controllo al confine

`BI_CTIPO_bi_int` diventa `optional<int64_t>`, `BI_CTIPO_bi_notint` diventa `int64_t`. Il
compilatore C++ segnala ogni corpo che passa il valore a un `int`/`size_t` (`-Wconversion` acceso
**solo per questo lavoro**, poi spento): lì si aggiunge il controllo con il messaggio che il
built-in già usa per i valori fuori intervallo (`invalid code`, `index out of range`, `date out of
range`, `is negative`). I conteggi di `Left`/`Right`/`Substr` oltre la lunghezza si fermano alla
fine, come oggi. I calcoli di date in `long long` controllano l'intervallo **prima** di sommare
(`AddDays(INT64_MAX)` traboccherebbe dentro `long long`).

Gli altri punti che leggono `intObj::value` (indici di array e tuple, `FOR_*`, `Asc`/`Chr`,
`MakeDate*`...) seguono la stessa regola. Elenco di partenza: `grep -n "intObj\*\|->value"` in
`interpreter.cpp`, controllato con `-Wconversion`.

### D4. Risultati

`risultatoInt` e il controllo di `Size` diventano inutili: si tolgono, e i risultati passano da
`nuovoInt` come `int64_t`. `time.Milliseconds()` restituisce il conteggio a 64 bit.

### D5. Letterali

`pcodeIntConst` con `strtoll`. Il compilatore non cambia: passa il testo del letterale. Un
letterale oltre `9223372036854775807` resta per ora come oggi (`strtoll` satura): l'errore di
compilazione arriva con `interi-senza-trabocco`.

## Risks / Trade-offs

- [Memoria] → Nessuna: misurato su un prototipo (solo `value` e `nuovoInt` a `int64_t`),
  `sizeof(intObj)` è 24 byte prima e dopo. `obj` è 16 byte e l'`int` occupava già 8 byte per
  l'allineamento.
- [Prestazioni] → Misurate sullo stesso prototipo (ARM64, callgrind): `fib(22)` +0,15%
  (56.109.879 → 56.196.368, circa 1,5 `Ir` per chiamata), ciclo di metodi +0,08%, scritture di
  attributo +0,15%, ciclo aritmetico con `+ - * div mod` +0,28% (meno di 1 `Ir` per operazione).
  Tempo reale sul ciclo aritmetico (5 milioni di giri): uguale entro il rumore (0,558 s contro
  0,559 s). Da rimisurare sulla versione completa, perché i controlli nei built-in stanno fuori dal
  percorso caldo ma l'inlining è fragile (`nuovoInt` è `always_inline`; controllare che
  `procObj::call`/`initParms` non cambino forma).
- [Divisione a 64 bit su x86] → Su CPU Intel prima di Ice Lake `idiv` a 64 bit è molto più lenta
  di quella a 32 (decine di cicli in più). Pesa solo su programmi dominati da `div`/`mod`, e il
  costo dell'interprete per pcode la nasconde in gran parte; ARM64 (questa macchina) non ha il
  problema. Non si misura qui; resta un rischio noto per Windows/x86.
- [Un built-in dimenticato tronca in silenzio] → `-Wconversion` durante l'apply, e la fixture
  prova un valore oltre i 32 bit su ogni built-in con un parametro `int`.

## Migration Plan

`.pcd` vecchi: nessuna differenza di formato (gli operandi sono testo). Fixture da aggiornare:
`test/int_div` (estremi a 64 bit) e `test/datetime_methods` (i due `result out of int range`
diventano numeri).
