// --- operazioni ---
#define P_PLUS         1
#define P_MINUS        2
#define P_MULT         3
#define P_DELEGATE     4  // DELEGATE "f g": attributi delegati (change delega). Senza operando era DIV, la / intera di prima: non si carica
#define P_MOD          5
#define P_UMINUS       6
#define P_IDIV         7

#define P_LT           8
#define P_LE           9
#define P_EQ          10
#define P_GE          11
#define P_GT          12
#define P_NE          13
#define P_LT_LT       14
#define P_LE_LT       15
#define P_LT_LE       16
#define P_LE_LE       17

#define P_NOT         18
#define P_AND         19
#define P_OR          20
#define P_IS          71

// --- costanti ---
#define P_NIL         21
#define P_TRUE        22
#define P_FALSE       23
#define P_INT_CONST      24
#define P_STR_CONST      25
#define P_FLOAT_CONST    26
#define P_DATE_CONST     27
#define P_DATETIME_CONST 28
#define P_TIME_CONST     29
#define P_ARRAY          30
#define P_DICT           31
#define P_TUPLE          32

// --- programma ---
#define P_LINE        33
#define P_LABEL       34
#define P_GOTO        35
#define P_IF_FALSE    36
#define P_IF_TRUE     37
#define P_IF_OR       38
#define P_IF_AND      39
#define P_CALL        40
#define P_POP         44
#define P_CASE       107   // confronta la costante del case con il selettore e salta
#define P_FOR_TO     108   // inizializza il for crescente: variabile locale, int, passo > 0
#define P_FOR_DOWNTO 109   // inizializza il for decrescente: variabile locale, int, passo < 0
#define P_FOR_TEST   110   // salta alla label se la variabile ha superato la fine
#define P_FOR_NEXT   111   // somma il passo alla variabile del for
#define P_FOREACH_INIT 112 // sostituisce la collezione in cima allo stack con un iteratore
#define P_FOREACH_VAR  113 // registra nell'iteratore la variabile (locale) del valore
#define P_FOREACH_KEY  114 // registra nell'iteratore la variabile (locale) della chiave
#define P_FOREACH_NEXT 115 // salta alla label se finito, altrimenti assegna valore e chiave
#define P_COMPR_APPEND 116 // comprehension: aggiunge il valore in cima all'array sotto l'iteratore

// -- dichiarazioni ---
#define P_FUNC        41
#define P_PROC        42
#define P_CLASS       43
#define P_ABSTRACT    85
#define P_EVENT       78      // una proc senza corpo (change eventi): il giro degli osservatori lo scrive il compilatore
#define P_ENDPROC     86
#define P_ENDFUNC     87
#define P_EMITEVENT   88      // "- <evento>": gli osservatori collegati adesso; "<label>": chiama il prossimo, o salta
#define P_ENDCLASS    96
#define P_INHERIT     97

// --- tipi di base ---
#define P_INT_TYPE    45
#define P_STR_TYPE    46
#define P_BOOL_TYPE   47
#define P_FLOAT_TYPE  48
#define P_DATE_TYPE   49
#define P_DATETIME_TYPE 50
#define P_TIME_TYPE   51
#define P_ANY_TYPE    52
#define P_ARRAY_TYPE  53
#define P_DICT_TYPE   54
#define P_TUPLE_TYPE  55
#define P_FUNC_TYPE   56
#define P_PROC_TYPE   57
#define P_OR_TYPE     58
#define P_NOT_TYPE    106

// --- variabili ---
#define P_VAR         59
#define P_VAR_STORE   60

#define P_LOAD        61
#define P_LOAD_RESULT 62
#define P_LOAD_INHERITED 63
#define P_LOADX       64
#define P_LOADREF     83
#define P_SLICE       65

#define P_STORE       66
#define P_STORE_RESULT 67
#define P_STOREX      68
#define P_STORESLICE  69
#define P_NAMEDPARM   70
#define P_PARMNAME    82
#define P_PARM        89
#define P_PARM_REF    90
#define P_PARM_VA     91
#define P_PARM_VD     92
#define P_PARM_DEFAULT  93
#define P_ENDPARM_DEFAULT  95
#define P_ENDPARM     94

#define P_TRY         72
#define P_CATCH       73
#define P_RAISE       74
#define P_PROMISED    75  // PROMISED "a b[: motivo]" (change liskov-sui-membri): membri promessi di una classe. Senza operando era OLD, tolto: non si carica
#define P_ASSERT      98
#define P_PRE         99
#define P_POST       100

#define P_PCODEEND    76

#define P_LOCAL       79
#define P_CONST       80
#define P_OBSERVER    81      // "<proc> <variabile> <evento>", dopo la proc; "<variabile> <evento>" in testa al suo corpo: il pre dell'evento

#define P_PRINT       84

#define P_COMMENT     77

#define P_IMPORT     101
#define P_FROM       102
#define P_IMPORTID   103
#define P_IMPORTIDX  104

#define P_IMPLEMENTS 105

#define P_TODO       117

#define P_LOAD_LOCAL  118 // legge un nome locale del frame: operando "<nome> <pos>"
#define P_STORE_LOCAL 119 // assegna un nome locale del frame: operando "<nome> <pos>"
#define P_LOAD_MODULE 120 // legge un nome del modulo da una func/proc: operando "<nome> <pos>"
#define P_STORE_MODULE 121 // assegna un nome del modulo da una func/proc: operando "<nome> <pos>"
#define P_CLASSUSE   122 // nomi di modulo usati dai metodi della classe (bloccati): operando "<nome> <nome> ..."
#define P_THISMODULE 123 // spinge il contesto del modulo in cui e' scritto il codice (thismodule), senza operando
#define P_THIS       124 // spinge l'istanza del metodo che esegue (this in un metodo), senza operando
#define P_ENUM       125 // dichiara un'enum nel contesto corrente: operando "<nome> <valore> <valore> ..."
#define P_TYPEDECL   126 // dichiara un alias di tipo nel contesto corrente: operando "<nome>", il tipo e' in cima allo stack
#define P_WITH_TYPE  127 // tipo con with: consuma il tipo base e salta il predicato fino a ENDWITH, senza operando
#define P_ENDWITH    128 // fine del predicato di un tipo con with: ferma la valutazione, senza operando
#define P_LOAD_REF_LOCAL  129 // legge attraverso il parametro per referenza locale: operando "<nome> <pos>"
#define P_STORE_REF_LOCAL 130 // scrive attraverso il parametro per referenza locale: operando "<nome> <pos>"
#define P_PARM_REF_DEFAULT 131 // parametro per referenza con default (T@ x := espr): operando "<nome>", come PARM_DEFAULT
#define P_ASSUME     132 // assume <cond> [: <msg>]: operando 1 o 2, controllato come ASSERT
#define P_ENDTRY     133 // fine normale del corpo di un try: spinge nil e salta al finally (operando: Lf)
#define P_ENDCATCH   134 // fine di un catch: toglie l'eccezione, spinge nil e salta al finally (operando: Lf)
#define P_FINALLY    135 // inizio del finally: toglie il gestore, in cima resta l'eccezione in sospeso o nil
#define P_ENDFINALLY 136 // fine del finally: toglie il valore in sospeso e, se non e' nil, lo rilancia
#define P_RIBALTA    137 // x! come argomento: avvolge il valore in cima in un marcatore, espanso dalla CALL

#define P_NOMI       138 // v.Dict: sostituisce il valore in cima con l'array[str] dei suoi nomi
#define P_BUILTIN_MOD 139 // builtin: spinge il contesto dei built-in
#define P_BLOCK_VAR  140 // var di un blocco senza valore: dichiara, o ridichiara (giro successivo di un ciclo)
#define P_BLOCK_VAR_STORE 141 // var di un blocco con valore: come VAR_STORE, ma ridichiara
#define P_CASE_TYPE  142 // case di switch type: toglie il tipo, salta se il selettore (che resta) gli appartiene (regole di is)
#define P_BEGIN      143 // inizio di un blocco begin (operando: l'etichetta); a runtime non fa niente
#define P_ENDBEGIN   144 // fine di un blocco begin; a runtime non fa niente (segnano il blocco per verify)
#define P_GENERIC_CLASS 145 // classe generica (operando: "nome T:k U:j", k vincoli per parametro): toglie i vincoli, dichiara il template, salta il corpo
#define P_GENERIC_INST 146 // istanziazione (operando: n argomenti): sotto gli n tipi c'e' il template, li sostituisce con la classe istanziata
#define P_LOAD_PARTIPO 147 // parametro di tipo in un metodo (operando: "classe T"): lessicale, quello della classe in cui e' scritto
#define P_GENERIC_FUNC 148 // func/proc generica del modulo (operando: "T:k U:j", k vincoli in pila): dichiara il template
#define P_CLASS_WITH 149 // stato di una classe (change stati-classi; operando: "k padre riga [Nome]")
#define P_GUARD      150 // attributi protetti da uno stato (operando: "k x1 x2 ...")
#define P_STATE_PRE  151 // pre implicito di un metodo in uno stato (operando: "Classe k")
#define P_PURE       152 // primo pcode del corpo di una funzione pura (change funzioni-pure)
#define P_STORE_INIT 153 // inizializzatore di un attributo const: scrive nell'istanza anche se costante (change costanti-attributo)
#define P_PURE_READ  154 // in una funzione pura, prima di leggere un nome preso con from (o non ancora
                         // dichiarato dal modulo): il nome del modulo deve essere costante (operando: il nome)
#define P_TEST       155 // test delle leggi o esempio (change leggi-e-test; operando: "tipo Lfine n"): senza --laws salta a Lfine
#define P_TEST_SEP   156 // fine di un pezzo di un test (la funzione, un campione, un argomento): ferma il ciclo annidato
#define P_IMPLEMENTS_FUNC 157 // <a> di una func/proc (operando: "n nome"), dopo ENDFUNC/ENDPROC: n funzioni astratte in pila
#define P_INVARIANT 158 // invariante di ciclo (change invarianti): come ASSERT, operando 1 o 2 (con il messaggio)
#define P_CLASS_INVARIANT 159 // invariante di classe: "<k> <riga> <1|2>", la funzione nascosta invariant.<k> (e .m)
#define P_MULTISLICE 160 // r[i1, ..., in] (change indici-multipli): template -> come GENERIC_INST n, altrimenti piu' indici
#define P_MULTISTORESLICE 161 // r[i1, ..., in] := v: la catena, o Multistoreslice di un'istanza
#define P_NATIVE_ARGS 162 // corpo in C++ (change librerie-native; operando: n parametri): ne controlla sempre i tipi
#define P_NATIVE     163 // "<L|-> f <firma>": chiama f nella libreria e salta a L; "-" = senza corpo cpl2 di riserva
#define P_MODULE_LOCAL 164 // module local (change moduli-locali): il modulo e' interno alla sua cartella; lo legge loadPcd
#define P_QUESTION   165 // =? "frase" (change elaborazione): nessun effetto, lo leggono verify ed elaborate
#define P_PRINT_CONT 166 // ?? (change stampa-senza-a-capo): come PRINT n, senza andare a capo
#define P_EMPTY      167 // var default (change var-default; operando: il nome): sopra il tipo in cima mette il suo valore vuoto
#define P_DEFAULT    168 // attributo var default, nel corpo della classe dopo VAR: controlla il tipo e segna il nome per Save
#define P_EMPTY_OF   169 // in campi.init: il valore vuoto del tipo dichiarato dell'attributo
#define P_EFFECTS 170     // reads / modifies di una funzione (change reads-modifies), dopo il suo ENDFUNC/ENDPROC/ABSTRACT: "f reads=a,b modifies=?"; lo legge solo verify
#define P_GENERATOR_TYPE 171 // generator[T] (change generatori): toglie T, mette il tipo; prima di FUNC in "func T f() generator"
#define P_GENERATOR  172  // dopo i pre di un generatore: il frame va in un oggetto generatore, che e' il risultato della chiamata
#define P_YIELD      173  // il valore in cima e' l'elemento seguente: sospende il corpo
#define P_STATE      174  // state o.S (change istruzione-state): "<S> <testo di o>", toglie l'oggetto; "- <riga>": lo switch state finito senza else
#define P_CASE_STATE 175  // un case di switch state: "<etichetta> <S>", salta se l'oggetto in cima (che resta) e' nello stato
#define P_FDIV       176  // a / b (change divisione-float): fra due int il quoziente reale.
#define P_REDEF      177  // <tipo> REDEF "a b" (change redef-e-liskov): gli attributi ereditati a e b hanno un tipo piu' stretto
#define P_LISKOV     178  // LISKOV 1, o 0 per una classe "not liskov", e il motivo se c'e' ("0 testo"); una classe senza viene da un .pcd di prima ed e' aperta
#define P_POSTS      179  // in un metodo con dei post: da qui in poi, fino alla fine, ci sono solo quelli (change contratti-ereditati)
#define P_CHECK      180  // comincia un pezzo di contratto, che finisce al suo PRE, POST, ASSERT... (change opzioni-check): vedi pcodeProgram::sistemaControlli
#define P_START      181  // start f(x) (change thread-a-turno): come CALL (stesso operando), ma in un thread; resta il thread
#define P_OWN        182  // own a, b: "<fine> <1|0> a b", prende le variabili ed esegue fino a ENDOWN (1: prima c'e' la condizione, fino a OWN_WHEN)
#define P_OWN_WHEN   183  // in cima la condizione di when: falsa = lascia le variabili e aspetta
#define P_ENDOWN     184  // fine del corpo di own: lascia le variabili
#define P_SHARED     185  // var ... shared: "a b", dopo LOCAL
#define P_THREAD_TYPE 186 // thread[T] (operando 1: toglie T) o thread (0)
#define MAX_PCODE    186  // ultimo codice usato da un pcode

// versione del formato del p-code: la prima riga di un .pcd e' "#cpl2" seguito da questa stringa.
// Chi cambia il formato la alza; da 0.0.2 in poi l'interprete deve eseguire anche le versioni
// precedenti (change formato-call, vedi AGENTS.md)
#define PCODE_VERSIONE "0.0.5"

// --- unused: 
