# Design

## Context

- **Grammatica.** `classcmd ::= WITH expr EOL classcmd_list END EOL` esiste senza azione: la
  condizione si compila nel corpo della classe e lascia un `bool` sulla pila. La forma "espressione
  seguita da un nome" c'è già nei tipi (`type int with this>0 positive`).
- **Precedenti da riusare.**
  - Gli inizializzatori degli attributi (`campiInitChiudi`, `varInitApri`): un'espressione del
    corpo della classe compilata come il corpo di un metodo e spostata, con `emit_rotate`, in un
    metodo nascosto col punto nel nome (`campi.init`).
  - A runtime `cercaCampi()` lo prende prima di `expandBaseClasses`, che non eredita i nomi col
    punto (`interpreter.cpp`, "nomi nascosti"). `eseguiInizializzatori` lo chiama come `methObj`
    con 0 argomenti.
- **Il tipo.** I tipi implementano l'interfaccia `tipo` (`contieneValore` con `verifica&`,
  `accettaSottotipo`); `classObj` è già un tipo, e `withType` esegue un predicato
  (`verifica.intp`, `interpCorrente`).
- **La testa dei metodi.** `corpo_eol` (`corpoApri`) segna l'inizio del corpo; `contrattiChiudi`
  mette i salvataggi di `old` all'inizio, prima dei `pre`. `PRE n` è `pcodeAssert`: con `n == 2`
  il messaggio è `pre: <msg>`.
- **La classe di un metodo a runtime.** `LOAD_INHERITED` la trova per nome in `prg->modulo` e,
  per una classe generica, risolve il template sull'istanza (`classeDelTemplate`).
- **I bit sui membri.** `layout::flag` ha `FLAG_COSTANTE=1` e `FLAG_LOCALE=2`. Il ramo veloce di
  `STOREX` controlla già un byte per entrambi (`erroreFlagStoreX`, freddo), e
  `instanceObj::storeDirect` controlla la costante.

## Goals / Non-Goals

**Goals:**
- Stati con e senza nome, annidati.
- `Classe.Stato` come tipo, e il predicato sull'istanza.
- Pre implicito per ogni via di chiamata, e protezione in scrittura degli attributi.
- Le regole di dichiarazione e quella delle ridefinizioni.
- Costo zero per classi e metodi senza `with`.
- `verify` che non si ferma.

**Non-Goals:**
- Il controllo che la condizione chiami solo funzioni pure. Arriverà con una change successiva:
  un modificatore come `local` che limita una funzione ai suoi parametri, mai per referenza.
  Fino ad allora la condizione può chiamare qualunque funzione o metodo.
- Obblighi `state of f` in `verify` e copertura degli stati (`stati.cpl` 5.5.a, 5.8 proposta 7).
- Riscrittura in `CALL <n> V`.
- Transizioni dichiarate (`Closed -> Opened`, `stati.cpl` 5.1).
- Restringimento della variabile dopo `if f.Opened`.
- Sotto-stati dichiarati da una derivata dentro uno stato della base (5.8 proposta 6).
- Stati dei tipi nativi (`file.File`).
- Lettura protetta degli attributi (5.4/8.d: si legge sempre).
- Unione implicita per i `with` senza nome (5.5.a regole 2 e 3): uno stato senza nome è solo una
  guardia.

## Decisions

**D1. Grammatica.** La testa diventa:
- `with_testa ::= with_classe_apri expr EOL` e `with_testa ::= with_classe_apri expr ID EOL`;
- `with_classe_apri ::= WITH`, la cui azione `withClasseApri` apre uno scope di funzione sopra
  quello della classe (come `varInitApri`) e segna la posizione nel buffer;
- `classcmd ::= with_testa classcmd_list END EOL`, la cui azione `withClasseChiudi` toglie il
  blocco dalla pila.

Va controllato che lemon non dia conflitti. Se `expr ID` ne desse, si usa `with_cond ::= lexpr`
come nei tipi. Il `WITH` dei tipi resta `with_apri`: non sono mai nella stessa posizione.

**D2. La condizione diventa una funzione nascosta per stato.** Alla riduzione di `with_testa`,
`withClasseTesta`:
1. chiude lo scope;
2. assegna al blocco il numero `k` (1, 2, ... per classe) e registra l'intervallo.

`campiInitChiudi` (che diventa `corpoClasseChiudi`) sposta ogni intervallo, nell'ordine del
testo, in `FUNC with.<k>` / `ENDPARM` / `result := <cond>` / `ENDFUNC`, in fondo al corpo
insieme a `campi.init`. Il nome col punto non si può scrivere nel sorgente e non si eredita, come
`campi.init`, quindi base e derivata con lo stesso `k` non si toccano.

La funzione contiene solo la condizione propria; la congiunzione la fa il runtime (D4). Così
ogni condizione si compila e si valuta una volta, con il cortocircuito dall'esterno.

**D3. Tre pcode nuovi** (149-151, `MAX_PCODE` 151, nessuno in `pcodejump[]`):
- `CLASS_WITH "<k> <padre> <riga> [<Nome>]"` (149), emesso nel corpo della classe all'apertura
  del blocco. `<padre>` è il `k` del blocco che lo contiene, 0 al primo livello; `<riga>` è
  quella del `with`. Registra lo stato in `classObj::stati[k]` = `{padre, riga, nome}`. Con il
  nome dichiara un membro costante `<Nome>` (marcato come gli altri nomi dichiarati, change
  nomi-dichiarati-costanti) il cui valore è un `statoType{classe, k}`. Un nome già presente dà
  `name already in context`.
- `GUARD "<k> <x1> <x2> ..."` (150), emesso dopo una `var` dentro un blocco, con i nomi raccolti
  da `var_list` (come `varLocaleChiudi`). Marca `FLAG_GUARDATO` (=4) sulla posizione di ogni nome
  nel layout della classe e registra `classObj::guardie[pos] = k`.
- `STATE_PRE "<Classe> <k> <metodo>"` (151; il nome del metodo serve al messaggio, il frame non
  conosce la sua funzione), emesso da `corpoApri` come primo pcode del corpo di un
  metodo dentro un blocco, prima dei `pre` espliciti. Trova la classe come `LOAD_INHERITED` (per
  nome in `prg->modulo`, con il template risolto sull'istanza), prende `this`
  (`istanzaThis()`) e valuta la catena di `k`.

**D4. Valutazione della catena** (`classObj::statoVale(k, ist, interp&)`, `noinline`):
1. costruisce la catena da `stati[k]` risalendo i padri, e la visita dall'esterno;
2. per ogni livello chiama la funzione `with.<k>` della classe, presa a `ENDCLASS` prima di
   `expandBaseClasses` (`cercaStati()`, come `cercaCampi()`), come `methObj` sull'istanza con 0
   argomenti, sullo stack dell'interprete corrente, come fa `eseguiInizializzatori`;
3. un risultato che non è un `bool` dà `with: the condition is not a bool: <v>`;
4. restituisce il primo `k` falso, oppure 0.

Il messaggio usa quel `k`: `the instance is not in state <m>.<C>.<Nome>` se ha un nome,
altrimenti `the instance is not in the with state of line <riga> of <m>.<C>`. Davanti va il nome
del metodo (per `STATE_PRE`, preso dal `procObj` del frame) o dell'attributo (per `GUARD`).
L'errore di `STATE_PRE` cade sulla riga del `LINE` precedente, cioè quella della dichiarazione
del metodo.

**D5. `statoType`** (in `interpreter.cpp`, vicino a `withType`) implementa `tipo` ed è tracciato
(la classe):
- `genere()` è quello delle classi;
- `contieneValore(v, ver)`: `nil` segue le regole delle classi; altrimenti `v` deve essere
  un'istanza che `derivaDa(classe)` e, con un interprete (`ver.intp`), `statoVale(k)==0`. Senza
  interprete (sonda) conta solo la classe, come `withType`.
- `accettaSottotipo(s)`: vero solo se `s` è un `statoType` della stessa classe il cui `k` è
  uguale al proprio o annidato in esso (risalendo i padri). Una classe non è mai sottotipo di
  un suo stato. Le derivate ereditano lo stesso oggetto `statoType`, quindi `D.Opened` è
  `File.Opened`.
- `sottotipo(statoType, C)` vale perché `classObj::accettaSottotipo` accetta un `statoType` la
  cui classe `derivaDa(C)`.
- `print()` dà `<m>.<C>.<Nome>`.

`is`, `switch type`, `--typecheck`, i parametri e i vincoli dei generici passano tutti da
`staIn`/`sottotipo`, quindi non servono altri rami.

**D6. Il predicato sull'istanza.** In `instanceObj::loadDirect`, quando il membro della classe
è un `statoType` (un virtuale `obj::statoDiClasse()`, `nullptr` di default, sul modello di
`templateDiMetodo()`), si restituisce `theTrue`/`theFalse` da `statoVale` invece di
materializzare lo slot. Il ramo è nel `default` già esistente, quindi i campi normali non pagano.
`classObj::load` lascia il tipo. La scrittura resta quella di un nome costante.

**D7. La protezione degli attributi** usa il bit `FLAG_GUARDATO`:
- nel ramo veloce di `STOREX` il test sul byte dei flag copre già i bit: `erroreFlagStoreX`
  diventa `flagStoreX`, che per `FLAG_GUARDATO` valuta lo stato e, se vale, esegue la scrittura
  invece di lanciare;
- `instanceObj::storeDirect` (nome nudo in un metodo, `STOREX` mancato) controlla il bit insieme
  a quello di costante.

Le scritture per posizione (`STORE_LOCAL`, `STORE_MODULE`) non raggiungono mai un'istanza, quindi
non c'è un terzo percorso. Gli inizializzatori sono vietati dentro un `with` (errore di
compilazione), quindi la costruzione non incontra attributi protetti.

**D8. Errori del compilatore.** La pila dei blocchi aperti sta nello scope della classe
(`scope::with`, con `k` e nome). `funcname`/`procname` dentro un blocco ricordano il `k` per
`corpoApri`; `procname` con `Init` dà `Init cannot be inside a with`; `var_init_apri` dentro un
blocco dà `an attribute inside a with cannot have an initializer`. Sono tutti contati, nella
posizione del nome. Il compilatore non anticipa i nomi doppi: lo fa già il runtime.

**D9. Ridefinizioni.** `makeProcOrFunc`, saltando il corpo, segna `procObj::protetto` se il
primo pcode del corpo è `STATE_PRE` (il flag viene copiato in `methObj` e simili come
`firmaT`). In `expandBaseClasses`, un metodo proprio `protetto` che prende il posto di un metodo
ereditato con lo stesso nome dà `class <m>.<D>: <f> redefines a method inside a with: a
redefinition can only widen the state`. Una ridefinizione non protetta è sempre ammessa.

**D10. `verify`.**
- Righe in `effetto()`: `CLASS_WITH` e `GUARD` senza effetto sulla pila; `STATE_PRE` senza
  effetto sulla pila e opaco (conta come una chiamata, quindi percorso approssimato).
- `dividiInUnita` include `STATE_PRE` nella testa (`testaFine`), come i `PRE`: servirà a
  `CALL <n> V`, che lo salta insieme ai `pre`.
- Le funzioni `with.<k>` sono unità come le altre.

**D11. Versione del p-code.** Resta `0.0.2`: i pcode aggiunti non cambiano quelli esistenti, e il
p-code già compilato si esegue come prima. È lo stesso trattamento dei pcode aggiunti finora; la
regola delle versioni riguarda i cambi di formato.

## Risks / Trade-offs

- [Costo di un metodo protetto] → ogni chiamata paga una chiamata nascosta per livello della
  catena (centinaia di `Ir`). È il prezzo del controllo sempre acceso; `CALL <n> V`
  (`verifica_ottimizzazioni.cpl`) è il modo previsto per toglierlo dove è dimostrato.
- [Inlining di `instanceObj::loadDirect`/`storeDirect` e di `procObj::call`] → i rami nuovi sono
  `noinline` e freddi, e c'è un solo nuovo sito per `statoVale`; callgrind su `fib(22)`, sul ciclo
  di metodi e su un ciclo di `o.x :=`, prima e dopo.
- [Scrittura degli attributi durante una transizione] → l'ordine conta (prima `status`, poi
  `mode`; in chiusura prima `mode`, poi `status`). È voluto e va scritto in `AGENTS.md` con un
  esempio.
- [Predicato rivalutato] → `is` e `-c` danno la risposta del momento: `var File.Opened g := f`
  resta valida anche dopo `f.close()` (`stati.cpl` 8.h, aperta).
- [Condizioni con chiamate non pure] → fino alla change delle funzioni pure, una chiamata con
  effetti nella condizione li ripete a ogni controllo (pre implicito, `is`, `-c`, predicato,
  scrittura di un attributo protetto). È un comportamento ammesso e documentato, non un errore.
- [Condizioni che leggono altri stati o chiamano metodi protetti] → `with Opened and x > 0
  Pronto` legge il predicato `Opened` dall'istanza ed è ammesso. Una condizione che chiama un
  metodo dentro lo stesso stato (o uno stato che la contiene) ricorre all'infinito, perché il
  pre implicito del metodo rivaluta la condizione; lo stesso vale per un ciclo fra stati. Non si
  controlla, come per i `with` dei tipi, che non hanno una guardia contro la ricorsione.
