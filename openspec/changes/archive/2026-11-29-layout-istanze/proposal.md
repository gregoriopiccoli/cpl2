# Proposal

## Why

Dopo `frame-predimensionato` i frame delle chiamate usano il layout della loro funzione, ma le
istanze hanno ancora un layout proprio: ogni istanza costruisce la sua mappa nome -> posizione
man mano che i campi e i metodi vengono materializzati al primo accesso, e ogni accesso per
nome fa due ricerche (nell'istanza, poi nella classe). Le posizioni di uno stesso campo
cambiano da istanza a istanza secondo l'ordine di accesso, e questo impedisce il passo
successivo indicato da `purelexical.cpl` 12.4 e 13.3: l'inline cache di `LOADX`/`STOREX`
(una riga ricorda classe e posizione), che richiede posizioni uguali per tutte le istanze
della stessa classe. Con la regola lessicale i membri sono tutti dichiarati (12.1): il layout
di un'istanza e' quello della sua classe.

## What Changes

- Un'istanza usa il **layout della sua classe**: i nomi della classe (propri nell'ordine del
  corpo, poi quelli ereditati nell'ordine delle basi, come li aggiunge gia'
  `expandBaseClasses`) con le stesse posizioni. La creazione di un'istanza non costruisce
  piu' alcuna mappa: dimensiona i vettori dei valori e dei tipi sul layout della classe.
- La **materializzazione pigra resta**: uno slot vale la sentinella `theUninit` finche' il
  campo o il metodo non viene letto o assegnato la prima volta; a quel punto prende il valore
  (o il metodo legato all'istanza) e il tipo dalla stessa posizione della classe, senza una
  seconda ricerca per nome. Gli slot non materializzati restano invisibili come gli slot non
  dichiarati di un frame.
- **Unico effetto visibile**: la stampa di un'istanza elenca i campi gia' materializzati
  nell'ordine del layout della classe invece che nell'ordine del primo accesso.
  `test/istanza_print.out` cambia di conseguenza. **BREAKING** solo per chi confronta la
  stampa di un'istanza.
- Gli accessi per posizione controllano i limiti del vettore dell'istanza: se il layout della
  classe fosse cresciuto dopo la creazione dell'istanza (oggi non succede da sorgente: nel
  corpo di una classe il nome della classe non e' visibile) l'istanza estende i suoi vettori
  invece di leggere fuori dai limiti.

Fuori da questo change: inline cache di `LOADX`/`STOREX` (il prossimo passo, reso possibile da
questo), layout condiviso dei moduli, materializzazione anticipata dei campi, accesso
posizionale ai campi da parte del compilatore.

## Capabilities

### New Capabilities
(nessuna)

### Modified Capabilities
- `interpreter-contexts`: le posizioni dei nomi di un'istanza sono quelle del layout della
  classe (non l'ordine di materializzazione); la stampa di un'istanza segue quell'ordine; si
  aggiunge il requisito sulle istanze che condividono il layout della classe.

## Impact

- `interpreter.cpp`: `contextObj` (accesso al layout proprio di una classe, controllo dei
  limiti negli accessi per posizione, estensione dei vettori), `instanceObj` (costruttore,
  `loadDirect`, `storeDirect`, `print`).
- Nessuna modifica a compilatore, grammatica, pcode, `asm` o formato `.pcd`.
- Test: `test/istanza_print.out` aggiornato; nuovo test con ereditarieta', istanze multiple
  della stessa classe, metodi che leggono campi.
- Prestazioni: un micro-benchmark a oggetti (creazione di istanze e accessi a campi e metodi)
  prima e dopo; `fib(32)` non deve peggiorare.
- `AGENTS.md`: sezione "Wiring" sui contesti.
