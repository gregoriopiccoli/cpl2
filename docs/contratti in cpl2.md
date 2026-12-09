# I contratti in cpl2

Un **contratto** dice che cosa una parte del programma si aspetta e che cosa garantisce. In cpl2 ha due
usi:

- a **runtime** ogni contratto è un controllo: una condizione falsa ferma il programma con un errore
  sulla riga del contratto;
- **staticamente** `./verify` prova a dimostrare, senza eseguire niente, che i contratti valgono sempre,
  e se non valgono trova un controesempio (sezione 9).

Ogni esempio è stato eseguito: gli output e i messaggi riportati sono quelli reali. Nei messaggi `m`
sta per il nome del modulo.

---

## 1. Panoramica

| costrutto | dove | significato |
|---|---|---|
| `pre <cond> [: <msg>]` | in testa al corpo di una func, proc, metodo o blocco `begin` | precondizione: vera all'ingresso |
| `post <cond> [: <msg>]` | nello stesso punto | postcondizione: vera all'uscita |
| `old.x` | solo dentro un `post` | il valore di `x` all'ingresso |
| `result` | in una func | il risultato, leggibile (anche nei `post`) |
| `assert <cond> [: <msg>]` | ovunque ci sia un'istruzione | un fatto che deve valere qui; `verify` lo deve dimostrare |
| `assume <cond> [: <msg>]` | ovunque ci sia un'istruzione | un fatto che si dà per vero; `verify` lo usa come ipotesi |
| `begin ["etichetta"] ... end` | ovunque ci sia un'istruzione | un blocco con i suoi `pre`/`post` |

Nelle condizioni si possono usare `implies`, i confronti concatenati (`0 <= i < n`) e i quantificatori
`all`/`exists` (sezione 7).

I contratti sono **sempre attivi**, con o senza `--typecheck`: non ci sono livelli per spegnerli.

---

## 2. `pre`: precondizioni

```
func int! massimo(array[int!]! a)
  pre a.Len > 0 : "array vuoto"
  result := a[0]
  for each int! v in a
    if v > result
      result := v
    end
  end
end
? massimo([3, 9, 2])     -- 9
? massimo([])            -- errore: 2: pre: array vuoto
```

- Un `pre` si controlla **all'ingresso**, dopo il legame dei parametri e prima di qualunque altra
  istruzione del corpo.
- Messaggio: senza testo è `pre failed`; con `: <msg>` è `pre: <msg>`, dove `<msg>` è un'espressione
  qualunque, stampata. L'errore è sulla riga del `pre`.
- Più `pre` si controllano nell'ordine del testo.
- **Posizione:** `pre` e `post` stanno solo **in testa** al corpo, prima di ogni altra istruzione e in
  qualunque ordine fra loro; righe vuote e commenti sono ammessi. Altrove è un errore di
  compilazione:

  ```
  proc q()
    ? 1
    pre true        -- 'pre' must be at the start of a func, proc, method or begin block
  end
  ```

- `require` ed `ensure` non sono parole del linguaggio: sono nomi normali.

---

## 3. `post`: postcondizioni

```
func int sbagliata(int! n)
  post result > n : "deve crescere"
  result := n
end
? sbagliata(1)          -- errore: 2: post: deve crescere
```

- Un `post` si controlla **all'uscita**, dopo l'ultima istruzione del corpo. Il compilatore lo sposta
  in fondo: per questo in testa può nominare variabili del corpo, che vede con i **valori finali**:

  ```
  proc locali()
    post k = 2
    var int k := 1
    k := k + 1
  end
  ```

- **Unico punto di uscita.** In cpl2 un corpo finisce solo arrivando alla fine o con un'eccezione:
  `return` e `break` non esistono, per scelta. Quindi un `post` si controlla sempre, una volta sola,
  nell'unico punto di uscita. Un'uscita per eccezione salta i `post`: la funzione non ha garantito
  niente.
- Messaggi: `post failed` o `post: <msg>`, sulla riga del `post`.

### 3.1 `result`

In una func `result` si **legge** oltre che assegnare, nel corpo e nei `post`:

- prima della prima assegnazione vale `nil`;
- letto fuori da una func è l'errore `result: not inside a func`.

```
func int somma(int n)
  result := 0
  for int i := 1 to n
    result := result + i
  end
end
```

### 3.2 `old.x`: il valore all'ingresso

Dentro un `post`, `old.x` è il valore che `x` aveva **all'ingresso** nella funzione:

```
var int contatore := 0
proc incr()
  post contatore = old.contatore + 1
  contatore := contatore + 1
end

class Conto
  var int saldo := 0
  proc deposita(int importo)
    pre importo > 0 : "importo non positivo"
    post saldo = old.saldo + importo
    saldo := saldo + importo
  end
end
```

- **Cosa si può nominare.** `x` può essere un parametro (anche per riferimento: si salva il valore
  della variabile del chiamante), un nome del modulo o un attributo dell'istanza in un metodo. Non le
  variabili locali del corpo, che all'ingresso non esistono ancora.
- **Dove.** `old` fuori da un `post` è un errore di compilazione: `'old' can only be used in a post
  condition`.
- **Costo.** Il valore si salva solo per le variabili che un `post` nomina con `old`.
- **Si salva il valore, non una copia del contenuto.** Per un array modificato sul posto, `old.a` e `a`
  sono **lo stesso oggetto**:

  ```
  proc aggiungi(array[int]@ a)
    post a.Len = old.a.Len      -- vero! old.a e' lo stesso array, gia' allungato
    a.Append(1)
  end
  ```

  Per confrontare la lunghezza, o un altro valore, si deve salvare quel valore. Un `old` che fotografi
  il contenuto è previsto ma non c'è ancora.

---

## 4. `assert` e `assume`

```
var int k := 5
assert 0 <= k < 10
assert k > 0 : "k deve essere positivo"
assume k < 1000
```

- A runtime si comportano **allo stesso modo**: niente se la condizione è vera, altrimenti un errore.
  I messaggi sono `assert failed` / `assert: <msg>` e `assume failed` / `assume: <msg>`.
- **La differenza è per `verify`:**
  - `assert` è un **obbligo**: `verify` deve dimostrare che la condizione vale sempre in quel punto;
  - `assume` è un'**ipotesi**: `verify` la dà per vera e la usa per dimostrare il resto. Serve a dire
    al verificatore ciò che non può sapere da solo, come i limiti di un dato letto da fuori. Da usare
    con prudenza: un `assume` falso rende "dimostrato" quello che segue.
- Sono istruzioni, non chiamate: `assert(c, "m")` è un errore di sintassi.

---

## 5. Regole comuni alle condizioni

- **Bool.** La condizione deve valere `true` o `false`: un altro valore è l'errore `<costrutto>: the
  condition is not a bool` (`assert`, `assume`, `pre`, `post`).
- **Messaggio.** Il messaggio dopo `:` si calcola **sempre**, anche quando la condizione è vera.
  Conviene quindi un'espressione senza effetti e poco costosa.
- **Righe.** Gli errori sono sulla riga del contratto, non su quella della chiamata. Per un `pre`
  fallito la chiamata responsabile non è indicata, perché non ci sono stack trace; `verify` invece
  segnala `pre of f` proprio sulla riga della chiamata.
- **Effetti collaterali.** Una condizione dovrebbe solo leggere. Un contratto che chiama una funzione
  con effetti cambia il comportamento del programma.

---

## 6. Blocchi `begin`

Un blocco `begin ... end` dà a un pezzo di codice qualsiasi il suo contratto, con le stesse regole di
una funzione:

```
var int saldo := 100
begin "prelievo"
  pre saldo >= 30 : "saldo insufficiente"
  post saldo = old.saldo - 30
  saldo := saldo - 30
end
? saldo        -- 70
```

- L'**etichetta** fra virgolette è facoltativa e serve solo a dare un nome al blocco.
- Si può usare dove si può scrivere un'istruzione: modulo, corpi, cicli, blocchi annidati.
- `pre` e `post` vanno in testa al blocco. I `post` si controllano alla fine del blocco e vedono i
  valori finali delle sue variabili.
- `old.x` è il valore all'ingresso **nel blocco**. In un ciclo si salva di nuovo a ogni giro.
- Il blocco è un blocco di visibilità: le sue `var` non esistono dopo l'`end`.
- Per `verify` il `pre` di un blocco è un obbligo, verificato dove si entra nel blocco.

---

## 7. Scrivere le condizioni

### 7.1 `implies`

`a implies b` vale come `(not a) or b`, in cortocircuito: con `a` falso `b` non si calcola. Si usa per
le condizioni con un caso:

```
func int dividi(int a, int b)
  pre b <> 0 implies a >= 0
  result := a
end
```

`implies` ha la precedenza più bassa fra gli operatori logici ed è associativo a destra.

### 7.2 Confronti concatenati

`a < b < c`, `a <= b <= c`, `a < b <= c` e `a <= b < c` valgono come la congiunzione dei due confronti.
I tre termini si calcolano una volta sola. I termini possono essere al massimo tre e gli operatori
solo `<` e `<=`.

```
assert 0 <= k < 10
```

### 7.3 Quantificatori: `all` ed `exists`

Per parlare di **tutti** gli elementi di una collezione o di un intervallo:

```
all T v in collezione : predicato
all T v, U k in collezione : predicato        -- valore e chiave
all T i := a to b [step s] : predicato        -- intervallo di interi (anche downto)
exists ...                                    -- le stesse forme
```

```
func int! massimo(array[int!]! a)
  pre a.Len > 0 : "array vuoto"
  post exists int! v in a : v = result        -- il risultato e' un elemento
  post all int! v in a : v <= result          -- e nessuno e' piu' grande
  ...
end

proc ordina(array[int]! a)
  post all int i := 0 to a.Len - 2 : a[i] <= a[i + 1]
  ...
end
```

- **Cortocircuito.** `all` si ferma al primo predicato falso, `exists` al primo vero.
- **Dominio vuoto.** Su un dominio vuoto `all` vale `true` ed `exists` vale `false`.
- **La variabile** è dichiarata dal quantificatore, con il tipo obbligatorio. Esiste solo nel
  predicato, non nella collezione né negli estremi.
- **Precedenza.** Il predicato si estende fin dove può a destra: `all ... : p and q` quantifica `p and
  q`. Come operando di `and`/`or` o di un confronto, il quantificatore va fra parentesi.
- **Errori nel predicato.** Valgono come ovunque, per esempio un indice fuori range. Si proteggono con
  i limiti giusti o con `implies`: `all int i := 0 to n : i < a.Len implies a[i] > 0`.
- **Costo.** Un quantificatore è un ciclo: costa un giro sulla collezione ogni volta che il contratto
  si controlla.

---

## 8. Contratti nei metodi

Nei metodi i contratti funzionano allo stesso modo: i nomi degli attributi si leggono direttamente, e
`old.saldo` salva l'attributo all'ingresso.

```
class Conto
  var int saldo := 0
  func int preleva(int importo)
    pre importo <= saldo
    post saldo = old.saldo - importo
    post result = importo
    saldo := saldo - importo
    result := importo
  end
end
```

Un metodo che ne ridefinisce un altro **non eredita** i contratti della base: ha solo i suoi. Anche
l'eredità dei contratti delle interfacce non c'è ancora.

---

## 9. `verify`: dimostrare i contratti

```sh
./compiler prog.cpl
./verify prog.pcd             # il .pcd si puo' omettere: ./verify prog
./verify --all prog           # elenca anche gli obblighi dimostrati
./verify --solver /path/z3 prog
```

`verify` legge il p-code, non esegue niente, e per ogni **obbligo** chiede a un risolutore SMT (`z3`)
se esiste un input che lo viola.

### 9.1 Gli obblighi

| obbligo | da dove viene |
|---|---|
| `assert` | ogni `assert` |
| `post` | ogni `post`, nella sua funzione |
| `pre` | il `pre` di un blocco `begin` |
| `pre of f` | il `pre` di `f`, **in ogni punto in cui `f` è chiamata** |
| `overflow` | `+ - *`, meno unario, `/`, `div`, il passo del `for` |
| `division by zero` | `/ div mod` |
| `operand` | un operando che renderebbe l'operazione un errore: `nil` o un bool in un'aritmetica, una condizione non bool, un confronto fra tipi incompatibili |
| `type of x` | una scrittura in una variabile dichiarata `int`, `int!`, `bool`, `bool!` |

Come ipotesi `verify` usa:
- i `pre` della funzione in cui si trova;
- gli `assume`;
- i `post` delle funzioni chiamate, dopo la chiamata.

### 9.2 Gli esiti

| esito | significato |
|---|---|
| `proved` | vale sempre (per un'esecuzione con `--typecheck`) |
| `refuted` | il risolutore ha trovato input che lo violano: segue un `counterexample:` |
| `not proved` | né dimostrato né confutato: un'approssimazione (ciclo, chiamata opaca, tipo non modellato), con un `possible counterexample:` |
| `unsupported <PCODE>` | l'unità si è fermata su un costrutto che `verify` non conosce |

Il codice di uscita è 1 se qualcosa è `refuted`, altrimenti 0. Gli errori di `verify` stesso (file,
solutore mancante) danno 2.

### 9.3 Un esempio

```
func int! assoluto(int! x)
  post result >= 0
  if x < 0
    result := -x
  else
    result := x
  end
end

func int! media(int! a, int! b)
  pre a >= 0 and b >= 0
  post result <= a or result <= b
  result := (a + b) div 2
end

func int! dimezza(int! n)
  pre n > 0
  result := n div 2
end

var int! z := dimezza(0)
```

```
$ ./verify v1
v1:4: overflow refuted
  counterexample: x = -9223372036854775808
v1:13: overflow refuted
  counterexample: a = 1, b = 9223372036854775807
v1:21: pre of dimezza refuted
verify: 5 proved, 3 refuted, 0 not proved
```

Tre errori veri, nessuno visibile a occhio:

- **riga 4:** `-x` con `x` uguale al minimo degli interi a 64 bit trabocca (in cpl2 è un errore,
  `integer overflow`);
- **riga 13:** `a + b` trabocca con due interi grandi, anche se la media starebbe in un `int`;
- **riga 21:** `dimezza(0)` viola `pre n > 0`.

I due `post` invece sono `proved` (si vedono con `--all`). Il controesempio si può rieseguire con
l'interprete: deve fallire con il messaggio dell'obbligo.

### 9.4 Come aiutare `verify`

- **`T!` invece di `T`.** I tipi senza `!` ammettono `nil`, e un `int` che può essere `nil` rende ogni
  aritmetica un possibile errore `operand`. Molti `refuted` spariscono dichiarando `int!`.
- **`pre` per gli input,** che diventano ipotesi nel corpo e obblighi in ogni chiamata.
- **`assume` per i fatti esterni** che `verify` non può conoscere.
- **`post` per le funzioni chiamate:** dopo la chiamata `verify` conosce del risultato solo il tipo e i
  `post`.

### 9.5 Limiti attuali

`verify` modella solo interi e booleani. Stringhe, float, date, contenitori e oggetti sono valori
sconosciuti. I cicli, i quantificatori, le chiamate fra moduli, `inherited` e gli argomenti per nome o
spread rendono il percorso **approssimato**: lì ci si può aspettare `not proved`, mai un `proved` o un
`refuted` sbagliato. Le chiamate risolte (funzioni del modulo chiamate per nome, con argomenti
posizionali) usano `pre` e `post` del chiamato fino a profondità 3.

---

## 10. Cosa non c'è ancora

- `invariant` di classe e di ciclo: si compila come commento.
- Le leggi delle funzioni astratte; i contratti delle interfacce e la loro eredità.
- Livelli per spegnere i controlli a runtime (`--contracts`), e la rimozione dal `.pcd` dei controlli
  dimostrati da `verify`.
- `old` che fotografa il contenuto di un contenitore, e `old(espressione)`.
- Contratti limitati a funzioni pure.
- I quantificatori come formule per il risolutore (servono gli array nel modello di `verify`).
- I predicati di libreria con significato noto al risolutore: `Sorted`, `Permutation`, `Count`...
