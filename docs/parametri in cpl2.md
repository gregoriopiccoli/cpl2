# I parametri in cpl2

Questo manuale descrive tutti i modi di **dichiarare** i parametri di `proc`, `func` e metodi, e tutti
i modi di **passare** gli argomenti nel punto di chiamata. Le stesse regole valgono per le funzioni
del modulo, per i metodi, per il costruttore (`Init`), per `inherited` e, con poche differenze
(sezione 9), per i built-in.

Ogni esempio è stato eseguito con `./interpreter -c`: gli output e i messaggi riportati sono quelli
reali. Nei messaggi `m` sta per il nome del modulo.

---

## 1. Panoramica

| dichiarazione | significato | sezione |
|---|---|---|
| `int a` | parametro con tipo, accetta anche `nil` | 2 |
| `int! a` | parametro che rifiuta `nil`: di fatto obbligatorio | 2.2 |
| `int a := 5` | parametro con valore di default | 3 |
| `int@ a` | parametro per riferimento (scrive la variabile del chiamante) | 4 |
| `int@ a := 0` | per riferimento, facoltativo | 4.3 |
| `int a ...` | variadico: raccoglie gli argomenti posizionali in più | 5.1 |
| `any o*` | variadico per nome: raccoglie gli argomenti con nome in più | 5.2 |

| nella chiamata | significato | sezione |
|---|---|---|
| `p(1, 2)` | posizionale | 6.1 |
| `p(b := 2, a := 1)` | per nome | 6.2 |
| `p(1, b := 2)` | misto | 6.3 |
| `p(@v)`, `p(x := @v)` | passaggio per riferimento | 4 |
| `p(a!)` | "ribaltamento" (spread): un array, una tupla o un dict diventa più argomenti | 7 |

---

## 2. Dichiarare un parametro

Ogni parametro ha un **tipo** e un **nome**, nell'ordine `tipo nome`:

```
proc saluta(str nome, int volte)
func float media(float a, float b)
```

Il tipo può essere qualunque tipo di cpl2:
- `any` (o `?`) per non dire niente;
- una classe, un'unione (`int|str`), un contenitore (`array[int]`), un tipo con `with`, una firma di
  funzione (sezione 8).

`func` indica anche il tipo del risultato, prima del nome (`func float media(...)`); il risultato si
assegna con `result :=`.

### 2.1 Adattamento e controllo del tipo

- **Promozione.** Un `int` passato a un parametro `float` diventa un `float`, **sempre**, anche senza
  `--typecheck`:

  ```
  ? media(1, 2)          -- 1.5 (a e b sono 1.0 e 2.0)
  ```

- **Contenitori.** Un array o un dict aperto passato a un parametro `array[int]` / `dict[int]` viene
  marcato con quel tipo (vedi `AGENTS.md`, "Typed containers").
- **Controllo del tipo.** È acceso solo con `--typecheck` / `-c` (`runtest` lo accende sempre). Un
  valore incompatibile è l'errore a runtime sulla riga della chiamata:

  ```
  p("x")       -- a: value x is not compatible with type int
  ```

  Senza `-c` il valore passa così com'è.

### 2.2 `nil` e i parametri obbligatori

In cpl2 non esiste un errore "parametro mancante": un parametro non passato vale il suo default
(sezione 3) o `nil`.

```
proc mostra(any x)
  ? x
end
mostra()          -- nil
```

Un parametro **obbligatorio** si dichiara con un tipo che rifiuta `nil`, `T!` (scritto anche `T
not`). Con `-c` chiamare senza quel parametro è un errore:

```
proc p(int! a)
end
p()               -- a: value nil is not compatible with type int!
```

### 2.3 I parametri sono variabili locali

Nel corpo un parametro si legge e si assegna come una variabile locale.
- **Valori semplici:** assegnare un parametro **non** cambia la variabile del chiamante.
- **Oggetti (array, dict, istanze):** il parametro riceve **lo stesso oggetto**, quindi modificarne il
  contenuto si vede anche fuori.

Per cambiare la variabile del chiamante si usa il riferimento (sezione 4).

### 2.4 Dopo i parametri

Dopo la parentesi chiusa possono venire, nell'ordine:

- `local` e `pure`, in qualunque ordine e ciascuno una volta: la funzione è raggiungibile solo come
  nome semplice (`docs/moduli in cpl2.md`, sezione 2.5) e/o è pura (`docs/contratti in cpl2.md`,
  sezione 5.1);
- `reads` e `modifies`, fra gli stessi modificatori: le variabili del modulo che la funzione legge e modifica
  (`docs/contratti in cpl2.md`, sezione 5.2);
- `generator`, solo per una func: consegna molti valori, uno alla volta, con `yield` (`docs/generatori in cpl2.md`);
- la freccia dei contratti `A >> B` (`docs/contratti in cpl2.md`, sezione 3.3).

```
func int doppio(int n) local pure >> n >= 0
  result := n * 2
end
```

```
proc cambia(int n, array[int] a)
  n := 99            -- solo locale
  a.Append(99)       -- l'array e' lo stesso del chiamante
end
var int x := 1
var array[int] v := [1]
cambia(x, v)
? x, " ", v          -- 1 [1,99]
```

### 2.5 Il corpo lontano dalla dichiarazione: `...`

Se la riga della firma finisce con `...`, il corpo è scritto più avanti nello stesso sorgente, dopo
`... func <nome>` o `... proc <nome>`:

```
func int doppio(int i) ...
func int! meta(int! n) n > 0 >> result < n ...

? doppio(4)            -- 8

... func doppio
  result := i + i
end

... func meta
  result := n div 2
end

? meta(9)              -- 4
```

- La testa del file diventa un indice: firme, modificatori e freccia dei contratti stanno nella
  dichiarazione, i dettagli più sotto. La forma con il corpo sul posto resta valida.
- Il comportamento è quello del corpo sul posto: la funzione si può chiamare subito dopo la
  dichiarazione, anche prima del punto in cui è scritto il corpo. Non c'è nessun costo a runtime.
- `...` viene per ultimo, dopo `local`, `pure`, `<f>` e la freccia. Il corpo comincia solo con il nome:
  la firma non si ripete. I `pre` e i `post` su più righe si scrivono nel corpo.
- I corpi stanno al livello del modulo, dopo la dichiarazione e in un ordine qualunque. Per i metodi il
  nome è `Classe.metodo` (`docs/classi in cpl2.md`, sezione 1.8).
- Sono errori di compilazione: `f has no body: '... func f' is missing`, `f already has a body`, `g is
  not declared with '...'`, `f is declared as a func` (ripresa come `proc`). Una funzione che non deve
  avere un corpo è `abstract`.
- Nella sessione interattiva una dichiarazione con `...` aspetta il suo corpo: le righe scritte nel
  frattempo fanno parte dello stesso pezzo.

---

## 3. Valori di default

```
proc saluta(str nome, int volte := 1, str! sep := ", ")
  var str r := ""
  for int i := 1 to volte
    r := r + nome + sep
  end
  ? r
end
saluta("Anna")            -- Anna,
saluta("Anna", 2)         -- Anna, Anna,
```

Regole:

- **Calcolato a ogni chiamata.** Il default è un'espressione qualunque, calcolata **a ogni chiamata**
  in cui il parametro non è passato. Non è un valore fissato alla dichiarazione:

  ```
  var int base := 10
  func int conta(int n := base * 2)
    result := n
  end
  ? conta()        -- 20
  base := 1
  ? conta()        -- 2
  ```

- **Cosa vede.** Il default vede i **parametri precedenti** e i nomi del modulo in cui la funzione è
  dichiarata:

  ```
  func int f(int a, int b := a * 10)
    result := b
  end
  ? f(2)           -- 20
  ```

- **Errori.** Un errore nel default è riportato sulla **riga del default**, nel modulo che dichiara la
  funzione.
- **`nil` esplicito.** Un **`nil` passato esplicitamente** resta `nil`: il default si usa solo quando il
  parametro non è passato.

  ```
  proc vedi(int v := 5)
    ? v
  end
  vedi()           -- 5
  vedi(nil)        -- nil
  ```

- **Posizione nella lista.** Parametri con e senza default si possono mescolare in qualunque ordine,
  ma un parametro senza default **dopo** uno con default si può saltare solo passando per nome.

---

## 4. Parametri per riferimento: `T@`

Un parametro `T@ x` è un **riferimento** alla variabile del chiamante: ogni lettura e ogni scrittura di
`x` nel corpo legge e scrive **subito** quella variabile. Non è una copia fatta all'ingresso e
restituita all'uscita.

```
proc divmod(int a, int b, int@ q, int@ r := 0)
  q := a div b
  r := a mod b
end
var int qq := 0
var int rr := 0
divmod(17, 5, @qq, @rr)
? qq, " ", rr        -- 3 2
```

### 4.1 Nella chiamata: `@nome`

L'argomento si scrive `@nome`, posizionale o per nome (`q := @qq`):

- `@` si usa **solo come argomento di una chiamata**: `var any r := @v` e `? @v` sono errori di
  sintassi;
- `nome` deve essere una **variabile**: un nome locale, un parametro (anche un altro riferimento, che
  si passa così com'è), un attributo nel metodo, un nome del modulo. Un built-in, una classe, un metodo
  o un modulo nativo sono `@nome: not a variable`;
- `@a[i]` e `@o.campo` non ci sono;
- una costante non si passa per riferimento: `'k' is a constant and cannot be passed by reference`.

### 4.2 Regole di abbinamento (sempre, anche senza `-c`)

| situazione | errore |
|---|---|
| un valore a un parametro `@` | `parameter 'x' is by reference: pass @name calling p` |
| `@v` a un parametro normale | `parameter 'x' is not by reference calling p` |
| tipi diversi | `parameter 'x' is int@, @f is float calling p` |

I tipi devono essere **uguali**, non solo compatibili. Un `int@` non accetta una variabile `float`, né
il contrario, perché il corpo scriverebbe nella variabile un valore del tipo sbagliato.

### 4.3 Parametro per riferimento facoltativo

Un parametro `@` **non passato** riceve una cella privata, con il suo default o `nil`. Il corpo la
scrive senza effetti fuori: è un **parametro di uscita facoltativo**.

```
divmod(17, 5, @qq)     -- r non interessa
? qq                   -- 3
```

Un parametro per riferimento non può essere la variabile di un `for` o di un `for each`, e una
funzione `pure` non può avere parametri per riferimento (`a pure func cannot have reference
parameters`).

---

## 5. Parametri variadici

### 5.1 `T a ...`: gli argomenti posizionali in più

```
proc somma(str titolo, int v ...)
  var int t := 0
  for each int x in v
    t := t + x
  end
  ? titolo, t, " ", v
end
somma("totale ", 1, 2, 3)    -- totale 6 [1,2,3]
somma("vuoto ")              -- vuoto 0 []
```

`v` raccoglie, nell'ordine della chiamata, gli argomenti posizionali oltre ai parametri normali, in un
array **marcato** `array[int]`. Non è mai `nil`: se non c'è niente da raccogliere vale `[]`.

### 5.2 `T o*`: gli argomenti per nome in più

```
proc opzioni(int a, any o*)
  ? a, " ", o.Keys()
end
opzioni(1, colore := "rosso", peso := 3)   -- 1 [colore,peso]
opzioni(1)                                 -- 1 []
```

`o` raccoglie gli argomenti per nome che non corrispondono a un parametro normale, in un dict marcato
`dict[any]` con la chiave uguale al nome. Non è mai `nil`: se non c'è niente da raccogliere vale `{}`.

### 5.3 Regole

- Gli elementi raccolti seguono le regole dei contenitori marcati: promozione sempre, controllo del
  tipo con `-c`.
- Con `...` gli argomenti posizionali in più non sono più `too many parameters`; con `*` un nome
  sconosciuto non è più un errore.
- Un variadico **non si passa per nome**: `p(a := 1)` → `parameter 'a' is variadic calling p`.
- Un variadico **non ha default**: `int a ... := 1` è un errore di sintassi.

Ordine dei parametri, controllato dal compilatore:

| regola | errore di compilazione |
|---|---|
| al massimo un `...` | `only one '...' parameter is allowed` |
| niente di normale dopo `...` | `parameter 'b' follows the variadic parameter 'a'` |
| niente dopo `*`, nemmeno un `...` | `parameter 'b' follows the named variadic parameter 'd'` |

Forma completa: `proc p(int a, int b := 1, int resto ..., any opzioni*)`.

---

## 6. Passare gli argomenti

### 6.1 Posizionali

`p(1, 2)`: gli argomenti riempiono i parametri **nell'ordine**, dal primo. Quelli non passati prendono
il default o `nil`. Troppi argomenti (senza un `...`) sono l'errore `too many parameters calling ...`.

### 6.2 Per nome

`nome := valore` assegna l'argomento al parametro con quel nome, in qualunque ordine:

```
saluta("Anna", sep := "-", volte := 3)     -- Anna-Anna-Anna-
```

Il nome di un parametro fa quindi parte della sua interfaccia: rinominarlo rompe le chiamate per nome.

### 6.3 Misti

Posizionali e per nome si mescolano liberamente. Gli argomenti **senza nome** riempiono i parametri
**dal primo, in ordine, saltando quelli già passati per nome**, anche quando compaiono dopo un
argomento con nome:

```
saluta(volte := 2, "Bea")     -- Bea, Bea,   ("Bea" va a nome, il primo libero)

proc p(int a, int b)
  ? a, " ", b
end
p(b := 1, 2)                  -- 2 1
```

### 6.4 Errori di abbinamento

| situazione | errore |
|---|---|
| troppi argomenti posizionali | `too many parameters calling ...` |
| lo stesso parametro due volte | `parameter 'a' passed twice calling p` |
| un nome che non è un parametro (senza `*`) | `parameter 'c' not found calling p` |
| un variadico passato per nome | `parameter 'a' is variadic calling p` |
| argomenti a una classe senza `Init` | `class m.C: without Init the constructor takes no parameters` |

Sono errori a runtime, riportati sulla riga della chiamata.

---

## 7. Ribaltamento (spread): `x!`

Un argomento seguito da `!` si **espande**:

- un **array** o una **tupla** diventa i suoi elementi, come argomenti posizionali;
- un **dict** diventa un argomento per nome `chiave := valore` per ogni coppia.

```
var array[any] args := [1, 2]
? media(args!)                   -- 1.5   (come media(1, 2))

var dict[any] nominati := {"b": 10, "a": 2}
? media(nominati!)               -- 6.0   (come media(a := 2, b := 10))

saluta("Dino", [2]!, sep := "/") -- Dino/Dino/
```

- Si può usare su qualunque espressione, più volte nella stessa chiamata, insieme ad argomenti normali,
  per nome e `@v`.
- Dopo l'espansione valgono tutte le regole e i messaggi della chiamata scritta a mano: `p([1,2]!)` su
  `p(int a)` dà `too many parameters calling ...`.
- Un valore che non è un array, una tupla o un dict (`nil` compreso) è l'errore `spread: 3 is not an
  array, a tuple or a dict`.
- Non si usa nei costruttori tipati: `array[int](a!)` è un errore di sintassi.

---

## 8. Funzioni come parametri: le firme

Una `func` o una `proc` è un valore, e il tipo di un parametro può essere una **firma**:

| firma | significato |
|---|---|
| `(int, str)` | una `proc` con due parametri |
| `(str: int)` | una `func` che riceve un `int` e ritorna una `str`: il tipo del risultato va **prima** di `:` |
| `(int: int n)` | una `func` da `int` a `int` il cui parametro si deve chiamare `n` |
| `(int:)` | una `func` senza parametri che ritorna `int` |

```
func int doppio(int n)
  result := n * 2
end
func int applica((int: int) f, int v)
  result := f(v)
end
? applica(doppio, 21)            -- 42

var (int: int n) g := doppio
? g(4)                           -- 8
```

Compatibilità (con `-c` e per `is`):

- **Ruolo:** una `func` va bene dove si aspetta una `proc`, il contrario no.
- **Numero di parametri:** la funzione passata deve avere almeno i parametri della firma; quelli in più
  devono avere un default.
- **Tipi:** i parametri sono controvarianti, il risultato covariante.
- **Nomi:** se la firma dà un nome, il parametro in quella posizione si deve chiamare così.
- **Riferimenti:** un parametro `@` combacia solo con un `@` dello stesso tipo, e conta come se avesse un
  default.

Una funzione si stampa con la sua firma, senza i default:

```
? media      -- <func float m.media(float a, float b) -- pcode>
? saluta     -- <proc m.saluta(str nome, int volte, str! sep) -- pcode>
```

`...`, `*` e `@` non si possono ancora scrivere in una firma.

---

## 9. Metodi, costruttori, `inherited`, built-in

- **Metodi:** le stesse regole. `c.metti(nota := "x", k := 9)` funziona come per una funzione.
- **Costruttore:** `C(args)` passa gli argomenti a `Init`, con le stesse regole. Default, nomi e `!`
  sono ammessi: `C(k := 3)`.
- **`inherited(args)` e `Base.m(args)`:** come una chiamata di metodo normale.
- **Built-in** (`At`, i metodi di `str`, `array`, ...): posizionali, per nome e default allo stesso
  modo, ad esempio `At("a", "banana", occurrence := 2)` → `3`. Le differenze sono due:
  - il controllo del tipo dei loro parametri è **sempre acceso**, anche senza `-c`, perché il codice
    C++ ha bisogno del tipo giusto. Un parametro obbligatorio è `T!`: `At("a")` → `At: source: value
    nil is not compatible with type str!`;
  - non accettano `@v` né variadici.

---

## 10. Contratti sui parametri

All'inizio del corpo, `pre` controlla i parametri all'ingresso e `post` può confrontarli con il loro
valore all'ingresso, `old.x`:

```
proc pre_esempio(int! n)
  pre n >= 0 : "n negativo"
  ? n
end
```

`old.x` salva il **valore**, non una copia del contenuto: per un array modificato sul posto, `old.a` e
`a` sono lo stesso oggetto. `verify` usa i `pre` come ipotesi sui parametri e li controlla nel punto di
chiamata (`pre of f`).

---

## 11. Cosa non c'è ancora

- `@a[i]`, `@o.campo`, riferimenti nelle firme (`(int@)`). Fra i built-in ha parametri per riferimento solo
  `QueryHeader` di `File`.
- `...` e `*` nelle firme, e il sottotipo fra funzioni variadiche.
- Parametri `const`.
- `pure` nelle firme scritte (`(int: int)` non dice se la funzione è pura).
- Lo spread nei costruttori tipati (`array[int](a!)`).
- La stampa dei default nella firma di una funzione pcode (i built-in invece li stampano:
  `<func int builtin.At(str! find, str! source, int! occurrence:=1) -- built-in>`).
