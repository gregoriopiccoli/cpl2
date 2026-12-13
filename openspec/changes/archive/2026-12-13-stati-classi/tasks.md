# Tasks

## 1. Misure di partenza

- [x] 1.1 Prima di toccare il codice salvare il p-code di tutte le fixture di `test/` e misurare con callgrind `fib(22)`, un ciclo di chiamate di metodi e un ciclo di `o.x :=` su una classe senza `with`; annotare gli `Ir`

## 2. Pcode

- [x] 2.1 Aggiungere `CLASS_WITH` (149), `GUARD` (150), `STATE_PRE` (151) in `pcodes.h` (`MAX_PCODE` 151) e in `pcodes.c`; verificare con `make` che `asm` stampi i tre nomi su un `.pcd` scritto a mano

## 3. Compilatore

- [x] 3.1 In `cpl2.gram` sostituire la regola del `with` di classe con `with_classe_apri`/`with_testa` (nome facoltativo) e `classcmd ::= with_testa classcmd_list END EOL`; rigenerare `cpl2.c`/`cpl2.h` e verificare che lemon esca con 0 senza conflitti
- [x] 3.2 In `parser.c` aggiungere la pila dei blocchi nello scope della classe: apertura con lo scope di funzione per la condizione, emissione di `CLASS_WITH "<k> <padre> <riga> [<Nome>]"`, chiusura all'`end`; verificare con `./asm` sulla classe `File` di `stati.cpl` che non resti codice della condizione nel corpo
- [x] 3.3 Spostare le condizioni nelle funzioni nascoste `with.<k>` in fondo al corpo, insieme a `campi.init`; verificare con `./asm` l'ordine e che una classe senza `with` dia il p-code di prima
- [x] 3.4 Emettere `STATE_PRE "<Classe> <k>"` all'inizio del corpo dei metodi dentro un blocco (prima dei salvataggi di `old` e dei `pre`) e `GUARD "<k> <nomi>"` dopo le `var` dentro un blocco; verificare con `./asm` un metodo con `pre` e `old` e una `var` con due nomi
- [x] 3.5 Errori contati: `Init cannot be inside a with`, `an attribute inside a with cannot have an initializer`; verificarli in `test/stati_classi_err.cpl` (compile-only, attesi nei commenti) controllando a mano messaggi, posizioni e codice d'uscita

## 4. Interprete

- [x] 4.1 `CLASS_WITH`: registro `classObj::stati`, membro costante con `statoType` per uno stato con nome; `cercaStati()` a `ENDCLASS` prima di `expandBaseClasses`; verificare che `File.Opened` stampi `<m>.File.Opened` e che uno stato omonimo di un membro dia `name already in context`
- [x] 4.2 `classObj::statoVale` (catena dall'esterno, cortocircuito, condizione non bool) e i due messaggi con e senza nome; `STATE_PRE` che la usa sul `this` del frame; verificare chiamata fuori stato, nome nudo, metodo preso prima, `inherited`, stato senza nome
- [x] 4.3 `statoType` come `tipo`: `contieneValore` (con interprete la condizione, in sonda solo la classe), `accettaSottotipo` sulla catena, `classObj::accettaSottotipo` per gli stati delle sue classi; verificare `is`, `switch type`, parametri con `-c`, vincoli dei generici
- [x] 4.4 Predicato sull'istanza in `instanceObj::loadDirect` (`obj::statoDiClasse()`): verificare `f.Opened`, `this.Opened`, `Opened` nudo in un post, e `f.Opened := true` rifiutato come nome costante
- [x] 4.5 `GUARD` e `FLAG_GUARDATO`: controllo nel ramo veloce di `STOREX` (`flagStoreX`) e in `instanceObj::storeDirect`; verificare scrittura nello stato, fuori stato (messaggio e riga), lettura libera
- [x] 4.6 `procObj::protetto` da `makeProcOrFunc` e la regola delle ridefinizioni in `expandBaseClasses`; verificare il caso rifiutato e quello ammesso

## 5. verify

- [x] 5.1 Righe in `effetto()` per i tre pcode (`STATE_PRE` opaco) e `STATE_PRE` nella testa in `dividiInUnita`; verificare con `VERIFY_UNITA=1` e il finto solver sulla classe `File` che nessuna unità sia `unsupported` e che la testa di `read` includa `STATE_PRE`

## 6. Test

- [x] 6.1 `test/stati_classi.cpl` + `.out`: la classe `File` di `stati.cpl` resa eseguibile (corpi scritti, `open` con gli stati), stati annidati e senza nome, condizioni che chiamano una func del modulo e un metodo della classe, `is`, `switch type`, predicato, transizioni, derivata, generico con vincolo di stato, e gli errori a runtime in blocchi `try`/`catch` (pre implicito, attributo protetto, condizione non bool, ridefinizione rifiutata dove si può prendere); verificare con `./runtest`
- [x] 6.2 `test/stati_classi_err.cpl`: i casi che un `try` non prende (classi che falliscono alla definizione, errori di compilazione nei commenti) e un caso non preso con la riga di stderr attesa
- [x] 6.3 `test/verifica/stati_classi.cpl` + `.ver` scritto a mano dove serve z3, segnalando che va rigenerato dove z3 c'è

## 7. Documentazione

- [x] 7.1 `AGENTS.md`: paragrafo "Class states" (sintassi, pcode, runtime, regole, messaggi, costi misurati, cosa non è fatto), conteggio dei pcode implementati e `MAX_PCODE`; verificare con `grep` che il `with` di classe non sia più descritto come senza semantica
- [x] 7.2 `stati.cpl`: segnare come DECISO e IMPLEMENTATO quanto fatto (5.5, 5.5.a con il nome facoltativo, 5.8 proposte 1, 2, 3, 4, 5) e lasciare aperto il resto; verificare che l'esempio in cima ora compili, o annotare cosa manca

## 8. Verifica d'insieme

- [x] 8.1 `make && ./runtest`: tutti i test passano
- [x] 8.2 Ricompilare le fixture esistenti e confrontare con il p-code salvato in 1.1: identico
- [x] 8.3 Callgrind sugli stessi programmi di 1.1: stesso `Ir` per chiamata e per scrittura
- [x] 8.4 `openspec validate stati-classi --strict`
