# Elaborazione: `-?`, `=?` ed `elaborate`

Due segni scritti nel sorgente si rivolgono a un assistente (un modello linguistico, o qualunque programma che sappia rispondere):

- **`-? "che cosa deve fare"`** chiede di **scrivere** il codice;
- **`=? "che cosa dovrebbe fare"`** chiede di **controllare** che il codice già scritto lo faccia davvero.

Li svolge **`elaborate`**, uno strumento a parte (il comando è `cpl2-elaborate`) che riscrive il sorgente. Il compilatore, l'interprete e `verify` non chiamano mai
l'assistente: il risultato sta tutto nel sorgente, e chi lo riceve lo compila e lo esegue senza assistente.

La risposta a un `=?` non è un parere: sono contratti, leggi e `test`, che gli strumenti di cpl2 rieseguono. Un `test` che smentisce la
frase **resta nel sorgente e fallisce** finché non si corregge il codice o la frase.

`elaborate` fa anche un terzo lavoro, senza assistente: sostituisce il **`?` che è il tipo di una variabile** con il tipo del suo valore
(sezione 3.2).

Gli esempi sono stati eseguiti con un assistente finto (uno script con le risposte già scritte); output e messaggi sono quelli reali.

---

## 1. Un esempio

```cpl2
func int trovaMax(array[int]! a) pure
  =? "restituisce il massimo di a"
  result := 0
  for each int v in a
    if v > result
      result := v
    end
  end
end

func int! giorni(int! settimane)
  -? "il numero di giorni di quelle settimane"
end

? trovaMax([1, 5, 3]), " ", giorni(2)
```

```
$ ./cpl2-elaborate --list m.cpl
m.cpl:2: =? "restituisce il massimo di a" open
m.cpl:12: -? "il numero di giorni di quelle settimane" to write

$ ./cpl2-elaborate --assistant ./assistente m.cpl
m.cpl:2: =? "restituisce il massimo di a" ko
  checks: 0 post, 1 test (run)
  m:11: test trovaMax failed: expected -1, got 0
m.cpl:14: -? "il numero di giorni di quelle settimane" written: now an open =?
  checks: 1 post (1 proved), 0 tests
  m:16: overflow refuted
```

Il sorgente è diventato:

```cpl2
func int trovaMax(array[int]! a) pure
  =? "restituisce il massimo di a" ko #fadfa3fc
  -- con soli valori negativi restituisce 0
  result := 0
  for each int v in a
    if v > result
      result := v
    end
  end
end
test trovaMax([-3, -1]) = -1

func int! giorni(int! settimane)
  =? "il numero di giorni di quelle settimane"
  post result = settimane * 7
  result := settimane * 7
end

? trovaMax([1, 5, 3]), " ", giorni(2)
```

Il codice di `trovaMax` non è stato toccato: correggerlo spetta a chi l'ha scritto. Con
`result := iif(a.Len > 0, a[0], nil)` l'impronta non corrisponde più, e la domanda torna da esaminare:

```
$ ./cpl2-elaborate --list m.cpl
m.cpl:2: =? "restituisce il massimo di a" outdated
m.cpl:14: =? "il numero di giorni di quelle settimane" open
```

Il lancio successivo riesamina le due domande. I commenti e le prove già presenti restano: il commento «con soli valori negativi
restituisce 0» ora è falso e va tolto a mano.

## 2. `=?`: la domanda

`=? "frase"` è la **prima istruzione** di un corpo (func, proc, metodo, corpo separato `... func f`), di un blocco `begin` o di una classe (sezione 3.1), prima di `pre` e
`post`. Ce n'è una sola per corpo. Altrove è l'errore `'=?' must be the first statement of a func, proc, method, class or begin block`.
Eseguendo il programma non fa niente.

Dopo la frase, `elaborate` scrive l'**esito** e un'**impronta**:

| esito | significa | che cosa serve per scriverlo |
|---|---|---|
| nessuno | aperta | |
| `ok` | nessun errore trovato | almeno un `post`, o un `test` eseguito, e niente che fallisce (per una classe: sezione 3.1) |
| `ko` | smentita | un `test` o una legge che fallisce, o un obbligo `refuted` di `verify` in quel codice |
| `ask` | la frase non basta per decidere | un commento con la domanda da chiarire |

**`ok` non è una dimostrazione.** Vale quanto le prove che lo accompagnano: `post true` e un test banale bastano a ottenerlo. Il rapporto
dice quanti `post` ha dimostrato `verify` e quanti `test` ci sono; le prove si leggono nel sorgente, ed è lì che si giudicano.

### L'impronta

Le otto cifre dopo `#` riassumono la frase e il codice che è stato esaminato. Il compilatore le ricalcola ogni volta: se non corrispondono,
la domanda è **scaduta** (`outdated`) e il lancio successivo la riesamina.

| fa scadere l'esito | non lo fa scadere |
|---|---|
| cambiare la frase, il corpo, i contratti, la firma | commenti, spazi, righe vuote, spostare la func |
| cambiare una costante, un tipo o un enum del modulo che il corpo nomina | aggiungere o togliere leggi e test |
| cambiare una func o proc del modulo che il corpo chiama, e così via | un metodo chiamato con il punto, un altro modulo |

Una func chiamata che ha una sua `=?` conta solo con firma, contratti e frase: il suo codice lo sorveglia la sua domanda.

## 3. `-?`: la richiesta

`-? "frase"` si può scrivere dovunque vada un'espressione. Se il programma ci arriva, si ferma con `program not implemented: ToDo <frase>`.

`elaborate` svolge quelli che sono **un'istruzione**, soli sulla loro riga:

- se è l'unica istruzione del corpo, a parte `pre` e `post`, il codice prende il suo posto e la frase va in testa come `=?`;
- altrimenti al suo posto va un blocco:

```cpl2
func int! altro(int! n)
  var int! k := 1
  begin
    =? "metti in k il quadrato di n"
    k := n * n
  end
  result := k
end
```

Le variabili dichiarate nel blocco non si vedono dopo: quelle che servono vanno dichiarate **prima** del `-?`.

La domanda resta **aperta**: chi ha scritto il codice non lo approva nello stesso passo. La esamina il lancio successivo, volendo con un
altro assistente.

Un `-?` usato come valore (`x := -? "la media"`) è segnalato e lasciato com'è.

### 3.1 Le classi

`-?` può essere anche il corpo di una classe, da solo: accanto ad altri membri è l'errore `'-?' must be the only statement of a class body`.
La classe si dichiara normalmente; il programma si ferma quando ne costruisce un'istanza.

```cpl2
class [int dim] fvector
  -? "vettore di float di dimensioni fisse, a zero, con lettura e scrittura per indice"
end
var any v := fvector[3]()
v[1] := 2.5
? v[0], " ", v[1]
```

Il codice prende il suo posto, e la frase va in testa come domanda su **tutta la classe**. Esaminata nel lancio successivo:

```cpl2
class [int dim] fvector
  =? "vettore di float di dimensioni fisse, a zero, con lettura e scrittura per indice" ok #8568e764
  -- provato con dimensione 3
  invariant v.Len <= dim
  var array[float]! v := []
  proc Init()
    for int i := 1 to dim
      v.Append(0.0)
    end
  end
  func float! Slice(int! i)
    post result = v[i]
    result := v[i]
  end
  proc Storeslice(int! i, float! x)
    v[i] := x
  end
end
law fvector.scrive(int! i, float! x)
  var fvector[3] a := fvector[3]()
  a[i] := x
  post a[i] = x
end
test fvector for each [0, 2, 1.5]
```

La frase deve dire **quali operazioni servono**: «vettore di float» non dice se servono la somma o il confronto, e l'assistente scrive solo quello
che la frase e il resto del sorgente chiedono.

Per una classe `ok` è più severo che per una func: serve un **`test C for each [...]` che esegue delle leggi**, tutte con campioni adatti. Un `post`
o un invariante da soli non bastano, perché lasciano fuori gli altri metodi. Di una classe generica le leggi provano solo le istanziazioni che
scrivono: qui `fvector[3]`, non ogni `dim`.

I metodi possono avere le loro domande. L'impronta della classe comprende la testata, gli attributi, gli stati, gli invarianti, i metodi e le classi
basi (e quelle in `<I>`) dello stesso modulo; un metodo o una base che ha una sua `=?` conta senza i corpi. Cambiare un metodo senza domanda fa
quindi scadere anche quella della classe.

### 3.2 `?` come tipo: dedurlo dal valore

`var ? x := 1` dichiara una variabile senza dirne il tipo. Se non si fa niente `?` vale `any`; **`elaborate` lo sostituisce con il tipo del valore**,
come `auto` in C++. Non serve un assistente: il tipo lo dice `verify`.

```cpl2
class punto
  var ? x := 0
end
var ? n := 1
var ? nomi := ["ada", "bruno"]
var ? p := punto()
var ? doppi := [i * 2 for each ? i in [1, 2, 3]]
for each ? s, ? k in nomi
  ? k, " ", s
end
var ? misto := 1
misto := "uno"
var ? vuoto := []
```

```
$ ./cpl2-elaborate m.cpl
m.cpl:2: ? x: int
m.cpl:4: ? n: int
m.cpl:5: ? nomi: array[str]
m.cpl:6: ? p: punto
m.cpl:7: ? doppi: array[int]
m.cpl:7: ? i: int
  m:7: type of doppi not proved
m.cpl:8: ? s: str
m.cpl:8: ? k: int
m.cpl:11: ? misto left: with int: m:12: type of misto: mismatch
m.cpl:13: ? vuoto left: the type of the value is not known
```

Il sorgente è diventato:

```cpl2
class punto
  var int x := 0
end
var int n := 1
var array[str] nomi := ["ada", "bruno"]
var punto p := punto()
var array[int] doppi := [i * 2 for each int i in [1, 2, 3]]
for each str s, int k in nomi
  ? k, " ", s
end
var ? misto := 1
misto := "uno"
var ? vuoto := []
```

- **`any` scritto per esteso non si tocca**: `any` è una scelta, `?` una domanda.
- Vale per `var`, `const`, gli attributi con un valore iniziale e le variabili di `for`, `for each`, comprensioni, `all` ed `exists`. Non per i
  parametri, i risultati, `catch (? e)` e i tipi composti (`array[?]`).
- Il tipo è **senza `!`**: `var int x`, anche se il valore non è mai `nil`. Per escluderlo si scrive `var ?! x := 1`, che diventa `int!`.
- `[1, 2]` è `array[int]`; con elementi di tipi diversi `array[any]`. `[]` e `nil` non dicono il tipo, e il `?` resta.
- In `var ? a := 1, b := 2` il tipo è uno solo: se i valori sono di tipi diversi il `?` resta.
- **Un tipo che non va bene non si scrive.** Il risultato deve compilarsi e `verify` non deve confutare niente di nuovo: qui sopra `misto` riceve
  poi una stringa. Il controllo vede le scritture nel codice che `verify` sa seguire.
- Sotto una riga compaiono le assegnazioni che ora hanno un tipo da rispettare e che `verify` non sa dimostrare (`type of doppi not proved`): con
  `-c` le controlla l'interprete. Capita con le comprensioni e con i metodi chiamati su un parametro, che una classe derivata può ridefinire.
- Un tipo cambia il comportamento, come se lo si fosse scritto: con `float` un `int` assegnato dopo diventa `float`, e un array `array[int]` rifiuta con
  `-c` una stringa.

I `?` si sostituiscono **prima** di lavorare sui segni, perché cambiano il codice e quindi l'impronta: un `=?` già `ok` su quel codice diventa scaduto.
`--types` fa solo questo lavoro; `--list` e `--dry-run` lo mostrano senza scrivere, `--line` lo limita a una riga. Finché resta un `?` l'uscita è 1: se è
voluto, si scrive `any`.

### 3.3 `reads ?` e `modifies ?`: riempire le liste

`reads` e `modifies` dicono quali variabili del modulo una funzione legge e modifica (`docs/contratti in cpl2.md` 5.2). Con `?` al posto della lista
la scrive `elaborate`, senza assistente:

```cpl2
var int! totale := 0, letti := 0
var any f := nil
proc leggi() modifies ?
  letti := letti + 1
end
func int! prossimo(int! n) reads ? modifies ?
  leggi()
  result := totale + n
end
proc avvisa() modifies ?
  f()
end
```

```
$ ./cpl2-elaborate m.cpl
m.cpl:3: modifies of leggi: letti
m.cpl:6: modifies of prossimo: letti
m.cpl:6: reads of prossimo: letti, totale
m.cpl:10: modifies ? of avvisa left: line 11: a call that verify does not follow
```

Le firme sono diventate `proc leggi() modifies letti` e `func int! prossimo(int! n) reads letti, totale modifies letti`: una variabile letta
e modificata compare in tutte e due. (`verify` accetta anche `reads totale modifies letti`, perché ciò che è in `modifies` si può anche leggere.) Una lista lunga va a capo con `\`. Se il codice contiene qualcosa che `verify` non sa seguire il `?` resta, con il motivo, e l'uscita è 1.

In un metodo le liste contengono anche gli attributi, `modifies this.zzz, xxx`.

`--effects` fa solo questo lavoro; `--list`, `--dry-run` e `--line` (la riga della firma) valgono come per i tipi. Le liste si riempiono dopo i tipi, e non
cambiano l'impronta delle domande. Per rifare una lista quando il codice è cambiato si rimette il `?`; per vederla soltanto, `cpl2-verify --effects`.

## 4. Il comando

```
$ ./cpl2-elaborate -h
usage: cpl2-elaborate [options] <source>
writes the code asked by -? "...", answers the questions =? "...", deduces the types ? and fills reads ? and modifies ? of a cpl2 source
  --list         list the marks and write nothing
  --line         <n>: only the mark on line n, whatever its verdict
  --types        only replace the type ? of the variables with the type of their value (no assistant)
  --effects      only fill the lists reads ? and modifies ? of the functions (no assistant)
  --dry-run      print the resulting source, do not write it
  --assistant    <command>: reads a request on stdin, answers on stdout (default: CPL2_ASSISTANT)
  --answer       <file>: with --line, use the answer in this file (-: stdin) instead of an assistant
  --code         with --line, print the code a =? is about, without the question and the comments
  --run          run laws and tests even if the program uses the module file
  --path, -p     <folder>: search it too for the imported modules, before lib (can be repeated)
  --help, -h     print this help
```

Senza `--line` lavora sui tipi `?`, sulle liste `reads ?` e `modifies ?`, sui `-?`, sui `=?` aperti e su quelli scaduti. Uscita: `0` tutto fatto (anche con esiti `ko` e `ask`), `1` qualcosa è
rimasto com'era, `2` errore nella riga di comando o sorgente che non si compila. `cpl2-comp`, `cpl2-verify` e `cpl2` devono stare
accanto a `elaborate`; `verify` ha bisogno di `z3`.

Il sorgente si scrive **una volta sola**, alla fine, e solo se nel frattempo non è cambiato: altrimenti `elaborate: m.cpl has changed in the
meantime: not written`. Conviene partire da un sorgente salvato nel controllo di versione, così `git diff` mostra che cosa è stato aggiunto.

### L'assistente

Non ce n'è uno predefinito: **il comando riceve il sorgente intero e può mandarlo a un servizio esterno**, quindi lo sceglie chi lancia
`elaborate`, con `--assistant "<comando>"` o con la variabile `CPL2_ASSISTANT`. È una riga per la shell: riceve la richiesta su stdin e
risponde su stdout. Senza: `elaborate: no assistant: use --assistant or set CPL2_ASSISTANT`.

**Un agente non è solo un modello.** Programmi come `claude` e `opencode` hanno strumenti propri: leggono file, ne scrivono, lanciano
comandi. Farli partire da una cartella vuota **non basta**: in una prova del 2026-12-24 `opencode run`, lanciato così, ha cercato nel
disco, ha letto file del progetto e ha lanciato `elaborate` per conto suo. Oltre a mandare fuori più di quanto si voleva, può trovare
la risposta già scritta altrove. Vanno configurati **senza strumenti**, o chiusi in un contenitore che non vede il resto del disco.

Con Claude Code si fa con due opzioni: `--tools ""` toglie gli strumenti, `--safe-mode` non carica istruzioni del progetto e plugin. È il
comando con cui `elaborate` è stato provato:

```sh
./cpl2-elaborate --assistant 'claude -p --safe-mode --tools "" --no-session-persistence' m.cpl
```

Per ogni `=?` l'assistente è chiamato due volte. La prima volta vede il codice **senza la frase e senza commenti** e dice che cosa fa; la
seconda riceve la frase, il sorgente e quella descrizione. Chi legge subito la frase tende a confermarla.

### Una risposta già scritta: `--answer` e `--code`

Se la risposta c'è già, scritta a mano o da un assistente con cui si sta lavorando, si consegna senza lanciarne un altro:

```
$ ./cpl2-elaborate --line 2 --answer risposta.txt m.cpl
m.cpl:2: =? "restituisce il massimo di a" rejected: 'verdict ok', but laws or tests fail:
  m:11: test trovaMax failed: expected -1, got 0
```

I controlli sono gli stessi, ma il tentativo è uno solo: se la risposta è rifiutata il sorgente resta com'era e l'uscita è 1. Serve `--line`,
perché una risposta riguarda un segno solo; `-` al posto del file legge da stdin.

`./cpl2-elaborate --line 2 --code m.cpl` stampa il codice a cui si riferisce la domanda, senza la frase e senza commenti: serve a farlo
descrivere da chi non sa che cosa dovrebbe fare.

### La skill per Claude Code

`.claude/skills/cpl2-elaborate/SKILL.md` insegna a Claude Code questo lavoro. Aprendo il progetto basta chiedere "controlla i `=?` di
prog.cpl", o scrivere `/cpl2-elaborate`. Per usarla in altre cartelle si copia in `~/.claude/skills/`.

| | skill | `--assistant` |
|---|---|---|
| l'assistente vede | tutto il progetto | il sorgente e il manuale per LLM |
| se la frase è ambigua | chiede | scrive `ask` |
| prima di rispondere | può fare prove | no |
| "il codice non si cambia" | è un'istruzione: controllare con `git diff` | garantito, se l'assistente non ha strumenti |
| si usa | lavorando insieme | da uno script, con qualunque modello |

In tutti e due i casi i controlli, l'esito e l'impronta sono di `elaborate`.

### Le garanzie

- L'assistente **non scrive file**: risponde con delle voci (sezione 5) che `elaborate` controlla e mette al loro posto. (Che cosa altro
  faccia il comando scelto, `elaborate` non lo sa.)
- Esaminando un `=?` si possono solo **aggiungere** righe e riscrivere l'esito: le istruzioni restano identiche.
- `assume` non si può aggiungere, nemmeno nel codice di un `-?`.
- Ogni risposta si prova in una cartella temporanea: deve compilarsi e rispettare la tabella della sezione 2. Se no, il motivo torna
  all'assistente; dopo 3 risposte rifiutate quel segno resta com'era.
- I test eseguono il programma, compreso il codice appena scritto: senza librerie native, per 10 secondi al massimo. Se il programma o un
  modulo che importa usa `file`, `socket`, `ipc`, `zip`, `os` o `term`, **non si esegue** senza `--run`: `not run: the program uses the module file (--run to run it)`. Vale anche per i moduli trovati in `lib` o in una cartella di `--path`
  (`docs/moduli in cpl2.md` 7.1).

Un `pre` aggiunto cambia che cosa può passare chi chiama: il rapporto lo elenca (`new condition for the callers: pre n >= 0`). Un `post`
aggiunto si controlla a ogni chiamata: se smentisce il codice, il programma si ferma lì.

## 5. Istruzioni per l'assistente

Le richieste le contengono già, in inglese, insieme a `docs/cpl2 per LLM.md`; questo serve a chi vuole scrivere un proprio assistente.

La risposta è testo, una voce per riga. Una riga che non comincia con una voce fa rifiutare tutta la risposta.

| voce | dove va | per |
|---|---|---|
| `verdict ok`, `verdict ko`, `verdict ask` | sulla riga di `=?` | `=?`, obbligatoria |
| `comment <testo>` | sotto `=?`, come commento | tutti |
| `head <pre o post>` | sotto `=?`, dopo i commenti | tutti, non le classi |
| `head <invariant>` | sotto `=?`, dopo i commenti | classi |
| `at <riga> <assert>` | prima di quella riga | `=?` |
| `at <riga> <invariant>` | in testa al ciclo che comincia a quella riga | `=?` |
| `at <riga> <pre o post>` | in testa al metodo che comincia a quella riga, dopo la sua `=?` | `=?` di una classe |
| `after <law o test>` | dopo l'`end` | func, proc e classi del modulo |
| `after law s.n(<parametri>)`, le istruzioni, `end law` | lo stesso: una legge con il corpo | func, proc e classi del modulo |
| `code`, le istruzioni, `end code` | al posto di `-?` | `-?`, obbligatoria |

La risposta che ha dato l'esito della sezione 1:

```
verdict ko
comment con soli valori negativi restituisce 0
after test trovaMax([-3, -1]) = -1
```

Quale prova scegliere:

- un **`post`** per una promessa su ogni risultato, se controllarla costa poco: gira a ogni chiamata;
- una **legge** con `test f for each [campioni]` se il controllo scorre un contenitore o confronta più chiamate. La func dev'essere `pure`,
  e la legge conta solo se un `test` la esegue. Un parametro può essere `nil`: `x <> nil implies ...`;
- un **`test`** per un caso solo; in particolare per smentire;
- fra i campioni mettere i casi insoliti: vuoto, zero, negativi, `nil`;
- poche prove, perché restano nel sorgente: una o due leggi, un `for each` con al massimo 8 campioni, al massimo 3 `test` singoli; non
  ripetere quelle che ci sono già, che si rieseguono comunque;
- nei commenti non citare numeri di riga: cambiano;
- metodi e blocchi `begin` non hanno leggi né test: si usano `head` e `at`;
- per una classe servono leggi con il corpo: costruiscono un'istanza, chiamano più metodi e promettono il risultato. In un `post` si chiamano solo
  metodi `pure`: il risultato degli altri va messo prima in una variabile;
- il `code` di una classe contiene solo i suoi membri, senza testata né `end`; niente `native`, leggi e `test` (vanno in `after`);
- se la frase si può leggere in due modi, `verdict ask` e la domanda in un `comment`.

## 6. `verify` e le domande

`verify` elenca le domande che non sono `ok` (con `--all` anche quelle) e ne fa un riepilogo:

```
$ ./cpl2-verify m
m:6: operand not proved
  possible counterexample: a = <other value>
m:16: overflow refuted
  counterexample: settimane = -4776389090514735689
m:2: question "restituisce il massimo di a" ko
m:14: question "il numero di giorni di quelle settimane" open
verify: questions: 1 open, 0 outdated, 1 ko, 0 ask, 0 ok
verify: 3 proved, 1 refuted, 1 not proved
```

Le domande non cambiano i conti né il codice d'uscita: la risposta di un assistente non è una prova.

## 7. Cosa non c'è ancora

- `=?` in testa a un modulo, e `-?` al livello del modulo («scrivi una classe» senza la sua testata).
- `-?` accanto ad altri membri di una classe, per aggiungerne.
- Provare le leggi su versioni alterate del codice, per scoprire quelle che non distinguono il codice giusto da quello sbagliato.
- `-?` come valore dentro un'espressione.
- Il tipo di un `?` senza valore iniziale, preso dalle assegnazioni successive; quello di una variabile che contiene una func, un tipo o un modulo, o il
  risultato di un accessore di classe.
- Togliere commenti e prove superati quando una domanda si riesamina.
- `elaborate` è stato provato con assistenti finti e, su un solo sorgente di tre func, con Claude; solo su Linux. Su Windows il limite di tempo dell'esecuzione non c'è.
