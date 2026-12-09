# Proposta: variabile dichiarata nella testa dei cicli

## Why

Le variabili di `for`, `for each` e delle comprehension (array e dict) devono essere dichiarate
**prima**, nel contesto corrente, e dopo il ciclo restano con l'ultimo valore. Per un ciclo è una riga
in più e un nome che sopravvive al suo uso. Per una comprehension, che è un'espressione, è peggio:
serve un'istruzione `var` prima dell'espressione, e la variabile resta in giro dopo. Il linguaggio
ha già due costrutti che dichiarano la propria variabile, con il tipo, solo per il proprio corpo:
`catch (T e)` (una variabile di blocco, change scope-di-blocco) e il quantificatore `all`/`exists`
deciso in `purefunctions.cpl` §15. I cicli sono rimasti l'eccezione.

## What Changes

- **Regola unica**: un **tipo** nella testa dichiara una variabile che vive solo nel ciclo o
  nell'espressione. Senza tipo il nome è una variabile esistente, come oggi: nessun programma
  esistente cambia significato.
  ```
  for int i := 1 to 10 ... end                        (anche downto, step)
  for each int v in a ... end
  for each str s, int p in ["alfa", "beta", "gamma"] ... end
  [v * 2 for each int v in a]
  [s for each str s, int p in a with p > 0]
  {k:v for each int v, str k in d}
  {x:y for each int x : str y in A : B}
  ```
- **Due variabili, una regola**: quando la testa ha due variabili (`v, k` del `for each` e delle
  comprehension, `v:w` della dict comprehension parallela) sono **entrambe dichiarate** (ognuna con il
  suo tipo) o **entrambe esistenti**. Una testa che ne dichiara una sola è un errore di
  **compilazione**, contato nel codice d'uscita, con un messaggio in inglese che nomina le due
  variabili.
- **Visibilità**: una variabile dichiarata nella testa è una **variabile di blocco** (nome nascosto
  `v.<n>`, come quella del `catch`): visibile nel corpo del ciclo e nella sua condizione `with`; in una
  comprehension nell'espressione (`e`, oppure `ke` e `ve`) e nella condizione `with`, **non** nella
  collezione. Dopo l'`end`, o dopo la parentesi che chiude la comprehension, il nome non esiste più.
- **Conflitti**: valgono le regole della change scope-di-blocco. Un nome già dichiarato nello stesso
  corpo (un blocco esterno aperto, la funzione con i parametri, il modulo) è `name 'x' is already
  declared outside this block`; un ciclo annidato può dichiarare un nome diverso, e un ciclo
  **successivo** può dichiarare di nuovo lo stesso nome.
- **Tipo**: i valori assegnati a ogni giro seguono le regole di `:=` con il tipo della testa
  (promozione int -> float sempre, controllo con `--typecheck`), come oggi con il tipo della
  dichiarazione. Per il `for` restano gli errori di oggi su inizio, fine e passo non `int`.
- Le regole delle forme senza tipo restano quelle di oggi: variabile dichiarata nel contesto
  corrente, ultimo valore conservato dopo il ciclo.

## Capabilities

### New Capabilities

- `loop-variable-declaration`: la variabile dichiarata nella testa di `for`, `for each` e
  comprehension: forma con il tipo, visibilità, regola delle due variabili, conflitti con altri nomi,
  controllo di tipo a ogni giro.

### Modified Capabilities

- `for-statement`: "La variabile di ciclo SHALL essere già dichiarata" e il valore dopo il ciclo
  valgono solo per la forma senza tipo.
- `foreach-statement`: lo stesso per la variabile del valore e della chiave e per il loro valore dopo
  il ciclo.
- `array-comprehension`: le variabili possono essere dichiarate dalla comprehension stessa e in quel
  caso non esistono fuori dall'espressione.
- `dict-comprehension`: lo stesso, in entrambe le forme (`v,k` e `v:w`).

## Impact

- `cpl2.gram`: forme con il tipo nelle teste di `for` (`for_var`), `for each` (`foreach_in`) e delle
  comprehension (`dcompr_in`, `dcompr_zip`, la testa dell'array comprehension); un blocco che si apre
  prima della testa (per le comprehension, intorno all'espressione); `cpl2.c`/`cpl2.h` rigenerati. Da
  provare con lemon: dopo `for each`/`for` un `ID` può essere un nome o un tipo (classe, alias,
  `a.b`, `array[int]`), deciso dal token successivo; nessun conflitto ammesso.
- `parser.c`: dichiarazione della variabile nascosta (il meccanismo di `catchApri`/
  `variabileDiBlocco`), regola delle due variabili, `controllaForeach`/`foreachTesta`/`for_init` con il
  nome nascosto, righe nuove in `testiToken[]` se servono token nuovi.
- `interpreter.cpp`: nessun pcode nuovo previsto (`BLOCK_VAR` dichiara la variabile, poi `FOR_TO`/
  `FOREACH_VAR` come oggi); da confermare nel design.
- `verify.cpp`: il tipo dichiarato della variabile di ciclo è informazione per le variabili di
  `for each` (oggi "un valore qualunque"); il p-code dei programmi esistenti non cambia.
- Test: un fixture nuovo con i tre costrutti e i casi d'errore runtime in `try`/`catch`; un `_err`
  compile-only per gli errori di compilazione (una sola variabile dichiarata, conflitti di nome);
  `cmp` del p-code dei fixture esistenti, che non deve cambiare.
- `AGENTS.md`: paragrafi di `for`, `for each`, comprehension e "Block scopes".
