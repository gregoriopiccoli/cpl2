# Proposta: `switch type`

## Why

Una variabile di tipo unione (`var int|str v`) può contenere valori di tipi diversi, e oggi per
trattarli bisogna scrivere una catena di `if (v is int) ... elseif (v is str) ...`. È verbosa, valuta
l'espressione a ogni test e non dice al lettore (né al verificatore) che i rami sono alternative sullo
stesso valore. Lo `switch` sceglie già un ramo per valore: manca la stessa forma per tipo.

## What Changes

- Nuova istruzione:
  ```
  switch type <expr>
  case int
    ...
  case str, float
    ...
  case nil
    ...
  else
    ...
  end
  ```
  Il selettore si valuta **una volta**. Ogni `case` elenca uno o più **tipi**, qualunque espressione di
  tipo ammessa da `is`: base, `T!`, unioni, `array[...]`, `dict[...]`, tuple, firme, classi, enum,
  alias, tipi `with`. Si esegue il **primo** `case` con un tipo che contiene il valore, poi si prosegue
  dopo l'`end`. Senza corrispondenze si esegue l'`else` se c'è, altrimenti niente.
- L'appartenenza segue le **regole di `is`** (`(v is T)`), come il `catch` delle eccezioni:
  - `nil` appartiene solo a `any`;
  - un contenitore aperto si controlla elemento per elemento;
  - una classe contiene le istanze delle classi derivate e conformi;
  - il predicato di un tipo `with` si esegue sempre.
- `case nil` è il caso del valore `nil`: corrisponde solo a `nil`, che con le regole di `is` non
  apparterrebbe a nessun tipo tranne `any`.
- Un `case` con un'espressione che non è un tipo (un nome che vale `3`) è un errore a runtime quando
  quel `case` viene provato: `switch type: 3 is not a type`.
- I rami sono blocchi, come quelli dello `switch` (scope di blocco).
- Nella forma `switch type`, `case` accetta solo tipi o `nil`; nello `switch` normale restano le
  costanti. Una costante in un `switch type` e un tipo in uno `switch` normale sono errori di
  sintassi. Lo `switch` per valore non cambia: stesso p-code.
- Un pcode nuovo, `CASE_TYPE <label>`: toglie il tipo dalla pila e salta se il selettore, che resta
  sulla pila, gli appartiene. `case nil` usa il `CASE` esistente con la costante `nil`.
- `verify` modella `CASE_TYPE` come `IS`: con `int`, `int!`, `bool`, `bool!`, `any` il ramo sa il tipo
  del selettore (e quindi della variabile letta, se il selettore è una variabile non riassegnata); con
  gli altri tipi il test è opaco.

## Capabilities

### New Capabilities

- `type-switch`: l'istruzione `switch type`, i `case` con tipi e `case nil`, le regole di
  appartenenza, l'errore per un `case` che non è un tipo, il pcode `CASE_TYPE`.

### Modified Capabilities

- `contract-verifier`: il test di tipo di `CASE_TYPE` nei rami (stesso modello di `IS`).

## Impact

- `cpl2.gram`: `switch_stm` con la testa `SWITCH TYPE expr EOL`, una lista di `case` con tipi
  (`type` e `NIL`); `cpl2.c`/`cpl2.h` rigenerati. Va provato con lemon: `TYPE` dopo `SWITCH` non può
  iniziare un'espressione, quindi non dovrebbe esserci conflitto.
- `pcodes.h`/`pcodes.c`: `P_CASE_TYPE`, con il primo numero libero al momento dell'implementazione
  (142 se `blocco-begin` non è ancora fatta, che prenota 142 e 143; altrimenti 144); `MAX_PCODE`.
- `interpreter.cpp`: `pcodeCaseType` (stesso `staIn` di `pcodeIs` con `regolaIs` e l'interprete
  corrente, messaggio proprio per un non-tipo), `case` in `makePCode()`, fuori da `pcodejump[]`.
- `verify.cpp`: `CASE_TYPE` in `eSalto`, `effetto()` e `passo()`.
- `asm`: il testo del pcode (ricompilato da `make`).
- Test: fixture nuovo `test/switch_type.cpl` + `.out` (errori runtime in `try`/`catch`), casi di
  sintassi in un `_err.cpl` compile-only, un caso in `test/verifica/`; `cmp` del p-code dei fixture
  esistenti.
- `AGENTS.md`: paragrafo su `switch type` vicino a quello dello `switch`, conteggio dei pcode.
