# Librerie native: scrivere in C++ il corpo di una func

Una func o una proc di un modulo cpl2 può avere il corpo in C++. Il codice C++ sta in una libreria con lo
stesso nome del modulo, accanto al suo p-code: `geo.pcd` e `geo.so` (`geo.dll` su Windows). Chi importa il
modulo non vede differenze.

Serve in due casi:

- **fare molti calcoli**: `testo.fib(32)`, senza i contratti, impiega circa 460 ms in cpl2 e 3 in C++;
- **fare ciò che cpl2 non sa fare**: chiamare il sistema operativo o una libreria C o C++ esistente.

Il C++ si può scrivere a mano (sezioni 1-15) o farlo scrivere al compilatore dal corpo cpl2, con `native auto`, per
una func, una classe o un modulo intero (sezione 16).
Come funziona la traduzione è spiegato in [`traduzione in C++ in cpl2.md`](<traduzione in C++ in cpl2.md>).

Gli esempi completi sono in `docs/native/`: `testo`, `sistema`, `contatore` e il programma `uso.cpl` che li usa;
`numeri`, `contenitori`, `lista` e `conti`, con `uso_numeri.cpl`, `uso_contenitori.cpl` e `uso_lista.cpl`, per `native auto`. `native_test.sh` li compila e li esegue.

## 1. La prima libreria

Servono tre passi: dichiarare, generare il raccordo, scrivere il C++.

**1. Il modulo cpl2.** `native` in fondo alla firma dice che il corpo è in C++. Non ci sono corpo né `end`.

`saluti.cpl`:

```
func str! saluta(str! nome) native
func float! media(float! a, float! b) pure native
```

**2. Il raccordo.** Dalla cartella del modulo (`$CPL2` è la cartella di cpl2):

```sh
$CPL2/cpl2-comp --native saluti.cpl
```

scrive tre file:

| file | che cos'è |
|---|---|
| `saluti.pcd` | il p-code, identico a quello senza `--native` |
| `saluti_native.h` | le dichiarazioni C++ da realizzare |
| `saluti_native.cpp` | il raccordo fra l'interprete e le tue funzioni: non serve leggerlo |

In `saluti_native.h` si trova la firma esatta di ogni funzione, da copiare:

```cpp
namespace saluti {
std::string saluta(const std::string& nome);                // saluti.cpl:1
double media(double a, double b);                           // saluti.cpl:2
}
```

I due file `_native` si riscrivono a ogni `--native`: non vanno modificati.

**3. Il C++.** Questo è l'unico file C++ che scrivi tu, e il compilatore di cpl2 non lo tocca mai.

`saluti.cpp`:

```cpp
#include "saluti_native.h"

std::string saluti::saluta(const std::string& nome) {
  return "ciao " + nome;
}

double saluti::media(double a, double b) {
  return (a + b) / 2;
}
```

Si compila la libreria:

```sh
$CPL2/cpl2-comp --build saluti.cpl
```

`--build` fa quello che fa `--native` e poi chiama il compilatore C++ con `saluti.cpp` e `saluti_native.cpp`. Dà lo
stesso risultato di questo comando, che si può sempre usare al suo posto:

```sh
c++ -std=c++17 -O2 -shared -fPIC -I $CPL2 saluti.cpp saluti_native.cpp -o saluti.so
```

Il modulo si usa come ogni altro:

`prova.cpl`:

```
import saluti
? saluti.saluta("Anna")
? saluti.media(1, 4)
```

```
$ $CPL2/cpl2 --jit prova
ciao Anna
2.5
```

`media(1, 4)` riceve due interi: diventano `float` prima di arrivare al C++, come per ogni parametro `float`.

## 2. `native` e `native ...`

**`native`**: il corpo è solo in C++. Senza la libreria il modulo non si carica:

```
native library not found: saluti.so
prova:1: import failed: saluti
```

**`native ...`**: c'è anche un corpo cpl2 di riserva, scritto più avanti con `... func`:

```
func int! contaVocali(str! s) pure >> result >= 0 native ...

... func contaVocali
  result := 0
  for int i := 0 to s.Len - 1
    if "aeiouAEIOU".At(s.Substr(i, 1)) >= 0
      result := result + 1
    end
  end
end
```

Se la libreria c'è si esegue il C++, altrimenti il cpl2, senza messaggi. Conviene quando il C++ serve solo per
la velocità: il modulo gira anche dove la libreria non è stata compilata, e le due versioni si possono
confrontare (sezione 9).

`native` va dopo i modificatori e la freccia dei contratti: `func int! f(int! a) local pure a > 0 >> native`.
È ammesso solo per func e proc del modulo. Nello stesso modulo ci possono essere func, classi e variabili
cpl2 normali.

## 3. I tipi

Parametri e risultato possono essere `int`, `float`, `bool` e `str`, con o senza `!`:

| cpl2 | parametro C++ | risultato C++ |
|---|---|---|
| `int!` | `int64_t` | `int64_t` |
| `float!` | `double` | `double` |
| `bool!` | `bool` | `bool` |
| `str!` | `const std::string&` | `std::string` |
| `int` | `std::optional<int64_t>` | `std::optional<int64_t>` |
| `float` | `std::optional<double>` | `std::optional<double>` |
| `bool` | `std::optional<bool>` | `std::optional<bool>` |
| `str` | `const std::optional<std::string>&` | `std::optional<std::string>` |
| proc | | `void` |

Un tipo senza `!` ammette `nil`, che in C++ è `std::nullopt`:

```cpp
std::optional<std::string> sistema::Ambiente(const std::string& nome) {
  const char* v = std::getenv(nome.c_str());
  if (v == nullptr) return std::nullopt;                   // nil
  return std::string(v);
}
```

Se `nil` non ha senso, scrivi il `!`: il C++ è più semplice e l'errore arriva prima di entrarci.

**Gli argomenti sono sempre controllati**, anche senza `-c`. Il C++ riceve sempre valori del tipo dichiarato:

```
n: value a is not compatible with type int!
```

I default e i parametri per nome li risolve cpl2: il C++ riceve sempre tutti i parametri, nell'ordine della
firma.

Ogni altro tipo (`array`, `date`, una classe, un alias) è un errore di compilazione:

```
native 'f': parameter 'a' must be int, float, bool or str
```

## 4. Le stringhe

Una `str` arriva come copia, in UTF-8, e una copia torna indietro. Il parametro vale solo durante la chiamata:
non conservarne l'indirizzo.

`s.size()` conta i **byte**, `s.Len` in cpl2 i **caratteri**: `"perché"` ha 6 caratteri e 7 byte. Per contare i
caratteri in C++ si saltano i byte di continuazione:

```cpp
int64_t caratteri = 0;
for (unsigned char c : s) if ((c & 0xC0) != 0x80) caratteri++;
```

Cercare un carattere ASCII byte per byte è sempre corretto: in UTF-8 non compare mai dentro un altro
carattere. Tagliare una stringa a una posizione qualunque invece no.

Una stringa restituita deve essere UTF-8 valido. L'interprete non lo controlla: se non lo è, falliranno i
metodi che contano i caratteri (`Len: invalid UTF-8 string`).

## 5. Gli errori

Un'eccezione C++ diventa un errore cpl2 e si prende con `catch`:

```cpp
if (n == 0) throw cpl2::error("unknown number of processors");
```

`cpl2::error` è definita in `cpl2_native.h`, che `saluti_native.h` include già. Va bene ogni eccezione che
deriva da `std::exception`: il messaggio è il suo `what()`. Le altre danno `unknown C++ exception`.

L'errore ha il modulo e la riga della dichiarazione in cpl2. I messaggi di cpl2 sono in inglese: conviene
scrivere così anche i tuoi.

**Quello che non diventa un errore.** Un accesso sbagliato alla memoria, una divisione intera per zero o una
ricorsione infinita in C++ fanno cadere tutto il programma. Un trabocco di `int64_t` non dà errore, a
differenza di cpl2: se può accadere, controllalo:

```cpp
int64_t r;
if (__builtin_mul_overflow(a, b, &r)) throw cpl2::error("integer overflow");
```

## 6. I contratti

`pre` e `post` restano in cpl2, che li esegue prima e dopo il C++ quando i contratti sono accesi (`-c` o `--contracts`). Senza opzioni il
C++ riceve anche i valori che un `pre` rifiuterebbe: se un valore sbagliato può fare danni (un indice, una lunghezza), il controllo va
anche nel C++. Con i contratti accesi:

```
proc Pausa(int! ms) ms >= 0 >> native
```

```
sistema.Pausa(-1)      -> pre: ms >= 0
```

È il modo migliore per proteggere il C++: un indice, una dimensione, una stringa non vuota si controllano
nella firma, dove li legge anche chi usa il modulo.

- Valgono per le chiamate che arrivano da cpl2. Se `fib` in C++ chiama se stessa, è una chiamata C++ e i
  contratti non si rieseguono.
- Con `native ...` i `pre` e i `post` scritti nel corpo cpl2 valgono anche per il C++. Un `post` però non può
  nominare una variabile del corpo: `native 'f': a post cannot use 'z', a variable of the cpl2 body`.
- Un `post` vede i parametri. Se il corpo cpl2 li riassegna, il `post` vede il valore nuovo; con il C++ vede
  sempre quello passato. Meglio non riassegnarli.
- `pure` è una promessa: il compilatore non può controllare il C++.

## 7. Tenere un oggetto C++

Un oggetto C++ non può passare in cpl2. Si tiene in C++, in una tabella, e a cpl2 si dà un numero che lo indica.
Le func `native` sono `local` e una classe cpl2 le nasconde (`docs/native/contatore.cpl`):

```
func int! apri() local native
proc aggiungi(int! h, str! parola) local native
proc chiudi(int! h) local native

class Parole
  var int! h := apri()
  proc Conta(str! parola)
    aggiungi(h, parola)
  end
  proc Close()
    chiudi(h)
  end
end
```

```cpp
static std::map<int64_t, std::map<std::string, int64_t>> aperti;
static int64_t ultimo = 0;

static std::map<std::string, int64_t>& trova(int64_t h) {
  auto i = aperti.find(h);
  if (i == aperti.end()) throw cpl2::error("the counter is closed");
  return i->second;
}

int64_t contatore::apri() { aperti[++ultimo]; return ultimo; }
```

Il numero si cerca sempre nella tabella, come fa `trova`: un numero sbagliato diventa un errore e non un
accesso a memoria liberata. Non passare un puntatore come `int`.

cpl2 non chiama niente quando un'istanza non serve più: la chiusura è esplicita (`Close()`), meglio in un
`finally`.

## 8. Usare una libreria esistente

Si include nel C++ e si nomina nel modulo con `native link`. Con zlib:

`controllo.cpl`:

```
native link "z"
func int! crc(str! dati) pure native
```

`controllo.cpp`:

```cpp
#include "controllo_native.h"
#include <zlib.h>

int64_t controllo::crc(const std::string& dati) {
  return crc32(0, reinterpret_cast<const Bytef*>(dati.data()), dati.size());
}
```

```sh
$CPL2/cpl2-comp --build controllo.cpl
```

`controllo.crc("ciao")` dà `3996799345`. Le funzioni C non lanciano eccezioni: controlla il codice che
restituiscono e lancia tu `cpl2::error`.

**`native link "nome"`** dice a `--build` quale libreria collegare:

- **Il nome** è quello che il linker vuole dopo `-l`: `"z"` per zlib, `"sqlite3"` per SQLite. Più librerie si separano con virgole, o si scrivono su più righe.
- **Chi compila** ha bisogno del pacchetto di sviluppo (`zlib1g-dev`, `libsqlite3-dev`); a chi usa il modulo basta la libreria normale.
- **Dove:** a livello di modulo, in qualunque punto. Senza `--build` non fa niente, e nel `.pcd` non resta: cambiarla non cambia il programma.
- **Se la libreria non c'è** l'errore è quello del linker, seguito da `C++ compilation failed: ...`.
- **Cartelle non standard** e altre opzioni vanno in `CPL2_CXXFLAGS`: `CPL2_CXXFLAGS="-L/opt/x/lib -Wl,-rpath,/opt/x/lib"`.
- Un nome contiene solo lettere, cifre, `_`, `+`, `-` e `.`: altrimenti è `invalid library name: "..."`.
- **Su Windows** (mai provato) `--build` cerca la libreria statica, `libsqlite3.a`, che finisce dentro la `.dll`. Con la sola `sqlite3.dll` si può provare
  `CPL2_CXXFLAGS=-Wl,-Bdynamic`.

## 9. Provare

- **Le due versioni a confronto.** Con `native ...`, `./cpl2 --no-native prog` ignora le librerie e usa i
  corpi cpl2. L'uscita deve essere la stessa:

  ```sh
  $CPL2/cpl2 prog > a.txt; $CPL2/cpl2 --no-native prog > b.txt; cmp a.txt b.txt
  ```

- **Gli esempi `test`.** `test testo.fib(10) = 55` nel programma, eseguito con `--laws`, prova la versione in uso.
- **Gli avvisi.** Compila con `-Wall -Wextra`: il codice generato non ne produce.
- **Gli errori di memoria.** Con gdb: compila la libreria con `-g -O0`, poi `gdb --args $CPL2/cpl2 prog`.
- **`verify`** non legge il C++. Con `native ...` verifica il corpo cpl2, quindi `proved` riguarda quello. Senza
  corpo di riserva i `post` risultano `not proved`, ma chi chiama la func li usa come ipotesi, perché a runtime
  sono sempre controllati.

## 10. Quando si cambia qualcosa

| se cambi | rifai |
|---|---|
| solo il C++ | la libreria (`--build`) |
| il corpo o il resto del modulo cpl2, non le firme `native` | il `.pcd` (basta `--jit`) |
| una firma `native` | `--native`, il C++ e la libreria (`--build`) |

`--jit` ricompila il `.pcd`, mai la libreria. Se dimentichi di rifarla dopo aver cambiato una firma,
l'interprete se ne accorge: la vecchia funzione non viene mai chiamata.

```
senza.pcd: native 'f': the library has func int! (int!), expected func int! (str!)
```

Con il corpo di riserva è una nota e si esegue il cpl2; senza, il modulo non si carica.

### `cpl2-comp --build`

`cpl2-comp --build x.cpl` crea la libreria in un passo, `x.so` (`x.dll` su Windows) accanto a `x.pcd`:

- **Che cosa compila:** `x_native.cpp` e, se il modulo ha func con il C++ scritto da te, `x.cpp`. Se `x.cpp` manca:
  `saluti.cpl: cannot open saluti.cpp: the C++ body of 'saluta' goes there`; intanto `saluti_native.h` è stato scritto,
  con le firme da copiare. Se le func sono tutte `native auto`, un `x.cpp` accanto è ignorato.
- **Variabili d'ambiente:** `CXX` sceglie il compilatore C++ (altrimenti `c++`, su Windows `g++`), `CPL2_CXXFLAGS` aggiunge
  opzioni dopo i sorgenti: `-O3`, `-g -O0`, `-L/opt/x/lib`. `CXXFLAGS` non è letta. Le librerie di `native link` (sezione 8) vengono dopo.
- **Se il C++ ha un errore,** dopo i messaggi del compilatore C++ compare `x.cpl: C++ compilation failed: <comando>`, da
  copiare e rilanciare, e il codice di uscita conta un errore. La libreria di prima resta dov'era, e il `.pcd` è buono.
- **Mentre un programma la usa:** su Linux la libreria si può rifare, il programma in corso finisce con la vecchia.
  Rifacendola a mano con `c++ ... -o x.so`, invece, può cadere.
- **Una funzione dichiarata e non scritta** su Linux è subito un errore, `undefined reference`.
- Ricompila sempre, senza guardare le date, e cerca gli header nella cartella di `cpl2-comp`.

Con più file C++, o per non ricompilare quando non serve, c'è un `Makefile`:

```make
CPL2 = ../cpl2
MODULI = saluti

all: $(MODULI:=.so)

%_native.cpp: %.cpl
	$(CPL2)/cpl2-comp --native $<

%.so: %.cpp %_native.cpp
	c++ -std=c++17 -O2 -Wall -shared -fPIC -Wl,-z,defs -I $(CPL2) $^ -o $@

.SECONDARY:
```

`-Wl,-z,defs` fa segnalare subito al linker una funzione dichiarata e non scritta. Senza, la libreria si compila
e l'errore arriva al caricamento (`undefined symbol`).

## 11. Distribuire

Si danno `saluti.pcd` e `saluti.so`, nella stessa cartella. Chi li usa non ha bisogno né di un compilatore C++
né dei sorgenti.

- La libreria vale per un sistema e un processore: una `.so` per Linux x86 non va su ARM né su Windows.
- Una libreria già compilata continua a funzionare con le versioni future di cpl2, come un `.pcd`.
- Una libreria esegue codice macchina con i permessi del programma: usa solo quelle di cui ti fidi. Con
  `--no-native` non se ne apre nessuna.

**Windows** (MinGW-w64):

```bat
g++ -std=c++17 -O2 -shared -static saluti.cpp saluti_native.cpp -I %CPL2% -o saluti.dll
```

`cpl2-comp --build` usa lo stesso comando; una `.dll` in uso non si può sostituire (`cannot write saluti.dll`). `-static`
evita di dover distribuire anche le DLL di MinGW. Su Windows questa parte non è ancora stata provata.

## 12. Quando conviene

Entrare in C++ ha un costo. Su questa macchina, tolto il costo del ciclo:

| chiamata | tempo |
|---|---|
| func cpl2 che restituisce il parametro | 27 ns |
| la stessa in C++ | 45 ns |
| func C++ con una stringa corta | 46 ns |

Una funzione minuscola è quindi più lenta in C++ che in cpl2. Conviene quando **il lavoro sta dentro una
chiamata**: porta in C++ il ciclo intero, non il passo del ciclo.

## 13. Regole in breve

- Usa gli argomenti solo durante la chiamata.
- Il C++ non può chiamare cpl2 né leggere le variabili del modulo: passa quello che serve come parametro.
- Se crei dei thread, aspettali o tienili in C++: cpl2 non ne sa niente.
- Se il programma cpl2 usa i thread (`start`), le func scritte a mano della stessa libreria girano comunque una alla volta: le tue variabili globali sono al
  sicuro. Una che dura molto fa aspettare chi ne chiama un'altra della stessa libreria, non gli altri thread.
- Le variabili `static` durano quanto il processo: la libreria si apre una volta e non si chiude.
- Per stampare usa `std::cout` con `std::endl`. Meglio però restituire un valore e stampare da cpl2.
- Un nome cpl2 che in C++ è riservato prende un `_` in fondo: `func int! delete(...)` diventa `delete_`. In cpl2 il
  nome non cambia.
- Il nome del modulo diventa un namespace: deve essere un nome C++ valido. Evita quelli di funzioni C (`log`,
  `index`, `signal`), che possono dare un conflitto nel compilatore C++.

## 14. Errori

Del compilatore cpl2:

| messaggio | causa |
|---|---|
| `native 'f': parameter 'a' must be int, float, bool or str` | un altro tipo, un alias, un parametro `@` o variadico |
| `native 'f': the result must be int, float, bool or str` | lo stesso, per il risultato |
| `'native' is allowed only for a func or proc of the module` | un metodo o una func generica: lì si può usare solo `native auto` |
| `f has no body: '... func f' is missing` | `native ...` senza il corpo di riserva |
| `x_native.h was not generated by the compiler: not overwritten` | un file tuo ha il nome di uno generato |
| `'module native auto' must be the first statement` | c'è un'istruzione prima |
| `module name 'mio-modulo' is not a valid C++ name` | rinomina il modulo |

Del compilatore C++:

| messaggio | causa |
|---|---|
| `cpl2_native.h: No such file or directory` | manca `-I` con la cartella di cpl2 |
| `... should have been declared inside 'saluti'`, `no declaration matches ...` | la firma C++ non è quella di `saluti_native.h` |
| `undefined reference to 'saluti::media(...)'` | la funzione non è scritta (con `-Wl,-z,defs`) |

Dell'interprete:

| messaggio | causa |
|---|---|
| `native library not found: saluti.so` | la libreria non è accanto al `.pcd` |
| `native 'f': the library has ..., expected ...` | la firma è cambiata: rifai la libreria |
| `native 'f': not found in the library ...` | la func è nuova: rifai la libreria |
| `it is not a cpl2 native library` | non è stato compilato anche `x_native.cpp` |
| `library version 8, this interpreter knows up to 7` | la libreria è fatta per un cpl2 più nuovo |
| `it was compiled by an earlier version of cpl2: ...` | una libreria con `native auto` fatta con un cpl2 più vecchio: rifai la libreria |
| `native 'f': the cpl2 body has changed: the cpl2 body is used` | solo una nota, per `native auto`: rifai la libreria (sezione 16) |
| `native 'f' has no cpl2 body` | `--no-native` con una func solo in C++ |

## 15. Cosa non c'è ancora

- In una func scritta a mano: array, dizionari, tuple, date, enum e istanze come parametri o risultati, parametri `@` e
  variadici, func generiche e metodi (si scrive un metodo cpl2 che chiama una func `local native`, sezione 7). Con
  `native auto` si può usare tutto.
- Chiamare cpl2 dal C++ scritto a mano.
- Compilare la libreria da `--jit`.
- Tradurre il codice a livello di modulo.

## 16. `native auto`: il C++ lo scrive il compilatore

Se il corpo è un calcolo, non serve scriverlo in C++. Si aggiunge `native auto` alla firma e si lascia il corpo
com'è:

`numeri.cpl`:

```
func int! fib(int! n) pure 0 <= n <= 90 >> result >= 0 native auto
  result := iif(n < 2, n, fib(n - 1) + fib(n - 2))
end
```

```sh
$CPL2/cpl2-comp --build numeri.cpl
```

Non c'è un `numeri.cpp`: tutto il C++ sta in `numeri_native.cpp`. Senza la libreria si esegue lo stesso corpo in
cpl2, senza messaggi. Con `native auto ...` il corpo si scrive altrove, in `... func fib`.

`auto` è una parola speciale solo dopo `native`: altrove resta un nome qualunque.

| | corpo cpl2 | corpo C++ |
|---|---|---|
| `native` | non c'è | scritto da te |
| `native ...` | di riserva, in `... func f` | scritto da te |
| `native auto` | sotto la firma | scritto dal compilatore |
| `native auto ...` | in `... func f` | scritto dal compilatore |

Un modulo può mescolarli. Se ce n'è almeno una scritta a mano, si compila anche il tuo `.cpp`.

**Quanto si guadagna.** Tempi su questa macchina, contratti compresi (`docs/native/numeri.cpl`):

| | cpl2 | C++ |
|---|---|---|
| `fib(32)` | 863 ms | 13 ms |
| `primi(200000)` | 657 ms | 9 ms |
| `collatz` da 1 a 30000 | 327 ms | 8 ms |
| `contaVocali`, una stringa di 4352 caratteri, 20 volte | 201 ms | 177 ms |

I contratti pesano: senza `pre` e `post`, e senza `native`, `fib(32)` in cpl2 impiega circa 430 ms.

Con le stringhe si guadagna poco: il tempo va nei loro metodi, che sono già C++.

### Una classe o un modulo intero

Il segno si può mettere in tre punti:

| dove | che cosa si traduce |
|---|---|
| `func int! fib(int! n) native auto` | quella func, proc o metodo |
| `class lista native auto` | tutti i metodi della classe, `Init` compreso |
| `module native auto`, prima istruzione del file | tutte le func, le proc e le classi del modulo |

`lista.cpl` (in `docs/native/`) segna una classe:

```
class nodo native auto
  var int peso := 0
  var nodo next
  ...
end
```

Nella riga della classe `native auto` va in fondo, dopo le basi. Vale solo per quella classe: una derivata ha bisogno del
suo segno, ma i metodi che eredita restano tradotti. Restano in cpl2 i metodi `abstract`, i valori iniziali degli attributi,
le condizioni dei `with`, gli invarianti e il codice a livello di modulo.

### Che cosa si traduce

Tutto: ogni corpo è accettato. Cambia quanto si guadagna, perché il C++ fa da sé una parte del lavoro e per il resto chiede
all'interprete:

| in C++ | dall'interprete |
|---|---|
| variabili (anche `var default`), parametri e calcoli `int`, `float`, `bool`, `str` | tuple, date, unioni, `any` |
| condizioni, cicli, `try`/`catch`/`finally` | variabili del modulo, `?`, func non tradotte |
| leggere e scrivere attributi `int`, `float`, `bool`, `str` | creare oggetti |
| chiamare un metodo tradotto dello stesso modulo, con parametri e risultato semplici | chiamare gli altri metodi, i metodi generici |
| array e dizionari di valori semplici, nelle func che non usano altri oggetti | array e dizionari nelle altre func |

Anche i **generatori** (`docs/generatori in cpl2.md`) si traducono, con `native auto` sulla firma, sulla classe o sul modulo. Fra un elemento e
l'altro il C++ conserva le sue variabili e riparte da dopo lo `yield`. Conviene quando fra due `yield` c'è un calcolo: consegnare un elemento passa
comunque dall'interprete. `native` senza `auto` su un generatore resta l'errore `a generator cannot be 'native'`.

Un metodo ridefinito funziona come sempre: si esegue la versione della classe dell'oggetto, anche se quella classe non è
tradotta o sta in un altro modulo.

Tempi su questa macchina:

| | cpl2 | C++ |
|---|---|---|
| un milione di chiamate di un metodo che fa un calcolo | 740 ms | 26 ms |
| visitare 5 milioni di nodi di una lista, con un metodo per nodo | 690 ms | 160 ms |
| sommare `quantita * prezzo` di 100000 oggetti in un array | 16 ms | 6 ms |
| aumentare un milione di volte una variabile del modulo | 110 ms | 54 ms |
| un generatore che cerca i numeri primi fino a 100000 | 255 ms | 4 ms |
| un generatore che consegna un milione di `int` senza calcoli | 105 ms | 74 ms |
| un generatore che consegna 600000 stringhe lette da un array | 135 ms | 150 ms |
| creare un milione di nodi, chiamando dall'esterno un metodo di due righe | 380 ms | 430 ms |

- Conviene dove un corpo fa calcoli o cicli su oggetti che esistono già.
- Un corpo di una o due righe chiamato da codice non tradotto può andare **più piano**, come nell'ultima riga: entrare nel C++
  costa più di quello che si risparmia. Se anche chi lo chiama è tradotto, il costo sparisce.
- Compilare una libreria richiede da mezzo secondo a qualche secondo.

Se più di metà delle istruzioni di un corpo la esegue l'interprete, `--native` e `--build` lo dicono. È una nota, non un
errore: la libreria si crea lo stesso. Con questa proc alla riga 1 di `c.cpl`:

```
proc piuUno(int@ x) native auto
  x := x + 1
end
```

la nota è `c.cpl:1: note: native 'piuUno': 3 of 4 instructions run in the interpreter`.

Se almeno un corpo usa l'interprete, il file generato include anche `cpl2_oggetti.h`. In `<modulo>_native.h` quei corpi non ci sono: il tuo C++ non può
chiamarli.

### Array e dizionari

`contenitori.cpl` (in `docs/native/`, con `uso_contenitori.cpl` che lo prova):

```
proc ordina(array[int]! a, int! lo, int! hi) native auto
```

Una func tradotta riceve l'array di chi chiama, non una copia: `ordina` lo ordina sul posto, come in cpl2. Se due
variabili sono lo stesso array lo restano anche nel C++, e le modifiche fatte prima di un errore rimangono.

Una func che usa solo valori semplici e i loro array e dizionari è la più veloce: non passa mai dall'interprete. Per
restare in questo caso bisogna evitare:

- elementi di tipi diversi o `any` (`[1, "a"]`), array di oggetti, alias e unioni;
- `Values`, che dà un `array[any]`: usa `for each`;
- `is` e `switch type` su un array, `raise` di un array, `for each` su due collezioni;
- variabili del modulo, una `const` che è un array (passala come parametro) o che ha un valore calcolato;
- `try`, `?`, le func non `native`;
- in `Get`, un secondo valore di un altro tipo: con un `dict[float]` si scrive `d.Get(k, 0.0)`;
- `math.Pow` fra due `int` con un esponente che non è scritto direttamente, `iif` con un ramo `int` e uno `float`;
- un `post` che legge un parametro riassegnato dal corpo.

Con una di queste cose la func si traduce lo stesso, ma array e dizionari li gestisce l'interprete.

Tempi su questa macchina:

| | cpl2 | C++ |
|---|---|---|
| ordinare 200000 `int` con `ordina` | 585 ms | 31 ms |
| sommare un milione di `int` con `for each` | 68 ms | 5 ms |
| un milione di `d[k] := d.Get(k, 0) + 1`, dizionario ricevuto | 288 ms | 48 ms |
| lo stesso, dizionario locale | 259 ms | 26 ms |
| `primi(1000000)`, con un `array[bool]` locale | 431 ms | 5 ms |
| 1000 ricerche binarie in un array di un milione | 3 ms | 2 ms |
| 100000 somme di un array di 3 elementi | 31 ms | 22 ms |

- Di un array ricevuto si copiano solo i pezzi che il corpo tocca: una ricerca non paga la lunghezza dell'array.
- Conviene quando una chiamata fa molto lavoro. Con pochi elementi per chiamata si guadagna poco.
- Un dizionario locale è più veloce di uno ricevuto: le operazioni su quello ricevuto passano dall'interprete.

La libreria si compila con lo stesso comando. Con array o dizionari il C++ include anche `cpl2_contenitori.h` e
`ankler/unordered_dense.h`, che stanno nella cartella di cpl2 indicata da `-I`.

Una func con un array o un dizionario nella firma si chiama da cpl2 e dalle altre func tradotte, non dal tuo C++: in
`<modulo>_native.h` al suo posto c'è un commento.

### Le versioni e i thread

Una libreria con `native auto` va con l'interprete della versione per cui è stata tradotta. Se è di una versione precedente l'interprete usa i corpi
cpl2 e lo dice: `it was compiled by an earlier version of cpl2: compile it again with cpl2-comp --build`. Le librerie di soli corpi scritti a mano
restano valide.

I corpi tradotti di thread diversi girano insieme. Un ciclo lungo non blocca gli altri: a ogni giro guarda se qualcuno ha bisogno che si fermi un momento.

### Che cosa è garantito

La versione C++ dà gli stessi risultati del corpo cpl2 eseguito con `-c`, fino all'ultima cifra dei `float`, e gli
stessi errori: messaggio, riga e valore di `raise`. Un trabocco è `integer overflow` alla riga dell'operazione, e
`raise("voto negativo")` si prende con `catch (str s)`. I contratti si eseguono anche nelle chiamate fra func
tradotte, ricorsione compresa.

Le differenze:

- **senza `--contracts`** cpl2 non valuta i contratti, il corpo tradotto sì;
- **senza `-c`** cpl2 non controlla i tipi nelle assegnazioni, il C++ sì: `var int! z := nil` è un errore solo in C++, e così leggere una variabile o un attributo `T!` mai assegnato (`z: used before
  being assigned`).
  Un `result` mai assegnato invece resta `nil` in tutti e due. Senza `-c` un `array[int]` può contenere una stringa: il
  C++ non può leggerla e si ferma con `array[int]: value x is not compatible with type int`, anche se la stringa è
  solo vicina all'elemento letto;
- **una func dichiarata più avanti**, chiamata prima che il programma arrivi alla sua dichiarazione, in cpl2 è
  `name not found`; in C++ funziona;
- **un metodo ridefinito in un altro modulo con un risultato di un altro tipo**: se `valore()` dà un `int` nel modulo
  tradotto e una `str` in una classe derivata altrove, il C++ che lo chiama si ferma con `valore: value x is not
  compatible with type int`;
- **il segno di un `nan`** può cambiare nella stampa (`nan` o `-nan`);
- una ricorsione infinita fa cadere il programma, come in cpl2.

Non compilare con `-ffast-math`, che cambia i `float`: il file generato lo rifiuta.

### Se cambi il corpo

La libreria ricorda da quale corpo viene. Se modifichi il corpo, i contratti, una costante usata o una func chiamata
(per i corpi che usano oggetti, anche i tipi di attributi e variabili del modulo)
e rifai solo il `.pcd`, l'interprete se ne accorge ed esegue il corpo nuovo in cpl2:

```
numeri.pcd: note: native 'fib': the cpl2 body has changed: the cpl2 body is used
```

Per tornare al C++ si rifà la libreria. Se la func si è solo spostata nel file la libreria resta buona, ma gli errori
indicano le righe di prima finché non la ricompili.

`verify` legge il corpo cpl2. Qui il C++ viene da quello, quindi `proved` vale per tutti e due.
