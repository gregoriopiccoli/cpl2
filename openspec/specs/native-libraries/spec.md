# native-libraries Specification

## Purpose
Func e proc di un modulo cpl2 con il corpo in C++, in una libreria (`.so`, `.dll` su Windows) accanto al
`.pcd`: la dichiarazione con `native` e il corpo cpl2 di riserva, i tipi al confine, il raccordo generato da
`cpl2-comp --native`, il caricamento con il controllo delle firme e il comportamento di contratti ed errori.

## Requirements

### Requirement: Func e proc con il corpo in C++
Una func o proc del modulo la cui firma finisce con `native`, dopo i modificatori e la freccia dei contratti,
SHALL avere il corpo nella libreria del modulo. Per chi la chiama SHALL essere una func o proc normale:
default, parametri per nome, `local`, `pure`, `from ... import` e la stampa del valore non cambiano.

#### Scenario: una func solo in C++
- **WHEN** `sistema.cpl` dichiara `func int! Processori() >> result > 0 native`, la libreria la realizza e un programma esegue `? sistema.Processori() > 0`
- **THEN** stampa `true`

#### Scenario: default e nomi
- **WHEN** `testo.cpl` dichiara `func str! ripeti(str! s, int! volte := 2) pure volte >= 0 >> native ...` e si esegue `? testo.ripeti("ab"), testo.ripeti(volte := 3, s := "x")`
- **THEN** stampa `ababxxx`

### Requirement: Corpo di riserva
Una firma che finisce con `native ...` SHALL avere anche un corpo cpl2, dato da `... func <nome>` o
`... proc <nome>` come per i corpi separati. Il corpo cpl2 SHALL essere eseguito quando la funzione non è
disponibile nella libreria.

#### Scenario: senza libreria
- **WHEN** c'è `testo.pcd` ma non `testo.so`, `fib` è `native ...` e si esegue `? testo.fib(30)`
- **THEN** stampa `832040` e niente su stderr

#### Scenario: con la libreria
- **WHEN** accanto a `testo.pcd` c'è la libreria con `fib`
- **THEN** `? testo.fib(30)` stampa `832040` senza eseguire il corpo cpl2

#### Scenario: corpo mancante
- **WHEN** un sorgente dichiara `func int! f() native ...` e non contiene `... func f`
- **THEN** la compilazione fallisce con `f has no body: '... func f' is missing`

### Requirement: Dove si può usare native
In un sorgente senza `builtin module`, `native` e `native ...` SHALL essere ammessi solo per func e proc del modulo, non
generiche; per un metodo o una func generica SHALL essere l'errore `'native' is allowed only for a func or proc of the
module`. `native auto` SHALL essere ammesso anche per metodi e generici. Nella sessione interattiva `native`, in ogni
forma, SHALL essere un errore di compilazione.

#### Scenario: un metodo
- **WHEN** una classe contiene `func int! f() native`
- **THEN** la compilazione fallisce con `'native' is allowed only for a func or proc of the module`

#### Scenario: un metodo native auto
- **WHEN** una classe contiene `func int! f() native auto` con il suo corpo
- **THEN** si compila senza errori

### Requirement: Tipi al confine
Parametri e risultato di una func o proc `native` scritta a mano SHALL avere tipo `int`, `float`, `bool` o `str`, con o
senza `!`, scritto direttamente. Ogni altro tipo, un alias, un parametro `@` o variadico SHALL essere l'errore
`native '<f>': parameter '<p>' must be int, float, bool or str`, o `native '<f>': the result must be int,
float, bool or str`.

#### Scenario: un array
- **WHEN** un sorgente dichiara `func int! somma(array[int] a) native`
- **THEN** la compilazione fallisce con `native 'somma': parameter 'a' must be int, float, bool or str`

#### Scenario: nil in un tipo senza !
- **WHEN** `func str Ambiente(str! nome) native` è realizzata restituendo `std::nullopt`
- **THEN** `? sistema.Ambiente("NON_ESISTE") = nil` stampa `true`

### Requirement: Gli argomenti si controllano sempre
Chiamando una func o proc `native` ogni argomento SHALL essere controllato contro il tipo del parametro, anche
senza `--typecheck`, prima dei `pre` e sia con la libreria sia con il corpo di riserva. Un `int` per un `float`
SHALL essere promosso.

#### Scenario: tipo sbagliato senza -c
- **WHEN** senza `-c` si esegue `testo.fib("a")`, con `fib` dichiarata con `pure 0 <= n <= 90 >> result >= 0`
- **THEN** l'errore è `n: value a is not compatible with type int!`

### Requirement: I contratti restano in cpl2
I `pre` di una func o proc `native` SHALL essere eseguiti prima del corpo C++ e i `post` dopo, con gli stessi
messaggi di un corpo cpl2.

#### Scenario: pre falso
- **WHEN** `proc Pausa(int! ms) ms >= 0 >> native` è chiamata con `-1`
- **THEN** l'errore è `pre: ms >= 0` e il C++ non è chiamato

#### Scenario: post falso
- **WHEN** `func int! f() >> result > 0 native` è realizzata in C++ con `return 0;`
- **THEN** l'errore è `post: result > 0`

### Requirement: Contratti nel corpo di riserva
I `pre` e i `post` scritti nel corpo di riserva SHALL valere anche quando si esegue il C++. Un `post` che nomina
una variabile di quel corpo SHALL essere l'errore di compilazione `native '<f>': a post cannot use '<x>', a
variable of the cpl2 body`.

#### Scenario: variabile del corpo
- **WHEN** il corpo di riserva di `h` dichiara `var int z := 3` e finisce con `post z = 3`
- **THEN** la compilazione fallisce con `native 'h': a post cannot use 'z', a variable of the cpl2 body`

### Requirement: Errori dal C++
Un'eccezione di un corpo C++ scritto a mano SHALL diventare un errore cpl2 con il testo di `what()`, il modulo e la riga della
dichiarazione, da prendere con `catch`. Un'eccezione che non deriva da `std::exception` SHALL avere il testo
`unknown C++ exception`.

#### Scenario: cpl2::error
- **WHEN** il corpo di `aggiungi` in `contatore.cpp` esegue `throw cpl2::error("the counter is closed")` e il programma stampa `e.Module(), ": ", e.Message()` nel `catch`
- **THEN** stampa `contatore: the counter is closed`

### Requirement: Opzione --native del compilatore
`cpl2-comp --native <x>.cpl` SHALL scrivere, oltre a `<x>.pcd`, `<x>_native.h` con una dichiarazione C++ per ogni
func e proc `native` nel namespace `<x>`, e `<x>_native.cpp` con il raccordo. SHALL NOT creare né modificare
`<x>.cpp`. Il `.pcd` SHALL essere identico a quello scritto senza l'opzione. Con errori di compilazione i due
file SHALL NOT essere scritti.

#### Scenario: file generati
- **WHEN** si esegue `./cpl2-comp --native testo.cpl`
- **THEN** `testo_native.h` contiene `int64_t contaVocali(const std::string& s);` ed esistono `testo_native.cpp` e `testo.pcd`

#### Scenario: niente da generare
- **WHEN** il sorgente non ha nessuna func o proc `native`
- **THEN** il compilatore scrive il `.pcd`, segnala `no native func or proc` in una nota ed esce con 0

### Requirement: Il raccordo non riscrive file dell'utente
Se `<x>_native.h` o `<x>_native.cpp` esiste e non è stato generato dal compilatore, `--native` SHALL NOT
modificarlo e SHALL contare l'errore `<file> was not generated by the compiler: not overwritten`. Un nome di
modulo che non è un nome C++ SHALL essere l'errore `module name '<x>' is not a valid C++ name`. Senza un file
sorgente SHALL essere l'errore `--native needs a source file`.

#### Scenario: un file dell'utente
- **WHEN** `testo_native.h` contiene testo scritto a mano e si esegue `./cpl2-comp --native testo.cpl`
- **THEN** il file resta com'era e il compilatore esce con 1

### Requirement: Nomi riservati in C++
Il nome di una func, di una proc, di un parametro o del modulo che in C++ è una parola riservata SHALL avere
un `_` in fondo nei file generati. In cpl2 il nome SHALL restare quello scritto.

#### Scenario: delete
- **WHEN** un modulo dichiara `func int! delete(int! a) native`
- **THEN** in `<x>_native.h` la func si chiama `delete_`

### Requirement: Caricamento della libreria
Caricando un modulo con func o proc `native` l'interprete SHALL cercare la libreria solo accanto al `.pcd`, con
lo stesso nome ed estensione `.so`, o `.dll` su Windows. Se manca e una funzione non ha il corpo di riserva,
SHALL essere l'errore `native library not found: <percorso>` e il modulo SHALL NOT essere eseguito. Un modulo
senza `native` SHALL NOT cercare nessuna libreria.

#### Scenario: libreria obbligatoria mancante
- **WHEN** c'è `sistema.pcd` ma non `sistema.so` e un programma esegue `import sistema`
- **THEN** stderr contiene `native library not found: sistema.so` e l'`import` fallisce

#### Scenario: il programma principale
- **WHEN** `prog.cpl` dichiara una func `native` e accanto a `prog.pcd` c'è `prog.so`
- **THEN** `./cpl2 prog` la usa

### Requirement: Libreria che non corrisponde
L'interprete SHALL confrontare versione dell'interfaccia e firma di ogni funzione con quelle del `.pcd`, e SHALL
NOT chiamare mai una funzione con una firma diversa. Una funzione assente o diversa SHALL dare un avviso su
stderr e usare il corpo di riserva; senza corpo di riserva SHALL essere un errore e il modulo SHALL NOT essere
eseguito.

#### Scenario: firma cambiata
- **WHEN** la libreria è stata compilata con `func int! f(int! a)`, il `.pcd` ha `func int! f(str! a) native`
- **THEN** l'`import` fallisce con `native 'f': the library has func int! (int!), expected func int! (str!)`

#### Scenario: firma cambiata con il corpo di riserva
- **WHEN** come sopra ma con `native ...`
- **THEN** lo stesso testo è un avviso e si esegue il corpo cpl2

### Requirement: Opzione --no-native dell'interprete
Con `--no-native` l'interprete SHALL NOT aprire nessuna libreria e SHALL eseguire i corpi di riserva. Un modulo
con una func o proc senza corpo di riserva SHALL NOT essere eseguito, con il messaggio
`<pcd>: native '<f>' has no cpl2 body`.

#### Scenario: confronto
- **WHEN** si esegue `./cpl2 --no-native` su un programma che usa solo `testo`
- **THEN** l'uscita è la stessa che con la libreria

### Requirement: Librerie di versioni precedenti
Una libreria compilata con una versione precedente dell'interfaccia SHALL continuare a funzionare con un
interprete più nuovo, senza essere ricompilata. Una versione più nuova di quella conosciuta SHALL essere
trattata come una libreria che non corrisponde.

#### Scenario: versione sconosciuta
- **WHEN** una libreria dichiara la versione 99 e il modulo ha una func senza corpo di riserva
- **THEN** l'`import` fallisce con un messaggio che contiene `library version 99`

#### Scenario: una libreria della versione 1
- **WHEN** una libreria compilata con la versione 1 dell'interfaccia si usa con un interprete che conosce la 2
- **THEN** le sue funzioni danno gli stessi risultati e gli stessi errori di prima

### Requirement: verify e le func native
`verify` SHALL trattare una chiamata a un corpo `native` senza riserva come un valore qualunque del tipo
dichiarato, senza effetti sulle variabili del modulo, e SHALL verificare il corpo di riserva quando c'è. I
`post` SHALL essere usati come ipotesi da chi chiama.

#### Scenario: post usato dal chiamante
- **WHEN** `func int! P() >> result > 0 native` e un programma esegue `var int! p := P()` e `assert p > 0`
- **THEN** l'`assert` è `proved` e il `post` di `P` è `not proved`

### Requirement: Versione 2 dell'interfaccia
Una libreria generata da un modulo con almeno una func o proc `native auto`, e nessuna con un array o un dict nella
firma, SHALL dichiarare la versione 2
dell'interfaccia, che porta anche riga e valore di un errore; quella di
un modulo senza `native auto` SHALL dichiarare la versione 1.

#### Scenario: un modulo senza native auto
- **WHEN** si esegue `cpl2-comp --native testo.cpl` e nessuna func di `testo` è `native auto`
- **THEN** la libreria dichiara la versione 1 e funziona anche con un interprete che conosce solo quella

### Requirement: Contenitori al confine di native auto
Parametri e risultato di una func, proc o metodo `native auto` SHALL poter avere qualunque tipo, anche un alias, un'unione,
una classe o un parametro di tipo; i parametri possono essere per referenza (`@`) o variadici.

#### Scenario: una matrice
- **WHEN** un sorgente dichiara `func float! traccia(array[array[float]]! m) native auto` con il suo corpo
- **THEN** si compila senza errori

#### Scenario: array[any]
- **WHEN** un sorgente dichiara `func int! f(array[any] a) native auto` con il corpo `result := a.Len` e si usa la libreria
- **THEN** `f([1, "a"])` è `2`

#### Scenario: una referenza
- **WHEN** `proc p(int@ x) native auto` ha il corpo `x := x + 1` e si chiama `p(@v)`
- **THEN** con e senza la libreria `v` aumenta di 1

### Requirement: Versione 3 dell'interfaccia
Una libreria generata da un modulo in cui la firma di una func o proc `native auto` contiene un array o un dict SHALL
dichiarare la versione 3 dell'interfaccia. Le altre SHALL dichiarare la 1 o la 2, come prima, e le librerie già compilate
con quelle versioni SHALL continuare a funzionare.

#### Scenario: solo contenitori locali
- **WHEN** l'unica func `native auto` di un modulo è `primi(int! n)`, che usa un `array[bool]` locale
- **THEN** la libreria dichiara la versione 2

#### Scenario: una libreria della versione 2
- **WHEN** la libreria di `test/native_v2`, generata con la versione 2, si usa con un interprete che conosce la 3
- **THEN** l'uscita del suo programma non cambia

### Requirement: Versione 4 dell'interfaccia
Una libreria in cui almeno un corpo `native auto` usa l'interprete SHALL dichiarare la versione 4 dell'interfaccia. Le altre
SHALL dichiarare la 1, la 2 o la 3, come prima. Le librerie già compilate con quelle versioni SHALL continuare a
funzionare, e la libreria SHALL NOT dipendere dalle classi C++ interne dell'interprete.

#### Scenario: solo calcoli
- **WHEN** si esegue `cpl2-comp --native numeri.cpl`
- **THEN** la libreria dichiara la versione 2 e `numeri_native.cpp` è uguale a quello di prima di questa change

#### Scenario: una libreria della versione 3
- **WHEN** la libreria di `test/native_v3`, generata con la versione 3, si usa con un interprete che conosce la 4
- **THEN** l'uscita del suo programma non cambia

### Requirement: Versione 5 per i generatori
Una libreria con un generatore tradotto SHALL dichiarare la versione 5 dell'interfaccia; le altre SHALL dichiarare la versione di prima. L'interprete SHALL accettare le versioni da 1 a 5.

#### Scenario: solo dove serve
- **WHEN** si generano due moduli `native auto` che usano oggetti, uno solo con un generatore
- **THEN** il suo raccordo dichiara la versione 5 e l'altro la 4
