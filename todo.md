DA FARE: (87)

90. for each su un'istanza: come deve essere fatta una classe per poterla scorrere (oggi serve un metodo generatore, come Rows() di sqlite.ResultSet)
89. due problemi in "elaborate" per avere "reads" e "modifies": non funziona se la riga è \ e non mette gli attributi della classe in reads
88. un modulo può delegare? utile per singleton

87. modulo ipc, il seguito: prova su Windows; altre macchine; Serve in un thread (parllelism.cpl 12.4)

85. modulo socket, il seguito: prova su Windows; IPv6; aspettare piu' socket insieme (con i thread)

55. copia e indici, il seguito: Clone superficiale (Clone(deep := false)) e Freeze(); un Clone scritto
    che vede le copie gia' fatte (condivisioni conservate anche li'); intervalli (a[1:3]), indici
    negativi, @a[i, j]; unioni e T! scritti dopo la virgola in un'espressione (oggi un alias)
50. invarianti, il seguito: verify sugli invarianti delle classi generiche e di altri moduli; il controllo quando un attributo
    cambia attraverso @x o un contenitore condiviso; old negli invarianti; invarianti dei blocchi
    begin; gli invarianti di repeat e quelli con un quantificatore come ipotesi in verify
44. leggi: come ipotesi in verify anche quelle con il corpo, di classi e di metodi, e quelle in cui
    nessuna chiamata del soggetto lega tutti i parametri (la disuguaglianza triangolare); dimostrarle
    in verify; campioni generati invece che scritti a mano, esempi con argomenti per nome/@/spread,
    leggi di soggetti generici e di metodi, leggi ereditate
43. chiamate implicite in un contesto puro (accessori, Slice/Storeslice, Eq, predicati with, pre
    implicito degli stati, inizializzatori): oggi non sono controllate
42. uguaglianza fra istanze, il seguito: la forma riflessa (1 = p che chiama p.Eq(1)), < fra istanze
    (un Compare?), una stampa propria delle istanze nei messaggi (i fallimenti delle leggi mostrano
    <instance of m.point>)
31. semplificare raise con una cosa del tipo "check 0<=l<dim : 'Out of bound'"
30. implementare il verifier che cambia le call mettendo il flag "non controllato"
29. ribaltamento x! anche nei costruttori tipizzati (array[int](a!), dict[int](d!)), se servira'
28. le altre proprieta' dei built-in come accessori get_X (Year, Month, Day, DayOfWeek, DayOfYear,
    IsLeapYear, DaysInMonth, Hour, Minute, Second, Millisecond, Date, Time, Value, Message,
    Module, Line); un messaggio piu' chiaro di "call (with interpreter) not implemented" quando
    si chiama un valore non chiamabile (es. s.Len())
27. accessori get_X/set_X anche sul nome nudo X nei metodi (ora solo o.X e this.X), e una coppia
    get/set che soddisfa un campo di un'interfaccia <a> (purelexical.cpl 1347)
26. le istanze come chiavi di dict: la chiave e' il print(), e tutte le istanze di una classe
    stampano `<instance of m.C>`, quindi finiscono sotto la stessa chiave
36. come fare ! nel tipo or? (dal commento in testa a interpreter.cpp)
35. GC parallelo? (dal commento in testa a interpreter.cpp)
13. fare ridefinizione di variabili (cambio tipo)
61. la stampa (?) di un array o dizionario che contiene se stesso va in ricorsione infinita e fa cadere
    l'interprete (dictObj::print, arrayObj::print): stampare [...] / {...} alla seconda visita
60. serializzazione: classi generiche, ToData/FromData, attributi esclusi, file.Save(v, nome)
58. un modulo random (numeri casuali, non puro)
63. verify come -c: le voci aperte di verify.cpl (le parti segnate RESTA)

FATTO:

88. togliere i pasticci per la compatibilità dei pcode, verrà introdotta quando cpl2 sarà davvero usato, per ora non interessa

86. modulo ipc, con i gruppi di server (fatto: change modulo-ipc)

84. fare modulo socket (fatto: change modulo-socket)

83. come si mostra che una classe in una zona è in uno stato specifico? (una specie di assert con state, es: "state f.Opened")

82. Done e Call come metodi speciali

81. -? nelle classi

75. fare traduzione super-semplice in c++, di fatto traduzione dei pcode, così si tratta di oggetti che 
    possono implementare tutto quello che si riesce a fare in cpl

80. change with-verify: tipi with del modulo come base piu' predicato: ipotesi sui parametri, obbligo type of x, is.
    Archiviata (2026-12-23-with-verify)

79. change vincoli-verify: obblighi constraint T of f e type arguments of f; le generiche con vincoli si risolvono.
    Archiviata (2026-12-23-vincoli-verify)

78. change astratte-verify: obbligo implementation of f: la chiamata certa di un'astratta.
    Archiviata (2026-12-23-astratte-verify)

77. change moduli-verify: i moduli importati si leggono: import q, name x of q, chiamate q.f(x).
    Archiviata (2026-12-22-moduli-verify)

76. change invarianti-classe-verify: obbligo invariant of C, invarianti di classe come ipotesi.
    Archiviata (2026-12-22-invarianti-classe-verify)

75. change contenitori-verify: obblighi type of element e modifiable, esito proved assuming containers.
    Archiviata (2026-12-22-contenitori-verify)

74. change argomenti-nome-verify: obbligo arguments of f; chiamate con nomi, @v, variadici e default risolte.
    Archiviata (2026-12-22-argomenti-nome-verify)

73. change stati-verify: obblighi state of C.m e state for x, gli stati come tipi e predicati.
    Archiviata (2026-12-21-stati-verify)

72. change costanti-modulo-verify: il valore delle costanti letterali del modulo nelle funzioni.
    Archiviata (2026-12-21-costanti-modulo-verify)

71. change chiamate-metodi-verify: i metodi su un ricevente esatto si risolvono.
    Archiviata (2026-12-21-chiamate-metodi-verify)

70. change attributi-verify: operatori sui generi, tipo e valore degli attributi, proved assuming attributes.
    Archiviata (2026-12-21-attributi-verify)

69. change indici-chiavi-verify: obblighi index e key, lunghezza simbolica dei contenitori.
    Archiviata (2026-12-21-indici-chiavi-verify)

68. change nomi-membri-verify: name x nei metodi, obbligo member x of C (o.x, o.x := v, C.x).
    Archiviata (2026-12-20-nomi-membri-verify)

67. change cicli-verify: obblighi for <i> e for each (passo, interi, collezione, chiave, lunghezze).
    Archiviata (2026-12-20-cicli-verify)

66. change unioni-alias-enum-verify: type of x, is e switch type per unioni, alias ed enum del modulo.
    Archiviata (2026-12-20-unioni-alias-enum-verify)

65. change domini-builtin-verify: gli errori di dominio dei built-in sono obblighi "pre of <f>" e
    "overflow" alla chiamata; decisi sugli interi, mai proved su valori non modellati (lunghezze,
    date, float, stringhe calcolate), refuted quando l'errore e' certo. Archiviata (2026-12-20-domini-builtin-verify)

64. change argomenti-builtin-verify: verify conosce le firme dei built-in (tabella testiFirme, come
    l'interprete le stampa; verify_test.sh la confronta con l'interprete): obblighi "argument p of
    f" e "arguments of f", risultato del tipo dichiarato, nessun effetto per i built-in puri.
    Archiviata (2026-12-20-argomenti-builtin-verify)

62. change verifica-dichiarazioni-classi: in verify l'obbligo "class C" per ogni classe del modulo,
    con le regole di ENDCLASS dell'interprete (nomi bloccati, attributi ereditati, ridefinizioni
    pure/with/generiche, metodi speciali, accessori, conformita') e la riga "error:"; verify rifiuta
    un .pcd con PCODEEND <n>, n > 0 (t.cpl: diceva "1 proved"). Archiviata (2026-12-20-verifica-dichiarazioni-classi). Nota verify.cpl con tutto quello
    che verify non fa ancora

59. change serializzazione: f.Save(v) e f.Retrieve() su file.File, formato di testo compatibile con
    cpl (note e decisioni D1-D8 in serialization.cpl), riferimenti O<n> per istanze e contenitori,
    istanze rilette senza Init con gli inizializzatori, modulo caricato come un import; file.MemFile,
    file in memoria sottotipo di File, con SetText/Text. Manuale moduli 4.2. Archiviata
    (2026-12-20-serializzazione)
57. change modulo-math: il modulo nativo puro math (import math): costanti Pi, E, Inf; Exp, Ln, Log
    (base 10 o base), Log2, Pow, Sqr, Sqrt, Cbrt, Hypot, trigonometria (Sin...Arctan2, Sinh, Cosh,
    Tanh, Radians, Degrees), Abs, Sign, Min, Max, Clamp, Gcd, Lcm, Floor, Ceil, Round, Trunc, IsNan,
    IsInf, IsFinite. Interi che restano interi dove ha senso, errore di dominio (nan da argomenti non
    nan), infinito IEEE. NATIVE_MODULE_PURO, P_NOTFLOAT/P_NOTNUM. Manuale moduli 4.1. Archiviata
    (2026-12-20-modulo-math)
56. change leggi-in-verify: in verify una chiamata di una func pura (o di un valore di un'astratta
    pura) con risultato int/bool e' una funzione degli argomenti (e dello stato, se riceve oggetti):
    due chiamate uguali danno lo stesso risultato, esito proved. Le leggi a una riga delle func e
    astratte pure sono ipotesi istanziate sulle chiamate dell'unita' (senza quantificatori, due
    giri): un obbligo dimostrato solo con loro e' "proved assuming laws", il riepilogo aggiunge
    "(<l> assuming laws)". Nessun .ver esistente cambiato; test/verifica/leggi_ipotesi.cpl;
    verify_test.sh riconosce il nuovo esito. Manuali: verify 4 e 5.6, leggi 7. Archiviata
    (2026-12-20-leggi-in-verify)
54. change indici-multipli: a[i, j, k] e a[i, j, k] := v (pcode MULTISLICE/MULTISTORESLICE), la catena
    su array/dict/tuple, i metodi speciali Multislice/Multistoreslice(v, i...) delle classi; in
    un'espressione l'istanziazione con la virgola passa da MULTISLICE (decide il valore), quindi
    anche vector[int, n+1]() funziona. Archiviata (2026-12-19-indici-multipli); dopo l'archiviazione
    il requisito modificato di generic-syntax superava i 500 caratteri: diviso in due. In docs/generici
    (sezione 5) l'esempio del caso al limite: decide il valore, non il nome (g[int, 10] istanzia se g
    vale il template, indicizza se vale un array)
53. change clonazione: Clone() di array, dict, tuple e istanze, copia profonda (condivisioni e cicli
    conservati, stesso marchio, mai congelata: e' il Copy() rimasto dal const profondo); metodo
    speciale Clone delle classi (func senza parametri); senza Clone, la copia di default degli
    attributi, senza Init, con il controllo degli invarianti. Archiviata (2026-12-19-clonazione)
52. manuali in docs/ ricontrollati rieseguendo gli esempi (output di verify, commenti delle righe ?,
    blocchi "Output"): corretti l'output di cpl2-verify --all su conta (type of result), "Pila is not
    pure" in leggi, i metodi speciali che non possono essere generici (anche Slice, Storeslice, Eq)
51. specifiche openspec: le 13 che non passavano "openspec validate --specs --strict" (requisiti con
    piu' di 500 caratteri) divise in requisiti piu' piccoli, con gli stessi scenari e sei nuovi;
    ora passano tutte (88). Archiviate le change risultato-assegnato, const-profondo e invarianti
49. change invarianti: invariant di ciclo (in testa al corpo di while/for/for each/repeat, controllato
    a ogni valutazione della condizione) e di classe (dopo la costruzione, all'uscita delle chiamate
    esterne, dopo le scritture esterne, ereditati); verify fa l'induzione sugli invarianti di ciclo
48. change const-profondo (era la 45): const congela il valore (array, dict, tuple, istanze, in
    profondita'); p-code 0.0.3, la 0.0.2 si carica con il const superficiale
47. change risultato-assegnato: con -c una func T! che finisce con result nil e' un errore sulla riga
    dell'end; verify da' l'obbligo alla fine e usa il risultato non nil delle chiamate
46. verify conosce le astratte del modulo come tipo (type of f con <f>, il risultato della chiamata di
    un valore di tipo astratto); test/verifica/astratte_tipo.cpl
41. --repl: un post in coda alla fine di un pezzo incompleto dava "'post' must be at the start or at
    the end ..." invece di "incompleto" (codice 2); corretto in testaCorpo (con leggi-e-test)
40. un'astratta e' un tipo nominale (purefunctions.cpl 13.3): contiene le func/proc dichiarate <f>,
    anche attraverso un'altra astratta; si controlla con -c nei parametri, con is e switch type
    sempre. Esteso alle funzioni con corpo: discusso e scartato (2026-12-19)
38. uguaglianza fra istanze (change uguaglianza-istanze): il metodo speciale Eq, chiamato da = e
    <>; senza Eq l'identita'
37. leggi e test (change leggi-e-test): law <soggetto>.<nome>(parametri), <f> su una func/proc,
    l'istruzione test (leggi su campioni, esempi) e l'opzione --laws/-l; runtest passa --laws;
    manuale docs/leggi in cpl2.md
34. verify: un "pre of f" confutato stampa il controesempio con gli ingressi del chiamante (prima
    non stampava niente: chiamataRisolta non passava gli ingressi alla testa del chiamato); caso
    preDaIngresso in test/verifica/chiamate.cpl e in controesempi.cpl
33. manuali in docs/: aggiornati tipi, parametri, classi, generici, moduli, contratti (abstract,
    local, attributi const, stati delle classi, funzioni pure, freccia A >> B, post in coda,
    obblighi di verify) e rivisti i "Cosa non c'è ancora"; nuovo manuale "verify in cpl2.md";
    riferimento ai manuali in AGENTS.md
32. "post" anche in fondo a una proc/func, non solo all'inizio (change post-in-coda)
15. fare chiamata a metodi da classe da cui si eredita
14. fare metodi che devono essere ridefiniti per doppia eredità
25. variabili definite in un blocco
9. fare try-catch e usarlo anche per il check degli errori
22. fare i parametri per referenza
23. Init delle classi
21. generare gli interi sempre con "makeInt"
18. fare clocktime e datetime
20. fare --jit
19.  implementare  "from <module> import ..."
16. fare metodi di date: Year(),Month(),Day()
17. fare metodi di dizionari: Len, Has
4. la sintassi per i "tipi dipendenti": `type <base> with <predicato> <nome>` e la variante `not`
   girano. Il predicato e' p-code eseguito al controllo di tipo (con `--typecheck`), con `this`
   legato al valore controllato in sola lettura e i nomi del modulo dichiarante visibili; `is`
   lo valuta sempre. Restano fuori: le closure nel predicato (nessun frame esterno), una guardia
   alla ricorsione e `require`/`ensure` (change with-types: `test/with_types.cpl`,
   `test/with_types_stato.cpl`, `test/with_types_err.cpl`)

8. fare parametri posizionali
12. fare ridefinizione di metodi
3. pCode delle classi
10. fare esecuzione di import
11. check di tipo nelle assegnazioni: ogni variabile porta il tipo dichiarato e le
    scritture (STORE, STOREX, VAR_STORE, legatura dei parametri) verificano la
    compatibilita' — or/union, `any`/`?`, tipi `not` che rifiutano il nil — ma il check
    e' spento di default e si accende solo con `--typecheck`/`-c` (e col built-in
    `typecheck()` da sorgente); collaudo manuale dei rifiuti con `-c`
    (change type-checking: `test/type_check.cpl`, `test/type_check_err.cpl`)

7. non da errore quando dovrebbe aggiungere un nome che esiste già 
6. parametri con valori di default
1. specificare i file da compilare in cli
2. specificare i file da eseguire in cli
5. test test test test -> runner dei test `runtest` (change add-test-runner): coppia `.cpl`+`.out`
   per directory, confronto byte per byte sullo standard output, codice di uscita 0/1.
   Restano fuori perimetro: un formato di test piu' ricco (esito atteso, argomenti, stdin,
   timeout), il confronto dei listing p-code dentro il sorgente (resta manuale con `./cpl2-asm < x.pcd`),
   il difetto noto di `benchPcd()` e il ramo `--test`/`-t` dell'interprete (convive con `runtest`).

FATTO PRIMA (era nel commento in testa a interpreter.cpp, senza numero):

- check di tipo profondo nella is per proc/func
- check di tipo in assegnazione ad array e dizionari
- separare prg e interp, fare due oggetti GCed
- fare referenza a tipo di base anche per le stringhe e i float
- provare a fare un GC super-semplice mark e sweep, magari è più veloce
- La print di una procedura/funzione dovrebbe descriverla completamente, ora lo fa per le proc/func cpl ma devo riuscire anche per quelle c++
- Float e operazioni miste tra int e float
- fare controlli sui metodi quando si fa derivazione, controllare se due basi mettono lo stesso metodo
- chiamata di metodo della classe base
- ridefinizione obbligatoria di metodi ereditati da due classi diverse
- la print() di func/proc/class devono mettere il nome del modulo
- tipi definiti dall'utente
- operazioni negli array
- ridefinizione di metodi (override)
- fatta la gestione corretta del modulo in cui viene eseguito un metodo
- fatta la cache di Int, frame di Funzioni, frame di Procedure: guadagnato il 20%!
- assegnazione di int a float
- iniziato il tipo float
- array & dict comprehension
- fare il check di tipo su "result"
- gestione del programma iniziale come modulo e gestione della path impostata dal programma di partenza
- verificare il rilascio della memoria dei programmi di pcode
- provare fib in traduzione c++ -- FATTO e cavolo se corre!
- Fatto il Garbage Collector!
- Provato a riciclare gli interi ... ci si mette più tempo! Dovrò provare con la garbage collection. OTTIMO!
- Nil è meglio con nullptr o con uno specifico oggetto nil? per ora provo con un oggetto specifico così non è mai un puntatore non inizializzato ...
- Devo fare che le stringhe abbiano le loro operazioni ... prima prova di classe C++!
- fare trucco della compare per tipo e mettere le operazioni di confronto sulla compare
