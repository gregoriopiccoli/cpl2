# `verify`: il verificatore di cpl2

`verify` prova a dimostrare, **senza eseguire niente**, che un programma cpl2 non si fermerà su un
contratto falso o su un errore a runtime. Quando non ci riesce, cerca un **controesempio**: valori
degli ingressi che portano all'errore. Il comando è `cpl2-verify`; `verify`, in queste pagine, è lo strumento.

Questo manuale descrive:

- come si lancia e come si legge il risultato;
- gli obblighi che controlla;
- come ragiona: unità, percorsi, cicli, chiamate;
- come scrivere il codice perché `verify` dimostri di più;
- i limiti attuali.

I contratti in sé (`pre`, `post`, `assert`, `assume`, `old`, `begin`, quantificatori) sono descritti in
`docs/contratti in cpl2.md`. Ogni esempio è stato eseguito con `z3` 4.13.3: gli output sono quelli
reali. Il modulo degli esempi si chiama `m`.

---

## 1. Uso

```sh
./cpl2-comp prog.cpl
./cpl2-verify prog.pcd               # il .pcd si puo' omettere: ./cpl2-verify prog
./cpl2-verify --all prog             # elenca anche gli obblighi dimostrati
./cpl2-verify --solver /path/z3 prog
./cpl2-verify --path ../comuni prog  # cerca anche li' i moduli importati (-p, ripetibile)
./cpl2-verify --no-overflow prog     # non controlla gli overflow degli interi
./cpl2-verify --types prog           # solo i tipi dedotti delle variabili dichiarate con ? o any
./cpl2-verify --effects prog         # solo le variabili del modulo che ogni funzione legge e modifica
```

- **Ingresso:** il `.pcd` compilato, non il sorgente. `verify` non scrive file. Legge anche i
  `.pcd` dei moduli che il programma importa (e quelli che importano loro), trovati come li trova
  l'interprete: il nome puntato diventa un percorso relativo alla directory del `.pcd` che fa
  l'`import` (`a.b` -> `a/b.pcd`), poi le cartelle di `--path` e `lib` accanto a `verify`
  (`docs/moduli in cpl2.md` 7.1); i moduli nativi `math`, `time`, `file`, `param`, `socket`, `ipc`, `zip`, `os`, `term` non si cercano. I moduli
  letti non si verificano: servono per le chiamate e i nomi del programma (sezione 5.4). Un `.pcd` più
  vecchio del suo `.cpl` si usa com'è, con una nota su stderr: `verify: note: ./q.pcd is older than
  ./q.cpl` (ricompilarlo, o usare `--jit` nell'interprete).
- **Risolutore:** `z3` dal `PATH`, oppure quello dato con `--solver`: va bene ogni risolutore SMT che
  legga SMT-LIB2 e accetti `-T:10` (10 secondi per domanda).
- **`--types`:** non verifica niente; per ogni variabile dichiarata con `?` o `any` stampa il tipo del suo valore, `m:5: type of x: int`, o `unknown`.
  `type of x: mismatch` è una scrittura che non può riuscire con nessun valore. La usa `elaborate` (`docs/elaborazione in cpl2.md` 3.2). Uscita 0.
- **`--effects`:** non verifica niente; per ogni func, proc e metodo stampa le liste da scrivere in `reads` e `modifies`
  (`docs/contratti in cpl2.md` 5.2): `m:4: modifies of leggi: letti`, `nil` se non c'è niente, `not known: line 12: a call that verify does not
  follow; at least a, b` se una parte del codice non si sa seguire. Uscita 0.
- **`--no-overflow`:** gli obblighi `overflow` non si elencano e non si contano nel riassunto; tutti gli
  altri restano. Il percorso suppone comunque che l'operazione non trabocchi, come dopo ogni controllo
  implicito, quindi un `proved` vale "se non ci sono overflow": è un'ipotesi data da chi usa
  l'opzione, non dimostrata. L'interprete continua a fermarsi con `integer overflow`. Serve quando un
  overflow non si può escludere con un contratto: in `fib` la somma `fib(n-1) + fib(n-2)` è `overflow
  not proved`, perché di una chiamata `verify` sa solo che il risultato è un `int!`, e il limite del
  risultato cresce in modo esponenziale (con `fib(0) = fib(1) = 1`, `fib(92)` trabocca davvero).
- **Uscita:** su stdout, in ordine di riga, una riga per ogni obbligo `refuted` o `not proved` (con
  `--all` anche i `proved`), seguita dall'eventuale controesempio; l'ultima riga è il riassunto.

  ```
  <modulo>:<riga>: <obbligo> <esito>
    counterexample: a = 0, b = nil
  verify: <p> proved, <r> refuted, <n> not proved
  ```

  Un obbligo confutato che si decide senza risolutore (`class C`, `arguments of f`, `implementation
  of f`, `constraint T of f` e `type arguments of f` di un'istanziazione scritta) è seguito da
  `error: <messaggio>`, il messaggio dell'interprete, invece che dal controesempio (sezione 3).

- **Codice di uscita:** `1` se qualche obbligo è `refuted`, altrimenti `0`. `2` per gli errori di
  `verify` stesso, scritti su stderr:

  | errore | quando |
  |---|---|
  | `verify: cannot open p-code file: x.pcd` | il file non c'è |
  | `verify: x is not cpl2 p-code` | non è p-code cpl2 |
  | `verify: x has errors` | la compilazione era fallita: il compilatore scrive il `.pcd` anche con errori, ma `verify` (come l'interprete) lo rifiuta |
  | `verify: solver not found: z3` | il risolutore non c'è |
  | `verify: solver error: ...` | il risolutore ha risposto con un errore |
  | `unknown option: -x` (e l'uso) | un'opzione sconosciuta |

---

## 2. Un primo esempio

```
func int somma(int a, int b)
  result := a + b
end

func int! somma2(int! a, int! b)
  pre -1000 <= a <= 1000 and -1000 <= b <= 1000
  result := a + b
end
```

```
$ ./cpl2-verify m
m:2: operand refuted
  counterexample: a = nil, b = nil
m:2: overflow refuted
  counterexample: a = -9223372036854775808, b = -1
verify: 4 proved, 2 refuted, 0 not proved
```

`somma` ha due errori possibili: un parametro `int` ammette `nil`, e `0 + nil` è un errore
(`operand`); due interi grandi traboccano (`overflow`). `somma2` invece è dimostrata: `int!` esclude
`nil` e il `pre` limita i valori.

Un controesempio si può **rieseguire** con l'interprete, e deve fallire con l'errore dell'obbligo:

```
? somma(0, nil)                          -- m:2: the right operand of + is nil
? somma(-9223372036854775808, -1)        -- m:2: integer overflow
```

---

## 3. Gli obblighi

Un **obbligo** è una condizione che deve valere in un punto del programma. `verify` ne crea uno per
ogni contratto scritto e per ogni controllo che l'interprete fa a runtime:

| obbligo | da dove viene | errore a runtime evitato |
|---|---|---|
| `assert` | ogni `assert` | `assert failed` |
| `invariant` | ogni invariante di ciclo, all'ingresso del ciclo e alla fine di ogni giro (sezione 5.3) | `invariant failed` |
| `invariant of C` | gli invarianti della classe `C` (propri ed ereditati): alla fine di ogni metodo non `local` e di `Init`, dopo la costruzione di una classe senza un `Init` suo, dopo una scrittura `o.x := v` da fuori (sezione 5.5) | `m: the invariant of line 3 of m.C is false` |
| `post` | ogni `post`, nella sua funzione o nel suo blocco | `post failed` |
| `pre` | il `pre` di un blocco `begin` | `pre failed` |
| `pre of f` | il `pre` di `f`, **in ogni punto in cui `f` è chiamata** (sezione 5.4); per un built-in, le condizioni sul valore degli argomenti che controlla (sezione 5.4) | `pre failed`; `Chr: invalid code: -1` |
| `overflow` | `+ - *`, meno unario, `/`, `div`, il passo del `for` | `integer overflow` |
| `division by zero` | `/ div mod` | `integer division by zero` |
| `operand` | `nil` o un bool in un'aritmetica o in `< <= > >=`; una condizione di `if`, `while`, `not`, `and`, `or` che non è un bool; `=`/`<>` fra valori incompatibili (`1 = "1"`) | `the left operand of + is nil`, `the condition is not a bool`, ... |
| `type of x` | una scrittura in `x` (sezione 3.1) | `x: value ... is not compatible with type ...` (con `-c`) |
| `type of result` alla fine | la fine di una func il cui risultato esclude `nil` (`int!`, `C!`, ...) o è un tipo che può smettere di valere (uno stato, un tipo `with`, un contenitore): `result` è ancora di quel tipo (sezione 3.1) | `result: value nil is not compatible with type int!` (con `-c`) |
| `use of x` | la lettura di una variabile, di un riferimento o di un attributo `T!` che forse non ha ancora un valore; anche `p(@x)`, se `p` lo legge prima di scriverlo (sezione 5.1) | `x: used before being assigned` (con `-c`) |
| `value of C.x` | la fine di `Init`, o la costruzione di una classe senza un `Init` suo: l'attributo `T!` `x` ha un valore (non se è dentro un `with` di classe) | `C: attribute x has no value` (con `-c`) |
| `name x` | un nome letto o scritto che né il modulo né la funzione dichiarano (in un metodo, né la classe: sezione 3.3); anche `@x` | `x name not found`, `@x: not a variable` |
| `member x of C` | `o.x`, `o.x := v`, `C.x` con `C` una classe del modulo: `x` è un membro, non `local`, non costante se scritto (sezione 3.3) | `name 'x' not found in istance of class m.C`, `x is local to class m.C`, `class m.C: x is read-only`, `x: a constant cannot be assigned` |
| `argument p of f` | ogni argomento di una chiamata a un built-in (sezione 5.4) | `At: find: value 1 is not compatible with type str!` (sempre, anche senza `-c`) |
| `arguments of f` | l'abbinamento degli argomenti ai parametri di una chiamata risolta o di un built-in: un nome che non c'è, un parametro passato due volte, troppi argomenti, una referenza `@v` mancante, di troppo o di tipo diverso, un variadico passato per nome (sezione 5.4); deciso senza risolutore, un `refuted` stampa `error:` | `too many parameters calling At`, `parameter 'c' not found calling p`, `parameter 'v' is int@, @ff is float calling r` (sempre, anche senza `-c`) |
| `implementation of f` | la chiamata risolta di una func o proc astratta: per nome, attraverso una variabile che la contiene, come metodo di un'istanza esatta, da un altro modulo (sezione 5.4); deciso senza risolutore, un `refuted` stampa `error:` | `abstract function called` (sulla riga della dichiarazione dell'astratta) |
| `default of x` | `var default T x` con un tipo che certamente non ha un valore vuoto (`refuted`, senza risolutore, con `error:`) o che non si conosce, come `T` di una classe generica (`not proved`); se il tipo ha un valore vuoto non si elenca niente, e `x` vale quel valore | `x: type m.punto has no default value` |
| `class C` | la dichiarazione di ogni classe `C` del modulo (sezione 3.2) | `class m.C: name 'x' is blocked by class m.B ...`, `attribute 'x' already defined in base class m.A`, ... (anche senza `-c`) |
| `for i` | l'inizio di ogni `for` (e di un `all`/`exists` su un intervallo): inizio, fine e passo interi, passo positivo con `to` e negativo con `downto`; la fine di ogni giro: `i` è ancora un intero (sezione 5.3) | `i: the for step with to must be positive`, `i: for start, end and step must be int`, `i: the for variable must be int` |
| `for each` | l'inizio di ogni `for each`, comprensione o quantificatore su una collezione: è un array, un dict, una tupla, un enum, un file aperto in lettura o un'istanza di una classe `<Iterable[...]>`; con la chiave, solo array e dict; nel parallelo, stessa lunghezza (sezione 5.3) | `for each on a non-iterable value: 5`, `k: tuples have no key`, `parallel for each on collections of different lengths` |
| `index` | `a[i]`, `a[i] := v` su un array o una tupla: `i` intero, `0 <= i < a.Len`; un indice su una stringa, un intero, una data (sezione 5.5) | `array: index 5 out of range`, `slicing an array with a non integer index`, `slice not implemented` |
| `key` | `d[k]` in lettura su un dict: la chiave c'è (sezione 5.5) | `b: key not found in dict` |
| `type of element` | `a[i] := v`, `d[k] := v`, `a.Append(v)`, `a.Insert(i, v)` e gli argomenti di un costruttore tipizzato (`array[int](1, 2)`) su un array o un dict marcato, e `c.Send(v)` su un canale: `v` entra nel tipo degli elementi (sezione 5.5) | `array[int]: value x is not compatible with type int` (con `-c`) |
| `modifiable` | una scrittura in un array o un dict (`a[i] :=`, `d[k] :=`, `Append`, `Insert`, `Remove`, `Sort`, `Clear`) o in un attributo con il punto (`o.x := v`): il valore non è congelato da un `const` (sezione 5.5) | `Append: the value is constant and cannot be modified`, `x: the instance is constant and cannot be modified` |
| `state of C.m` | la chiamata di un metodo `m` dichiarato dentro uno stato di `C` (`with`): l'istanza è nello stato (sezione 5.4) | `m: the instance is not in state m.C.Nome` |
| `state for x` | la scrittura di un attributo `x` dichiarato dentro uno stato (sezione 5.4) | `x: the instance is not in state m.C.Nome` |
| `state f.X` | ogni nome di un'istruzione `state f.X, g.Y`: l'oggetto è in quello stato (`docs/stati nelle classi.md` 8) | `state: f is not in state m.C.X`, `state: f is nil`, `state: class m.C has no state X` |
| `switch state covers every state` | uno `switch state` senza `else`: qualche `case` vale sempre. Mai `refuted`: è un avviso | nessuno: senza un ramo non si fa niente |
| `pre of File.Read` e degli altri metodi di `File` | il file è aperto nel modo giusto; per `Open`, che è chiuso e che il modo è `"r"`, `"w"` o `"a"` (sezione 5.4) | `Read: the file is not open for reading`, `Open: the file is already open` |
| `pre of instance.LoadAttr`, `StoreAttr`, `AttrType` | l'attributo si può raggiungere; con un nome che `verify` non conosce è sempre `not proved` (sezione 5.4) | `name 'q' not found in istance of class m.C`, `m is not an attribute of m.C` |
| `pre of Socket.Send` e degli altri metodi di `Socket` | il socket è nello stato giusto, la porta è valida (sezione 5.4) | `Send: the socket is not connected`, `Bind: invalid port: 70000` |
| `pre of Zip.Extract` e degli altri metodi di `Zip` | l'archivio è aperto nel modo giusto, il livello di compressione è valido (sezione 5.4) | `Extract: the archive is not open for reading` |
| `type of yield` | ogni `yield` nel corpo di un generatore: il valore entra nel tipo degli elementi (`docs/generatori in cpl2.md` 8) | `yield: value x is not compatible with type int` (con `-c`) |
| `pre of generator.Next` | ogni `g.Next()`: il generatore ha un altro elemento | `Next: the generator is finished` |
| `start of f` | ogni `start f(...)`: `f` si può lanciare, e le variabili di modulo che usa, anche attraverso le chiamate, sono `shared` (`docs/thread in cpl2.md` 13) | `'n' is not shared: a thread cannot use it` |
| `type of max` | `start max n f(...)`: `n` è un `int` non `nil`. `start of f` dice anche se `f` è un generatore o se si è nel corpo di un `own` (non quando l'`own` è aperto in chi ha chiamato) | `start: max: value nil is not compatible with type int!` |
| `type of pool`, `pre of start pool` | `start pool n f(...)`: `n` è un `int` non `nil`, e almeno 1 | `start: pool: the number of places must be at least 1` |
| `pre of thread.Result` | ogni `t.Result()`: il thread esegue una func, non una proc | `Result: the thread runs a proc, it has no result` |
| `pre of JoinAny` | l'array di thread non è vuoto | `JoinAny: the array is empty` |
| `capacity of channel` | ogni `channel[T](n)`: `n` è almeno 1 (`docs/thread in cpl2.md` 13) | `channel[int]: the capacity must be at least 1` |
| `import q` | ogni modulo di un `import` o di un `from` (non i nativi): il suo `.pcd` c'è e non ha errori (sezione 5.4). Se manca solo il `.pcd` ma c'è il `.cpl` è `not proved`: l'interprete con `--jit` lo compilerebbe | `import failed: q` |
| `name x of q` | `q.x` letto o scritto, e `from q import x`: il modulo letto `q` dichiara `x`, che non è `local`; in scrittura è una variabile, non una costante né un nome dichiarato da `func`, `class`, `type`, `enum`, `import` (sezione 5.4) | `name 'x' not found in module q`, `from q: name 'x' not found`, `x is local to module q`, `x: a constant cannot be assigned` |
| `constraint T of f` | un'istanziazione di una func, proc o classe generica del modulo: scritta (`f[int]`, `pila[int]`), deciso senza risolutore, un `refuted` stampa `error:`; o una chiamata senza argomenti di tipo (`f(x)`), sul tipo che l'interprete dedurrebbe dall'argomento (sezione 5.4) | `proc m.q: dict[any] does not satisfy the constraint array[any] of T` |
| `call of C.m` | la chiamata `o.m(...)` con `o` di una classe `not liskov` che può essere di una derivata: una delle versioni di `m` che `verify` conosce non accetta gli argomenti, o dà un risultato di un altro tipo. Mai `refuted`; si elenca solo se non è dimostrato, con la riga `reason:` (sezione 5.4) | `c: value ... is not compatible with type <class m.Erba>` (con `-c`), `too many parameters calling Mangia` |
| `post of C.m` | un metodo che ridefinisce `C.m`, a fine corpo: vale ogni `post` di `C.m`, se all'ingresso valevano i suoi `pre` (sezione 5.4) | `m.D.p does not keep the post of m.C.p` |
| `pre wider than C.m` | ogni `pre` di un metodo che ridefinisce `C.m`: dove valgono i `pre` di `C.m` vale anche questo | `pre failed` |
| `call of C` | la chiamata `i(...)` di un'istanza costruita qui la cui classe non ha `Call`; deciso senza risolutore | `class m.C: Call not defined` |
| `type arguments of f` | un'istanziazione scritta con un numero sbagliato di argomenti di tipo, o con un argomento che non è un tipo; deciso senza risolutore, solo quando è certamente un errore | `class m.pila takes 1 type arguments, got 2`, `proc m.q: 5 is not a type` |
| `infer n of p` | una chiamata inferita di una generica con parametri valore: i valori dedotti dagli argomenti devono coincidere | `cannot infer n of proc m.p: 10 and 20` |
| `reads of f`, `modifies of f` | le clausole della firma di `f`: contengono tutte le variabili del modulo che `f`, e chi `f` chiama, può leggere o modificare; deciso senza risolutore, un `refuted` stampa `error:` e un `not proved` `reason:` (`docs/contratti in cpl2.md` 5.2) | nessuno: a runtime non si controllano |
| `modifies of T.e` | ogni osservatore dell'evento `e`: non cambia, di chi emette, quello che il `modifies` dell'evento non nomina (sezione 5.4); deciso senza risolutore, un `refuted` stampa `error:` | nessuno: chi emette ci conta |
| `pre of T.e at the end` | la fine di un osservatore di `e`: il `pre` dell'evento vale ancora, per il prossimo | `pre failed` |
| `pre of P.a when observing T.e` | un `pre` scritto nell'osservatore `a`: segue da quello dell'evento. Mai `refuted` | `pre failed` |
| `emission of T.e` | la chiamata di un evento: il codice gira sulla stessa istanza, o nel modulo che lo dichiara | `event e can be emitted only by m.T` |
| `observer of v.e` | una proc del modulo con `observer v.e`: la variabile ha una classe con quell'evento, e la firma lo accetta | `module m: a cannot observe v.e: ...` |
| `get_x changes nothing visible`, `set_x changes no module variable` | un accessore al posto di un attributo inoltrato da un delegato (sezione 5.5); mai `refuted` |

Le domande `=? "frase"` non sono obblighi: `verify` elenca quelle aperte, scadute, `ko` e `ask` (con `--all` anche
le `ok`) e ne stampa il riepilogo prima del suo, senza cambiare i conti né il codice d'uscita
(`docs/elaborazione in cpl2.md` 6).

Gli obblighi ovvi (sempre veri per costruzione) non si elencano, tranne quelli scritti: `assert`,
`post`, `pre of f`, `invariant`, `import q` e `constraint T of f` compaiono sempre con `--all`.

### 3.1 `type of x`

Si controlla ogni scrittura (`var x := ...`, `x := ...`, `result := ...`, gli argomenti di una
chiamata risolta) in una variabile dichiarata con uno di questi tipi, con o senza `!`:

- `int`, `bool`, `str`, `float`, `date`, `datetime`, `clocktime`;
- una classe del modulo;
- una funzione astratta del modulo (il tipo nominale di `docs/leggi in cpl2.md` 4.1): ci stanno
  l'astratta stessa e le func/proc del modulo che la dichiarano con `<f>`, anche attraverso un'altra
  astratta; un valore di cui non si sa da dove viene (un parametro `any`) dà `not proved`;
- `array[...]`, `dict[...]`, `tuple[...]`, anche annidati;
- un'istanziazione di una classe generica del modulo (`vector[int, 10]`);
- un enum del modulo: ci stanno i suoi valori (`colore.rosso`);
- un'unione di questi tipi (`int|str`, `colore|int`, `interi|str`): un valore va bene se va bene per
  una delle alternative;
- un alias del modulo (`type array[int] interi`) di uno di questi tipi: vale il tipo che nomina.

Le regole sono quelle dell'interprete con `-c`: `nil` va bene senza `!`, un `int` va in un `float`
(la promozione), un'istanza va in una sua base. Un letterale contenitore appena scritto si controlla
elemento per elemento; un contenitore letto da una variabile si giudica dal tipo dichiarato di quella
variabile (`array[int]` dentro `array[float]` **non** è dimostrato: a runtime fallisce davvero).

```
class Forma
end
class Cerchio(Forma)
end
class Testo
end
proc p(Forma f, Cerchio c)
  var Forma g := c            -- dimostrato: un Cerchio e' una Forma
  var Cerchio h := f          -- non dimostrato: f puo' essere una Forma qualunque
end
var Forma t := Testo()
var str s := 3
var array[int] a := [1, "x"]
```

```
m:9: type of h not proved
  found Forma, expected Cerchio
  possible counterexample: f = <other value>, c = nil
m:11: type of t refuted
  found Testo, expected Forma
m:12: type of s refuted
  found int, expected str
m:13: type of a refuted
  found array[int|str], expected array[int]
verify: 4 proved, 3 refuted, 1 not proved
```

**La fine di una func.** Con `-c` una func che finisce con `result` mai assegnato si ferma se il tipo
del risultato esclude `nil`; `verify` dà lo stesso obbligo sulla riga dell'`end` (non per un `T!` con
`T` parametro di tipo, che resta all'interprete):

```
func int! g(bool! b)
  if b
    result := 1
  end
end
```

```
m:5: type of result refuted
  found nil, expected int!
  counterexample: b = false
```

**Unioni, alias ed enum.** Le regole sono quelle dell'interprete: in un'unione `nil` va bene se va
bene per un'alternativa, un `int` in `float|str` diventa un float, e `numstr!` (un alias di
un'unione con `!`) esclude `nil`. Un'unione si scrive con un alias quando le serve il `!`: `(int|str)!`
è il tipo di una proc con un parametro `int|str`.

```
type array[int] interi
type int|str numstr
enum colore rosso, verde
proc p(float! x, int i, int! n, str! s)
  var int|str u := x
  var numstr! w := i
  var float|str f := n
  var interi a := s
  var colore c := n
  var colore! d := colore.verde
  assert (f is float)
end
```

```
$ ./cpl2-verify --all m
m:5: type of u refuted
  found float, expected int|str
  counterexample: x = <other value>, i = nil, n = 0, s = <other value>
m:6: type of w refuted
  found nil, expected (int|str)!
  counterexample: x = <other value>, i = nil, n = 0, s = <other value>
m:8: type of a refuted
  found str, expected array[int]
  counterexample: x = <other value>, i = 0, n = 0, s = <other value>
m:9: type of c refuted
  found int, expected colore
  counterexample: x = <other value>, i = 0, n = 0, s = <other value>
m:11: assert proved
verify: 1 proved, 4 refuted, 0 not proved
```

Le righe 7 e 10 non danno obblighi: valgono per costruzione. Un contenitore marcato scritto in
un'unione (`array[str]` in `interi|str`) dà `not proved`, come in un tipo contenitore diverso.

Le classi, gli enum e gli alias di un modulo letto (`q.punto`, `q.colore`, `q.intero`) sono tipi
come quelli del modulo, anche nei parametri (`proc p(q.punto x)`): `q.quadro` deriva da `q.punto` se
lo dice `q`; fra una classe di `q` e una del modulo non si sa (se ne parla nella sezione 5.4).

Anche l'enum di una classe è un tipo (`sesso` nel corpo della classe e nei suoi metodi, `Persona.sesso`
fuori, `q.Persona.sesso` da un altro modulo). Una classe derivata eredita lo stesso enum
(`Studente.sesso` è `Persona.sesso`), e due enum con lo stesso nome in posti diversi sono tipi diversi:

```
class Persona
  enum sesso maschio, femmina
  var sesso genere
  proc cambia(sesso s, int! n)
    genere := s
    genere := n
  end
end
```

```
$ ./cpl2-verify --all m
m:5: type of genere proved
m:6: type of genere refuted
  found int, expected Persona.sesso
  counterexample: s = nil, n = 0
m:8: class Persona proved
verify: 2 proved, 1 refuted, 0 not proved
```

L'enum di una classe generica resta sconosciuto: ogni istanziazione ha il suo.

Un **tipo `with`** del modulo (`type int! with this > 0 pos`, o scritto direttamente nel tipo di un
parametro, di una variabile, del risultato) è la sua base più il predicato (change with-verify): una
scrittura controlla la base e poi il predicato, valutato con `this` uguale al valore come fa
l'interprete; un errore nel predicato (`nil > 0` con una base che ammette `nil`) fa fallire il
controllo. Un parametro `pos` vale base e predicato all'ingresso; una variabile del modulo `pos` letta
in una funzione e il risultato `pos` di una chiamata risolta li valgono quando il predicato non legge
variabili del modulo e non chiama niente. `is` e `switch type` usano la stessa regola. Esempi e
dettagli in `docs/tipi con with.md`, sezione 7. Restano non controllati: un `with` dentro un'unione o un
contenitore, gli attributi di tipo `with`, i tipi `with` di altri moduli e i
tipi dei moduli non letti; una scrittura lì dà un valore sconosciuto e conta come una chiamata. Gli
stati `C.Nome` di una classe del modulo si controllano (sezione 5.4).

### 3.2 `class C`

L'interprete controlla una classe quando ne esegue la dichiarazione (all'`end` della classe), sempre,
anche senza `-c`, e si ferma al primo errore. `verify` ripete gli stessi controlli leggendo il p-code,
senza il risolutore, e dà per ogni classe del modulo l'obbligo `class C` sulla riga dell'errore
dell'interprete:

- **nomi bloccati:** un membro, proprio o ereditato, con il nome di una variabile del modulo che un
  metodo di una base usa (la "cattura": sezione 1.4 del manuale delle classi);
- **ereditarietà:** un attributo già definito in una base, un metodo ridefinito come attributo, un
  attributo o un metodo ereditato da due basi diverse;
- **ridefinizioni:** non `pure` di un metodo `pure`, dentro un `with` di classe, generica da una parte
  sola, con un altro numero di parametri di tipo o altri parametri valore;
- **metodi speciali:** la forma di `Init`, `Slice`, `Storeslice`, `Multislice`, `Multistoreslice`,
  `Eq`, `Clone`, `Print`, `Done`, `Call`;
- **accessori:** la forma di `get_x`/`set_x`, `x` sia membro sia accessore, tipi diversi;
- **conformità:** `class C <I>` senza un membro esposto di `I`, o che lo rende `local`;
- **firme e `redef`:** una ridefinizione che non tiene la firma, un `redef` non ammesso, lo stesso attributo con due tipi da due
  basi (`docs/classi in cpl2.md` 2.4 e 2.5). Con un tipo che `verify` non modella (una signature, un `with` di un altro modulo)
  l'obbligo è `not proved`.

```
var int kkk := 1000000

class beta
  func int addkkk(int! a)
    result := a + kkk
  end
end

class cattura(beta)
  var int kkk
end

class forma
  proc Disegna()
  end
end

class cerchio <forma>
  var int r
end
```

```
$ ./cpl2-verify --all es
...
es:7: class beta proved
es:11: class cattura refuted
  error: class es.cattura: name 'kkk' is blocked by class es.beta (module name used in its methods)
es:16: class forma proved
es:20: class cerchio refuted
  error: class es.cerchio does not implement es.forma.Disegna
verify: 2 proved, 2 refuted, 3 not proved
```

L'interprete si ferma a `cattura` (`es:11: class es.cattura: name 'kkk' is blocked by class es.beta
(module name used in its methods)`); `verify` va avanti e trova anche `cerchio`, come per gli altri
errori certi. Una base scritta `q.A`, con `q` un modulo letto (sezione 5.4), si controlla come una del
modulo, con la tabella di `q` e i messaggi dell'interprete (`attribute 'n' already defined in base class
q.punto`). Una classe con una base o un'interfaccia che `verify` non conosce (di un modulo non letto,
un'interfaccia di un altro modulo, una classe presa con `from`, un'istanziazione generica) è `not proved`, a meno che un errore non dipenda
solo dalle parti note; allora il messaggio è quello del primo errore che `verify` vede. Le classi
generiche non hanno l'obbligo; i vincoli diversi di un metodo generico ridefinito e i tipi non
modellati di `get_x`/`set_x` (unioni, alias...) danno `not proved`.

### 3.3 Nomi nei metodi e membri con il punto

Per le classi non generiche del modulo `verify` conosce la tabella dei membri (propri ed ereditati: la
stessa di `class C`), e con quella controlla i nomi.

- Un **nome nudo in un metodo** (anche negli inizializzatori degli attributi, nelle condizioni `with`
  e negli invarianti) deve essere della funzione, un membro della classe, del modulo o un built-in;
  altrimenti `name x`. Gli accessori non valgono per un nome nudo (`z` con solo `get_z` è un errore,
  come nell'interprete). Un nome che dichiara solo una classe derivata dà `not proved`: su
  un'istanza della derivata il metodo funziona, su una della classe no.
- **`o.x`** e **`o.x := v`** su un valore di una classe `C` del modulo, e **`C.x`** sulla classe, danno
  `member x of C`: `x` dev'essere un membro (su un'istanza basta l'accessore della metà usata,
  `get_x` o `set_x`; `Clone` e `Print` ci sono sempre), non `local`, e se lo si scrive non costante (un metodo, una
  `const`, un enum, uno stato). Su un'istanza costruita con `C()` e sulla classe l'esito è certo; su
  un valore che può essere di una derivata (un parametro, `this`) un membro che manca è `not
  proved`. Lo sono anche `o.Init` e `o.Done` su un parametro: chi implementa `C` con `<C>` può non averli.

```
class C
  var int y
  var int x local
  func int get_z()
    result := 1
  end
  proc m()
    ? conto
  end
end
proc p(C! c)
  var C n := C()
  ? n.q
  ? n.x
  n.z := 1
  n.m := nil
  ? c.q
end
```

```
$ ./cpl2-verify mem
mem:8: name conto refuted
mem:13: member q of C refuted
  counterexample: c = <other value>
mem:14: member x of C refuted
  counterexample: c = <other value>
mem:15: member z of C refuted
  counterexample: c = <other value>
mem:16: member m of C refuted
  counterexample: c = <other value>
mem:17: member q of C not proved
  possible counterexample: c = <other value>
verify: 3 proved (2 assuming containers), 5 refuted, 1 not proved
```

Le classi generiche e quelle con una base di un altro modulo non danno questi obblighi.

---

## 4. Gli esiti

| esito | significato |
|---|---|
| `proved` | l'obbligo vale **sempre** |
| `proved assuming laws` | l'obbligo vale **se valgono le leggi** del modulo (sezione 5.6) |
| `proved assuming attributes` | l'obbligo vale **se gli attributi `T!` hanno un valore e gli oggetti rispettano gli invarianti della loro classe** (sezione 5.5) |
| `proved assuming laws and attributes` | servono tutte e due le ipotesi |
| `proved assuming containers` | l'obbligo vale **se un contenitore letto da uno slot tipizzato ha esattamente il marchio del tipo dello slot e un valore ricevuto da fuori non è congelato** (sezione 5.5); con le altre ipotesi `proved assuming laws and containers`, `... attributes and containers`, `... laws, attributes and containers` |
| `proved assuming observers` | l'obbligo vale **se gli osservatori di un evento emesso prima mantengono il suo `modifies`**: `verify` ne ha letto uno per cui non l'ha dimostrato (sezione 5.4); con le altre ipotesi si legge `... and observers` |
| `refuted` | il risolutore ha trovato ingressi che lo violano: segue un `counterexample:` (per un obbligo deciso senza risolutore, come `class C` o `arguments of f`: l'errore è certo, segue `error:`) |
| `not proved` | né dimostrato né confutato, di solito per un'approssimazione (sezione 5); segue un `possible counterexample:` |
| `unsupported <PCODE>` | l'unità si è fermata su un pcode che `verify` non conosce (per esempio `COMMENT`): il resto dell'unità non è verificato |

Le garanzie:

- **`proved` non è mai sbagliato** per un'esecuzione con `-c` (tipi e contratti controllati). Un errore a runtime che
  capiterebbe prima sullo stesso percorso conta come "non violato": l'esecuzione non arriva lì.
- **`refuted`** vuol dire che il controesempio porta all'errore su un percorso senza approssimazioni,
  **supponendo che ogni chiamata precedente ritorni normalmente** (come si suppone che passino i
  controlli impliciti precedenti).
- **`proved assuming laws`** vale quanto le leggi usate: `verify` non le dimostra, le prende per vere.
  `./cpl2 -l` le prova sui campioni. Con `--all` si elencano come le `proved`, senza `--all`
  restano nascoste come loro.
- **`proved assuming attributes`** vale per ogni programma salvo due casi rari: un oggetto ancora in
  costruzione, il cui attributo `T!` è letto prima che abbia un valore (succede solo se `Init` o un
  inizializzatore, anche di una classe base o di un altro modulo, chiama un metodo che legge l'attributo,
  o passa `this` a chi lo legge); un oggetto il cui invariante è
  falso, cioè un metodo chiamato da un altro metodo della stessa istanza a metà di una modifica, o un
  attributo cambiato senza passare dall'oggetto (il contenuto di un array condiviso). Si elenca e si
  nasconde come le `proved`.

- **`proved assuming containers`** è falso solo se un contenitore marcato con un sottotipo del tipo
  dello slot (un `array[int!]` passato a un `array[int]`: allora `a[0] := nil` fallisce) riceve un
  valore che entra nel tipo dello slot ma non nel suo marchio, o se un valore ricevuto da fuori (un
  parametro, un attributo, il risultato di una chiamata) è congelato da un `const` del chiamante. Si
  elenca e si nasconde come le `proved`.

Il riepilogo conta le dimostrazioni con un'ipotesi fra le `proved` e le dice fra parentesi:
`verify: 8 proved (1 assuming laws, 2 assuming attributes, 1 assuming containers), ...` (una con più
ipotesi conta in ognuna).
- **`not proved`** non dice niente: il "possibile controesempio" va controllato a mano.

Sotto un obbligo di tipo (`type of x`, `argument p of f`) la riga `found T, expected U` dice il tipo dei valori che non vanno bene e
quello che serviva. `found nil` vuol dire che solo `nil` non va bene; `found any` che del valore non si conosce il tipo. Manca quando
uno dei due tipi non si sa scrivere, e quando c'è già una riga `reason:`.

Nei controesempi un valore che non è `nil`, un intero o un bool (una stringa, un oggetto...) si scrive
`<other value>`.

---

## 5. Come ragiona

### 5.1 Le unità

`verify` divide il programma in **unità** e le verifica una per una:

- il **codice del modulo** (senza i corpi di funzioni e classi), per primo;
- ogni `func` e `proc`, compresi i metodi (`C.m`).

In ogni unità i **parametri** sono gli ingressi, con qualunque valore del loro tipo dichiarato; i `pre`
della funzione sono **ipotesi**; le variabili del modulo lette da una funzione hanno qualunque valore
del loro tipo. Il controesempio dà i valori di questi ingressi.

Fanno eccezione le **costanti del modulo** il cui valore è un letterale: `nil`, un intero, un
booleano, una stringa (con il suo testo), oppure un `float`, una `date`, un `datetime` o un
`clocktime` (di questi `verify` sa solo che non sono `nil`), oppure il valore di un enum. Una funzione le legge con quel valore,
anche dopo una chiamata, e non compaiono nel controesempio. Una costante con un valore calcolato
(`const int k := f()`) o di un tipo `with` è un valore qualunque del suo tipo, come una variabile
(per un tipo `with`, con il predicato se questo non legge il modulo). In
un metodo la costante vale il suo valore quando la classe usa il nome nudo (lo blocca: nessun membro
della gerarchia può nasconderlo); nei metodi delle classi generiche no.

```
const int limite := 100
const str separatore := ""
var int soglia := 100

func int! oltre(int! i)
  result := i + limite
end

func int! oltreSoglia(int! i)
  result := i + soglia
end

proc dividi(str! s)
  ? At(separatore, s)
end
```

```
$ ./cpl2-verify m
m:6: overflow refuted
  counterexample: i = 9223372036854775708
m:10: operand not proved
  possible counterexample: i = 0, soglia = nil
m:10: overflow not proved
  possible counterexample: i = -9223372036854775808, soglia = -1
m:14: pre of At refuted
  counterexample: s = <other value>
verify: 2 proved, 2 refuted, 2 not proved
```

`limite` vale 100, quindi `i + limite` trabocca davvero per `i` oltre `9223372036854775707`;
`soglia` è una variabile, che il codice del modulo può aver cambiato (anche in `nil`).

**Le variabili `T!`** partono senza valore: finché `verify` non sa che sono state assegnate, ogni lettura è un obbligo `use of x`.
Una volta assegnata, una variabile `T!` non torna `nil`, qualunque cosa faccia un ciclo o una chiamata.

```
proc somma(bool! b)
  var int! i
  if b
    i := 1
  end
  ? i
end
class Conto
  var int! saldo
  var str! nome
  proc Init(str! n)
    nome := n
  end
end
```

```
$ ./cpl2-verify m
m:6: use of i refuted
  counterexample: b = false
m:13: value of Conto.saldo refuted
  counterexample: n = <other value>
verify: 2 proved, 2 refuted, 0 not proved
```

Il valore di una variabile del modulo letta in una funzione dipende da quando la si chiama: una `var int! m` senza valore iniziale dà
`use of m not proved`. Si risolve dandole un valore nella dichiarazione.

### 5.2 I percorsi

Dentro un'unità `verify` segue tutti i percorsi: si divide a ogni `if`, `switch`, `and`/`or`, e riunisce
i percorsi dove si incontrano. Dopo ogni controllo il percorso **suppone che l'errore non ci sia** (a
runtime ci si sarebbe fermati):

```
proc p(int! x)
  var int! a := nil
  assert x > 0
end
```

```
m:2: type of a refuted
  found nil, expected int!
  counterexample: x = 0
m:3: assert refuted
  counterexample: x = 0
```

Un **errore certo**, come `nil` in un `int!` o `assert 1 = 2`, non ferma la verifica: il codice dopo si
verifica come se l'errore fosse corretto, per trovare anche gli errori successivi. Per questo
l'`assert` è `refuted` anche se una vera esecuzione si fermerebbe alla riga 2.

- **`switch type`** e `is` con `int`, `bool`, `any` (anche `!`) sanno il genere del valore nel ramo;
  con i tipi base, gli enum, le unioni, gli alias e le classi del modulo sono decisi con le regole di
  `is` (`nil` appartiene solo ad `any`, un `int` non è un `float`), senza gli effetti di una chiamata.
- **`try`:** il corpo si verifica normalmente; i `catch` e il codice dopo il `finally` ripartono dallo
  stato all'ingresso del `try`, con le variabili che il corpo scrive rese sconosciute. Un errore preso
  da un `catch` resta un obbligo: `verify` dimostra che l'errore **non può** capitare, non che è
  gestito.

  ```
  proc p(int! x)
    try
      ? 10 div x               -- m:3: division by zero refuted, counterexample: x = 0
    catch (error e)
      ? "zero"
    end
  end
  ```

- **Blocchi `begin`:** il `pre` del blocco è un obbligo dove si entra nel blocco, il `post` alla fine;
  dopo valgono entrambi come ipotesi.

### 5.3 I cicli

Un ciclo non si srotola. All'inizio del ciclo le variabili che il corpo scrive prendono **qualunque
valore del loro tipo**, e il percorso diventa **approssimato**: dopo, ci si può aspettare `not proved`.
Fanno eccezione il `for`, che nel corpo sa `i <= fine` (o `>=` con passo negativo), e il `for each`, la
cui variabile ha il tipo dichiarato nella testa.

Un `for each` può chiudersi prima della fine della collezione, con `while` (falso: si esce prima del corpo) o `until` (vero: si
esce dopo il corpo). Nel corpo si sa che le condizioni di `while` e di `with` sono vere; dopo il ciclo contano tutte le uscite:

```cpl2
proc piccoli(array[int!]! a)
  for each int! v in a while v < 5 with v > 2
    assert v = 3 or v = 4
  end
end
proc prima()
  var int! n := 0
  for each int! v in [1, 2] until n > 0
    n := 1
  end
  assert n = 0
end
```

```
$ ./cpl2-verify --all chi
chi:3: assert proved
chi:11: assert not proved
verify: 1 proved, 0 refuted, 1 not proved
```

Le testate dei cicli danno i loro obblighi. `for i` all'inizio controlla inizio, fine e passo (interi,
passo del segno del verso: un passo `0` scritto nel codice è sempre confutato) e alla fine di ogni giro,
sulla riga dell'`end`, che `i` sia ancora un intero. `for each` controlla che la collezione si possa
scorrere: confutato quando il valore è certamente altro (`nil`, un int, una stringa, un'istanza appena creata di una classe che non dichiara `Iterable`),
nessun obbligo per un array, un dict, una tupla o un enum che non può essere `nil`, `not proved` per
un valore di genere ignoto (il risultato di un metodo). Un `any` può essere `nil` o un intero: è
confutato. Con la variabile di chiave la collezione non può essere una tupla né un enum; nel `for each`
parallelo (`v:w in A : B`) la lunghezza si decide solo per due collezioni scritte nel codice.

Un'istanza (`docs/classi in cpl2.md` 6.3) va bene se la sua classe dichiara `Iterable`, anche attraverso una base. A ogni giro il ciclo chiama
`Eof` e `Next`, quindi dopo si dimenticano le variabili di modulo e gli attributi, come dopo una chiamata a codice sconosciuto. Resta `not proved`:
- un parametro `P x` di una classe che non dichiara `Iterable`, perché può arrivare una derivata che la dichiara;
- una classe il cui `Eof` è `bool` e non `bool!`: potrebbe dare `nil`, che è un errore;
- un parametro `Iterable[T]`: `verify` non conosce questo tipo.

```
proc passo(int! n)
  for int i := 1 to 10 step n
  end
end
proc elenca(array[int] a)
  for each int v in a
  end
end
proc qualunque(any x)
  for each any w in x
  end
end
```

```
$ ./cpl2-verify cic
cic:2: for i refuted
  counterexample: n = 0
cic:3: overflow not proved
  possible counterexample: n = 9223372036854775798
cic:6: for each refuted
  counterexample: a = nil
cic:10: for each refuted
  counterexample: x = nil
verify: 3 proved, 3 refuted, 1 not proved
```

`array[int] a` e `any x` possono essere `nil`; con `array[int]! a` la riga 6 non dà più obblighi.

```
func int! conta(int! n)
  pre n >= 0
  post result = n
  result := 0
  for int i := 1 to n
    result := result + 1
  end
end
```

```
$ ./cpl2-verify --all m
m:3: post not proved
  possible counterexample: n = 0
m:5: for i proved
m:6: overflow not proved
  possible counterexample: n = 0
m:7: for i proved
m:7: operand proved
m:7: overflow not proved
  possible counterexample: n = 9223372036854775807
m:7: type of i proved
verify: 4 proved, 0 refuted, 3 not proved
```

Il `post` è vero, ma `verify` non lo sa dimostrare: dopo il ciclo `result` è un `int` qualunque. Lo
dice un **invariante di ciclo** (`docs/contratti in cpl2.md`, sezione 4.1):

```
func int! conta(int! n)
  pre n >= 0 and n < 1000000
  post result = n
  result := 0
  for int! i := 1 to n
    invariant result = i - 1 and i <= n + 1
    result := result + 1
  end
end
```

```
$ ./cpl2-verify m
verify: 10 proved, 0 refuted, 0 not proved
```

Per un ciclo con invarianti `verify` fa un'induzione:

- **all'ingresso** del ciclo (sullo stato prima del primo test) ogni invariante è un obbligo
  `invariant`;
- **in testa** al ciclo le variabili che il ciclo scrive diventano qualunque, come sempre, ma poi gli
  invarianti diventano ipotesi: il corpo e l'uscita partono da lì;
- **alla fine di ogni giro** (sul salto all'indietro) ogni invariante è di nuovo un obbligo
  `invariant`.

Così all'uscita del `for` `verify` sa che `result = i - 1`, che `i <= n + 1` e (dal test) che `i > n`,
quindi `result = n`. Un invariante falso all'ingresso è `refuted`; uno che il corpo non conserva resta
`not proved` alla fine del giro. Il `pre n < 1000000` serve solo a escludere l'`overflow` di `n + 1`.

Limiti: un invariante di un `repeat` è un semplice `assert` in fondo al corpo, prima di `until`; un
invariante con un quantificatore (`all`/`exists`, che è un ciclo) non diventa un'ipotesi e si controlla
come un `assert`. I quantificatori restano cicli: il loro risultato è un bool sconosciuto.

La variabile di un `for each` dichiarata con un tipo `with` ne soddisfa il predicato a ogni giro, su qualunque collezione: l'interprete lo
controlla (con `-c`) quando assegna l'elemento. Scorrere un generatore, o un valore `any` che potrebbe esserlo, ha a ogni giro gli effetti di
una chiamata: le variabili del modulo e gli attributi diventano sconosciuti (`docs/generatori in cpl2.md` 8).

### 5.4 Le chiamate

Una chiamata è **risolta** quando chiama per nome una `func`/`proc` del modulo, oppure
un'istanziazione esplicita (`f[int](x)`) di una func generica del modulo senza parametri valore i cui
vincoli valgono certamente, oppure la stessa func chiamata senza argomenti di tipo quando i tipi dedotti
dagli argomenti sono esatti e soddisfano i vincoli (`conta(numero())`), con argomenti
posizionali, per nome (`p(1, b:=2)`), referenze (`@v`) e variadici, ma non con lo spread (`p(a!)`).
Prima gli argomenti si **abbinano** ai parametri come fa l'interprete: quelli senza nome dal primo
parametro, quelli con il nome al loro parametro, gli avanzi a `...` e `*`; un parametro non passato
vale il suo default se è un letterale, un valore qualunque del tipo se il default è calcolato, `nil`
se non ha default (un `T!` non passato è quindi `type of x refuted`, come con `-c`). Un errore di
abbinamento è l'obbligo **`arguments of f`**, deciso senza risolutore e `refuted` con il messaggio
dell'interprete (`error: parameter 'c' not found calling p`); dopo, la chiamata è opaca. Il tipo di una
variabile passata con `@x` deve essere **uguale** a quello del parametro: diverso è `refuted`, se non
si sa è `not proved`. Poi:

1. gli argomenti sono controllati con i tipi dei parametri (`type of x`);
2. i `pre` del chiamato diventano l'obbligo **`pre of f`** sulla riga della chiamata;
3. il risultato è un valore qualunque del tipo del risultato: **non `nil`** se il tipo lo esclude
   (`int!`: con `-c` la func non può finire con `result` nil), altrimenti **o `nil`** (una func
   `int` può non assegnare `result`); i parametri `@` e le variabili del modulo che il chiamato può modificare diventano
   sconosciuti. `verify` calcola da sé quali sono, anche se la funzione non ha una clausola `modifies`; se nel chiamato c'è
   codice che non sa seguire, diventano sconosciute tutte. In testa a un ciclo e dopo un `try` che contengono chiamate, tutte;
   una variabile passata con `@x` diventa un valore qualunque del suo tipo se il corpo scrive il
   parametro (o lo ripassa con `@`), altrimenti resta com'è;
4. i `post` del chiamato valgono come **ipotesi**: un parametro `@` nomina il valore **nuovo** della
   variabile del chiamante, `old.a` quello di prima;
5. un variadico `T a ...` è un array nuovo marcato `array[T]` con la lunghezza nota (`a.Len` è il
   numero degli avanzi), `T d*` un dict con quelle chiavi; ogni avanzo deve entrare in `T` (`type of
   element`).

```
proc p(int! a, int! b := 2)
  pre b > a
end
proc scambia(int@ a, int@ b)
  post a = old.b and b = old.a
  var int t := a
  a := b
  b := t
end
proc usa()
  p(5, b:=1)
  p(1)
  p(1, c:=3)
  var int x := 1, y := 2
  scambia(@x, @y)
  assert x = 2 and y = 1
end
```

```
$ ./cpl2-verify es3
es3:11: pre of p refuted
es3:13: arguments of p refuted
  error: parameter 'c' not found calling p
verify: 10 proved, 2 refuted, 0 not proved
```

`p(1)` dimostra il `pre` con il default `b = 2`; l'`assert` dopo `scambia` è dimostrato dal `post`.

```
func int! quadrato(int! x)
  pre -1000 <= x <= 1000
  result := x * x
end

proc usa(int! k)
  ? quadrato(k)
end
```

```
m:7: pre of quadrato refuted
  counterexample: k = 1001
```

Il controesempio dà i valori degli ingressi dell'unità **chiamante** (qui il parametro `k` di `usa`).

Le chiamate risolte si annidano fino a profondità 3.

**I metodi su un ricevente esatto.** `o.m(x)` è risolta allo stesso modo quando `o` è **certamente**
un'istanza di una classe `C` non generica del modulo: un valore costruito con `C()` nella stessa unità,
anche passato per variabili locali. Il metodo è quello che l'interprete esegue per `C` (la
ridefinizione più vicina), l'obbligo si chiama `pre of D.m` con `D` la classe che lo dichiara, e nei
suoi `pre`/`post` `this` è il ricevente. Leggere `o.m` non esegue codice: le variabili del modulo
restano come sono. Se il ricevente può essere di una classe derivata il corpo non si guarda: si veda più avanti.

```
class conto
  var int saldo := 0
  func int! preleva(int! importo) pure
    pre importo > 0
    post result = importo
    result := importo
  end
end

proc usa()
  var conto c := conto()
  ? c.preleva(0)
  assert c.preleva(5) = 5
end

proc daFuori(conto! c)
  ? c.preleva(0)
end
```

```
$ ./cpl2-verify m
m:12: pre of conto.preleva refuted
m:17: pre of conto.preleva not proved
  possible counterexample: c = <other value>
verify: 4 proved, 1 refuted, 1 not proved
```

L'`assert` è dimostrato dal `post`. In `daFuori` il `pre` non è `refuted` perché `c` può essere di una derivata che accetta anche 0.

**I metodi su un ricevente che può essere di una derivata** (un parametro, un attributo, `this`, `m()` nudo in un metodo). Il
corpo non si usa, perché una ridefinizione può averne un altro; gli argomenti e i contratti sì. Dipende dal metodo
(`docs/classi in cpl2.md` 2.4):

- **vincolato** (il caso normale): ogni derivata, anche una che `verify` non conosce, prende gli stessi parametri. Gli obblighi
  sono `arguments of C.m` e `type of p`, come per una chiamata risolta, e il risultato è un valore del tipo dichiarato. Un
  argomento in più, o uno che manca, è `not proved`: una derivata può avere parametri in più o un default. Vale anche il
  contratto della classe dichiarata, che ogni derivata deve mantenere: `pre of C.m`, e dopo la chiamata i suoi `post`, se i `pre`
  valevano. `pre of C.m` non è mai `refuted` e non si suppone dopo la chiamata: una derivata può accettare di più. Il contratto
  non si usa con argomenti `@`, variadici, o se il metodo è di un altro modulo;
- **aperto** (la classe è `not liskov`, e il metodo non è dichiarato `liskov`): `verify` guarda le versioni del metodo che conosce, nel modulo e in quelli letti. Se
  l'argomento non va bene per qualcuna dà `call of C.m not proved`, e dice quali. Dentro `case Lupo` o `if is(a, Lupo)` conta
  solo `Lupo` con le sue derivate.

```
class Cibo
end
class Erba(Cibo)
end
class Carne(Cibo)
end
class Animal not liskov
  proc Mangia(Cibo c)
  end
end
class Mucca(Animal)
  proc Mangia(Erba c)
  end
end
class Lupo(Animal)
  proc Mangia(Carne c)
  end
end
proc sfama(Animal! a, Cibo! c)
  a.Mangia(c)
end
proc pranzo(Animal! a)
  switch type a
    case Lupo
      a.Mangia(Carne())
    else
      a.Mangia(Erba())
  end
end
```

```
$ ./cpl2-verify an
an:20: call of Animal.Mangia not proved
  reason: Lupo.Mangia takes Carne c, Mucca.Mangia takes Erba c
verify: 6 proved, 0 refuted, 1 not proved
```

Se la classe dice perché è aperta, il motivo è nella stessa riga. Con `class Animal not liskov : "la dieta dipende dall'animale"`:

```
an:20: call of Animal.Mangia not proved
  reason: Lupo.Mangia takes Carne c ('not liskov': la dieta dipende dall'animale), Mucca.Mangia takes Erba c ('not liskov': la dieta dipende dall'animale)
```

In `pranzo` non c'è niente da dire. Il silenzio però **non è una dimostrazione**: una derivata scritta in un modulo che `verify` non legge
può restringere ancora. Lo stesso vale per le classi di un `.pcd` compilato prima di questa regola, che non dicono se sono
aperte.

Un oggetto ricevuto da fuori può anche essere di una classe che **implementa** quella dichiarata (`class C <I>`). Un `post` di `I`
che nomina un membro `local` di `I` allora non si suppone: chi implementa non lo deve mantenere. Su `this` e su un'istanza
costruita con `I()` vale. Un metodo di `C` con un suo `pre`, quando il contratto di `I` nomina un `local` nella testa, dà `pre wider
than I.m not proved` con `reason: the contract names a local member`.

**Gli stati.** Uno stato di una classe del modulo (`with <condizione> Nome` nel corpo,
`docs/stati nelle classi.md`) ha per valore la sua condizione: `verify` la calcola eseguendo la
funzione nascosta del `with` sull'istanza, dalla condizione più esterna (uno stato annidato vale
quando valgono anche quelli che lo contengono). Così:

- in un metodo dichiarato dentro uno stato lo stato vale all'ingresso (un'ipotesi, come un `pre`);
- la chiamata di un tale metodo dà l'obbligo `state of C.m`: su un ricevente esatto la testa del
  metodo si riesegue come per `pre of`, su un ricevente che può essere di una derivata (un parametro,
  un attributo, `this`) l'obbligo può essere `proved` o `not proved`, mai `refuted`;
- la scrittura di un attributo dichiarato dentro uno stato dà `state for x`;
- `o.Nome` (o `Nome` nudo in un metodo) è la condizione, senza eseguire altro codice;
- `C.Nome` è un tipo: `var C.Nome v := ...` dà `type of v`, un parametro `C.Nome` è nello stato
  all'ingresso, `is` e `switch type` lo decidono; uno stato annidato è un sottotipo di quello che lo
  contiene.

Una condizione che chiama un metodo opaco dà gli effetti di una chiamata e un valore sconosciuto.
`C(args)` costruisce un'istanza con i valori che le danno gli inizializzatori e `Init` (sotto, "I
costruttori"): è quello che permette di confutare una chiamata fuori dallo
stato. Anche il `post` di una proc (la freccia `proc apri() >> Aperto`) vale dopo una chiamata
risolta. L'esempio completo è nella sezione 8 di `docs/stati nelle classi.md`.

In un metodo, una classe, un alias o un enum del modulo letto per nome è quel tipo quando la classe lo
usa nudo (lo blocca, quindi nessun membro lo nasconde): `is(this, C)` nel metodo di `C` è dimostrato.

**Riassunti.** Per un risultato che ammette `nil` (`func int`), prima della verifica `verify` esegue
ogni func del modulo (non i metodi) e chiede al risolutore se un percorso arriva alla fine con `result`
ancora `nil`. Se no, le chiamate a quella func danno un risultato **non nil**. Così `var int! u :=
uno()` è dimostrato quando `uno` assegna sempre `result`, anche senza un `post result <> nil`.

**Un valore del tipo di un'astratta.** Chiamare `f(i)` con `f` dichiarato `t1` (un'astratta del
modulo) dà un valore del tipo del risultato di `t1`: l'implementazione ha una firma sottotipo di
quella di `t1`. Con `func int! t1(...)` è un `int` (con `-c` un'implementazione che finisce senza
assegnare `result` si ferma), con `func int t1(...)` un `int` o `nil`. Per il resto la chiamata è opaca
(effetti come sotto).

**La chiamata di un'astratta.** Un'astratta non ha corpo: chiamarla è sempre l'errore `abstract
function called`. Quando `verify` risolve la chiamata (per nome, attraverso una variabile di cui sa che
contiene proprio l'astratta, come metodo di un'istanza esatta, da un altro modulo con `q.p()` o `from q
import p`) dà l'obbligo **`implementation of f`**, confutato senza risolutore. Gli errori sugli
argomenti vengono prima, come nell'interprete: `f(1, 2)` con un parametro solo dà `arguments of f`.

```
func int! t1(int! i) abstract
func int! doppio(int! i)<t1>
  pre -1000 < i < 1000
  result := i * 2
end

func int! usa(int! n, t1 f)
  result := f(n)
end

proc prova()
  ? usa(3, doppio)
  ? t1(3)
end

prova()
```

```
$ ./cpl2-verify as
as:13: implementation of t1 refuted
  error: abstract function called
verify: 2 proved, 1 refuted, 0 not proved
$ ./cpl2 -c as
6
as:1: abstract function called
```

L'interprete dà la riga della dichiarazione di `t1`, `verify` quella della chiamata. `f(n)` in `usa`
non dà obblighi: `f` è un valore di cui si sa solo il tipo `t1`, e fallisce solo se il chiamante passa
`t1` stessa; un `not proved` su ogni chiamata del genere sarebbe rumore. Nemmeno un metodo astratto
chiamato su `this` o su un ricevente che può essere di una classe derivata (che può ridefinirlo) dà
l'obbligo, né `inherited` verso un metodo astratto della base.

**I contratti ereditati** (`docs/contratti in cpl2.md` 8.1). Un metodo che ne ridefinisce uno vincolato dà due obblighi in più:
`pre wider than C.m` per ogni suo `pre`, e `post of C.m` sulla riga del suo `end` per ogni `post` della base. `inherited(...)`,
`inherited.m(...)` e `X.m(...)` chiamano un metodo preciso, quindi sono risolte come su un ricevente esatto: `pre of C.m`, i `post`
e il tipo del risultato. Di solito basta questo a decidere:

```
class Conto
  var int! saldo := 0
  proc Preleva(int! importo)
    pre importo > 0 and importo < 1000
    post saldo = old.saldo - importo
    saldo := saldo - importo
  end
end
class ConCommissione(Conto)
  proc Preleva(int! importo)
    importo := importo + 1
    inherited(importo)
  end
end
class Limitato(Conto)
  proc Preleva(int! importo)
    pre importo > 0 and importo <= 10
    inherited(importo)
  end
end
proc paga(Conto! c)
  var int! prima := c.saldo
  c.Preleva(50)
  assert c.saldo = prima - 50
end
```

```
$ ./cpl2-verify --no-overflow m
m:12: pre of Conto.Preleva refuted
  counterexample: importo = 999, this.saldo = 0
m:13: post of Conto.Preleva refuted
  counterexample: importo = 1, this.saldo = 0
m:17: pre wider than Conto.Preleva refuted
  counterexample: importo = 11, this.saldo = 0
verify: 15 proved (2 assuming attributes), 3 refuted, 0 not proved
```

Il metodo della base è in un altro modulo: i due obblighi sono `not proved`, con `reason: the contract is in another module`.

**I vincoli dei generici.** Ogni istanziazione di una generica del modulo (func, proc o classe, senza
parametri valore) controlla i vincoli come `templateObj::istanzia` dell'interprete. Scritta
(`q[dict[any]]`, `pila[int]`, `pila[numero, int]`, `q[5]`) è decisa senza risolutore: prima il numero
degli argomenti e che ogni argomento sia un tipo (**`type arguments of f`**, dato solo quando è
certamente un errore), poi, per ogni parametro con vincoli, **`constraint T of f`**: l'argomento sta nel
vincolo con le regole di sottotipo dell'interprete (una classe derivata sì, `int` dentro `float` no,
un'unione se ci sta ogni alternativa). Un vincolo o un argomento che `verify` non conosce per intero
(un tipo `with`, una classe di un altro modulo, un valore qualunque usato come tipo) dà `not proved`.
Senza argomenti di tipo (`q(x)`), l'interprete deduce il tipo dal valore: un intero è `int`, un array
letterale `array[any]`, uno marcato il suo marchio, una tupla la tupla dei tipi degli elementi,
un'istanza la sua classe; `verify` ne fa una condizione sull'argomento, quindi un parametro `any` o
`int|array[int]` passato dove serve un array dà un controesempio intero. Un argomento `nil` non deduce
niente (l'errore `cannot infer T` resta fuori).

```
type array[any] a_any
proc [T<a_any>] somma(T x)
  ? x.Len
end

proc prova(any v)
  somma([1, 2])
  somma[array[int]]([3])
  somma(v)
end

prova({})
```

```
$ ./cpl2-verify vn
vn:9: constraint T of somma refuted
  counterexample: v = 0
verify: 2 proved, 1 refuted, 0 not proved
$ ./cpl2 -c vn
2
1
vn:9: proc vn.somma: dict[any] does not satisfy the constraint array[any] of T
```

Le prime due chiamate sono `proved` (un array letterale è un `array[any]`, `array[int]` sta in
`array[any]`). Il controesempio di `verify` è un intero, l'esecuzione passa un dict: falliscono
entrambi sulla riga 9. Con i vincoli certamente veri la chiamata si risolve come quella di una func
qualunque (`pre of f`, `post`, `type of x` sugli argomenti), con gli argomenti di tipo al posto dei
parametri.

**I built-in.** `verify` conosce le firme dei built-in come le stampa l'interprete (`? At` dà `<func
int builtin.At(str! find, str! source, int! occurrence:=1) -- built-in>`): quelli di `builtin`, i
metodi di `str`, `array`, `dict`, `tuple`, `date`, `datetime`, `clocktime` su un valore di cui sa il
genere (una costante, un parametro o una variabile di quel tipo, il risultato di un altro built-in) e
le funzioni dei moduli nativi `math`, `time`, `file`, `param`, `socket`, `ipc`, `zip`, `os`, `term` lette dal simbolo del loro `import`. Una chiamata
con argomenti posizionali dà:

1. l'obbligo **`argument p of f`** per ogni parametro, con le regole che l'interprete applica
   **sempre** ai built-in, anche senza `-c`: un argomento appartiene al tipo del parametro (un `int`
   va bene per un `float`), un parametro `T!` non passato e senza default è `nil`, quindi sbagliato;
2. l'obbligo **`arguments of f`**, confutato con il messaggio dell'interprete, se gli argomenti sono
   più dei parametri o, per nome, se un nome non c'è o è ripetuto (`At("a", s, occurrence:=0)` si
   abbina come l'interprete: un parametro con default saltato vale il suo default); un `@v` passato a
   un built-in è sempre un errore;
3. un risultato qualunque del **tipo dichiarato**, mai `nil` tranne per un risultato `any` e per
   `file.Open` (che dà `nil` quando il file non si apre), le letture di un `Socket`, `zip.Open`, `zip.Crc32`, `Zip.OpenFile`, `ipc.Register`, `ipc.Object`, `param.Param`, `param.Val`, `file.Time`, `os.ReadOnly`, `os.Exec`, `os.Wait`, `os.UserName`, `term.Key`, `term.Width`, `term.Height`, `term.MouseRow` e `term.MouseCol`; `Keys()` è un `array[str]`;
4. **nessun effetto** se il built-in è puro: le variabili del modulo restano come sono.
   `typecheck`, le funzioni di `time`, `file`, `socket`, `ipc`, `zip`, `os` e `term` (tranne `TextWidth` e `Fit`) e i metodi di `File`, `Pipe`, `Socket`, `Zip` e `Server` sono chiamate con effetti;
   `time.Sleep` e `term.Key` possono cambiare le variabili solo se un modulo usa `time.Timer`, i cui osservatori girano durante le attese;
5. l'obbligo **`pre of f`** per ogni condizione sul **valore** degli argomenti che il built-in
   controlla (l'errore dell'interprete è nella colonna a destra), e **`overflow`** per le funzioni di
   `math` che danno un intero troppo grande (`Abs`, `Sqr`, `Gcd`, `Lcm`, `Pow`).

| Built-in | Condizione | Errore a runtime |
|---|---|---|
| `Chr(code)` | `0 <= code <= 1114111`, fuori da 55296..57343 | `Chr: invalid code: -1` |
| `s.Left(n)`, `s.Right(n)`, `s.Substr(start, count)` | non negativi | `Left: count is negative` |
| `At`, `RAt` (anche metodi di `str`) | `find` non vuoto, `occurrence >= 1` | `At: occurrence must be >= 1` |
| `Asc(text)` | `text` non vuoto | `Asc: empty string` |
| `MakeDate`, `MakeDateTime`, `MakeClockTime` | data (bisestili compresi) e ora valide | `MakeDate: invalid date: 2026-2-29` |
| `Format(pattern)` di date e ore | ogni `[` chiuso da `]` | `Format: unclosed [ in pattern` |
| `Add*` di `date` e `datetime` | il risultato fra 0000 e 9999 | `AddDays: date out of range 0000-9999` |
| `a.Insert(i, v)`, `a.Remove(i)` | `i` dentro l'array | `Insert: index out of range` |
| `a.Sort()` | elementi che `<` confronta: numeri, stringhe o date, tutti dello stesso genere. Altrimenti `not proved` | `str < with a non str` |
| `d.Remove(k)` | la chiave c'è | `Remove: x: key not found in dict` |
| `math.Sqrt`, `Ln`, `Log`, `Log2`, `Arcsin`, `Arccos`, `Sin`, `Cos`, `Tan`, `Pow` | l'argomento nel dominio | `Sqrt: argument out of domain: -1.0` |
| `math.Floor`, `Ceil`, `Round`, `Trunc`, `Sign` | un float che sta in un `int` | `Round: the value does not fit an int: inf` |
| `math.Clamp(x, low, high)` | `low <= high` | `Clamp: low is greater than high` |
| `term.Key(timeout)`, `term.Fit(text, width, fill)` | `timeout >= 0`; `0 <= width <= 1000000`, `fill` un carattere solo | `Fit: width is negative` |
| `term.Style(name, fore, back)` | `name` un carattere, non lo spazio; colori che esistono | `Style: unknown color: giallo` |

**`a.Sort(f)`** dà l'obbligo `argument order of array.Sort`: `proved` se `f` è una func del modulo che dichiara `<Compare[X]>`, con `X`
adatto agli elementi di `a`; `refuted` se non lo dichiara, se `X` non va bene o se non è una funzione; `not proved` se `verify` non
sa quale funzione è. Dopo `Sort` la lunghezza è la stessa e il risultato è l'array, ma `verify` non sa che è ordinato.

Le condizioni sugli **interi** sono decise come le altre: dimostrate o confutate con un
controesempio. Quelle che dipendono da un valore che `verify` non modella — la lunghezza di un
array, il valore di una data, una stringa calcolata, un float, le chiavi di un dict — non sono mai
`proved`: sono `refuted` quando l'errore è certo comunque sia quel valore (`a.Insert(-1, x)`,
`d.AddDays(5000000)`), altrimenti `not proved`. Di una stringa scritta nel codice `verify` conosce il
testo (`At("", s)` è confutato, `At("a", s)` non dà obblighi), di un array scritto nel codice la
lunghezza (`[1, 2].Remove(5)` è confutato). Un `pre` o un `if` prima della chiamata rende
dimostrabile una condizione sugli interi: `pre n >= 0` prima di `s.Left(n)`.

```
import math

proc conta(int! i, str s)
  var int k := At(i, s)
end

proc radice(int! n)
  var float! r := math.Sqrt(n)
  var str! t := "casa".Left(n)
end

? At("a", "b", 1, 2)
```

```
$ ./cpl2-verify --all es2
es2:4: argument find of At refuted
  found int, expected str!
  counterexample: i = 0, s = nil
es2:4: argument source of At refuted
  found nil, expected str!
  counterexample: i = 0, s = nil
es2:8: pre of math.Sqrt refuted
  counterexample: n = -1
es2:9: pre of str.Left proved
es2:12: arguments of At refuted
  error: too many parameters calling At
verify: 1 proved, 4 refuted, 0 not proved
```

In `radice` l'`int` passato a `Sqrt` è promosso e i risultati non sono `nil`, ma `n` può essere
negativo: `Sqrt(-1)` è un errore. Dopo, la verifica assume che non lo sia, e `"casa".Left(n)` è
dimostrato. Restano opache le chiamate a un built-in con
lo spread, un metodo su un valore di genere sconosciuto (`any`), un built-in preso
con `from` o messo in una variabile.

**I costruttori.** `C(args)`, con `C` una classe non generica del modulo, è una chiamata risolta di `Init`: gli argomenti
danno `arguments of C.Init`, `type of k` e `pre of C.Init`. In più `verify` **esegue** la costruzione: gli attributi nil, gli
inizializzatori (prima quelli delle basi), poi `Init`. L'oggetto nuovo ha quindi i valori che gli hanno dato, e se la classe eredita
`Init` il suo invariante si controlla lì.

```
enum colore rosso, verde
class Lampada
  var colore! c := colore.rosso
  var int! giri := 0
  with c = colore.verde Accesa
    proc spegni()
      c := colore.rosso
    end
  end
  proc Init(colore! k)
    c := k
  end
  proc gira()
    pre giri < 100
    giri := giri + 1
  end
end
proc uso()
  var Lampada l := Lampada(colore.verde)
  l.gira()
  l.spegni()
  Lampada(colore.rosso).spegni()
end
proc quale(colore! k)
  assert k = colore.rosso
end
```

```
$ ./cpl2-verify --all m
m:5: operand proved
m:14: operand proved assuming attributes
m:15: operand proved
m:15: overflow proved
m:15: type of giri proved
m:17: class Lampada proved
m:20: pre of Lampada.gira proved
m:22: state of Lampada.spegni refuted
m:25: assert refuted
  counterexample: k = colore.verde
verify: 7 proved (1 assuming attributes), 2 refuted, 0 not proved
```

`l` nasce `Accesa`, e `gira` non scrive `c`: `l.spegni()` alla riga 21 è certo e non si elenca. La lampada rossa della riga 22 non è
`Accesa`. Se `Init` ha un ciclo, un `try` o chiama codice sconosciuto la costruzione non si segue: conta come una chiamata qualunque, e
gli attributi hanno un valore qualunque del loro tipo.

**I moduli importati.** Una func/proc di un modulo letto (`q.f(x)`, o `f(x)` dopo `from q import f`)
si risolve come una del modulo: i suoi `pre` sono obblighi `pre of q.f` sulla riga della chiamata, i
suoi `post` ipotesi dopo, e la testa e la coda si eseguono con le tabelle di `q` (i suoi tipi, le sue
costanti, le sue classi). Così anche `q.C()` (un'istanza esatta di `q.C`; senza codice se `C` non ha
`Init` né inizializzatori che eseguono codice, altrimenti gli effetti di una chiamata) e i metodi su
un'istanza esatta di `q.C` (`pre of q.C.m`). I valori che passano fra i moduli portano la classe
qualificata; quello che vale solo nel modulo di partenza (istanziazioni generiche, elementi di un
letterale) si perde.

```
-- q.cpl
func int! dividi(int! a, int! b)
  pre b > 0
  result := a div b
end

-- p.cpl
import q
proc divisione(int! n)
  ? q.dividi(10, n)            -- p:3: pre of q.dividi refuted, counterexample: n = 0
end
```

Leggere `q.x` non esegue codice: una variabile di `q` è un valore qualunque del suo tipo dichiarato in
`q` (le func di `q` la possono cambiare), una costante con un valore letterale è quel valore. Scrivere
`q.x := v` controlla `type of x` con il tipo di `q` (un tipo `with` esegue il predicato: allora gli
effetti di una chiamata). L'obbligo `name x of q` si decide senza risolutore, come `class C`: `q.z` con
`z` `local` in `q`, `q.k := 2` con `k` costante, `from q import zz` con `zz` che `q` non dichiara sono
`refuted`. Un modulo che non c'è o ha errori di compilazione è `import q refuted`; dopo, il programma
si verifica come se ci fosse. I moduli letti non si verificano: i loro obblighi si vedono con `./cpl2-verify
q`.

Ogni altra chiamata è **opaca**: `inherited`,
le funzioni dei moduli non letti, lo spread, il template di una generica quando i tipi dedotti non
sono esatti. Lo sono anche `o.x`, `a[i]` e `a[i] := ...` quando `verify` non sa che `o` è un'istanza di
una classe del modulo o che `a` è un contenitore (gli altri casi sono nella sezione 5.5), `is` con un
tipo che non modella e `=`/`<>` con a sinistra un valore che può essere un'istanza: possono eseguire
codice (accessori, `Slice`, `Eq`, predicati `with`). Il
risultato è un valore qualunque, le variabili del modulo diventano sconosciute, e il ricevente (`o` in
`o.m()`) si suppone un oggetto, perché con `nil` l'esecuzione si sarebbe fermata lì. Il percorso **non**
diventa approssimato, ma gli obblighi che dipendono dai valori cambiati sì:

```
var int contatore := 0
proc incrementa()
  contatore := contatore + 1
end
proc p()
  contatore := 5
  incrementa()
  assert contatore = 5         -- m:8: assert not proved
end
```

Le variabili del modulo che nessuna funzione può scrivere (**stabili**) non diventano sconosciute nel
codice del modulo, nemmeno dopo una chiamata.

**Func e proc `native`** (`docs/librerie native in cpl2.md`). `verify` non legge il C++:

- senza corpo cpl2 il risultato è un valore qualunque del tipo dichiarato, e il `post` nella func è `not proved`.
  Chi la chiama può usarlo, perché a runtime è sempre controllato. La chiamata non cambia le variabili del
  modulo (se i contratti non chiamano altre funzioni);
- con il corpo di riserva (`native ...`) si verifica quello: gli esiti parlano del corpo cpl2, non del C++;
- con `native auto` il C++ è ricavato dal corpo cpl2 che si verifica: gli esiti valgono per tutti e due.

**Un'istanza chiamata.** `i(args)` con `i` costruita qui si verifica come `i.Call(args)`: `pre of C.Call`, `arguments of C.Call`, i `post`
come ipotesi. Se la classe non ha `Call` è `call of C refuted`. Con un'istanza che può essere di una derivata resta opaca.

**I `Done` automatici.** Un `Done` può girare all'inizio di una riga qualunque. Se un modulo letto ha una classe con `Done`, a ogni riga e
dopo ogni chiamata le variabili del modulo che quel `Done` può modificare diventano sconosciute; le altre restano. Se `Done` modifica
oggetti diversi da `this` o chiama codice che `verify` non segue, diventa sconosciuto anche il contenuto degli oggetti. Un `Done` che scrive
solo i propri attributi non toglie niente. Le liste `reads`/`modifies` di una funzione non comprendono i `Done` automatici.

```
var int! vivi := 0
class C
  proc Done()
    vivi := vivi - 1
  end
end
proc p()
  vivi := 3
  assert vivi = 3                  -- not proved: un Done può girare fra le due righe
  vivi := 4; assert vivi = 4       -- proved: sulla stessa riga no
end
```

**File.** `verify` sa se un `File` o un `MemFile` è aperto, e come. `file.File()` nasce chiuso, `file.MemFile()` aperto in lettura
e scrittura; `Open` e `Close` cambiano lo stato, una chiamata sconosciuta lo fa dimenticare, un ciclo che non tocca i file no.
Dopo una lettura riuscita il file è certamente leggibile.

```
import file
proc copia(str! da, str! a)
  var file.File! i := file.File(), o := file.File()
  i.Open(da)
  o.Open(a, "w")
  while not i.Eof()
    o.WriteLine(i.Read())
  end
  i.Close()
  o.Close()
end
proc stampa(file.File.Readable! f)
  ? f.ReadAll()
end
proc chiudi(file.File! f)
  f.Close()
  f.Read()
end
proc uno(file.File! f)
  ? f.Read()
  state f.Readable
  ? f.ReadAll()
end
```

```
$ ./cpl2-verify --all copia
copia:5: pre of File.Open proved
copia:6: pre of File.Eof proved
copia:7: pre of File.Read proved
copia:13: pre of File.ReadAll proved
copia:17: pre of File.Read refuted
  counterexample: f = <other value>
copia:20: pre of File.Read not proved
  possible counterexample: f = <other value>
copia:21: state f.Readable not proved
  possible counterexample: f = <other value>
copia:22: pre of File.ReadAll proved
verify: 5 proved, 1 refuted, 2 not proved
```

Il parametro di `uno` può essere un file chiuso, quindi la prima `Read` non si dimostra: basta dichiararlo
`file.File.Readable!`, come in `stampa`. Le righe 5 e 6 non dicono che il file esiste: se `Open` fallisce il programma si ferma lì.

**Attenzione a `Retrieve`:** può caricare un modulo che `verify` non conosce, con classi che hanno un `Done`. Se il programma usa
`Retrieve`, anche solo in un punto, `verify` dimentica lo stato dei file a ogni riga e quasi tutti questi obblighi restano `not
proved`. Uno `state f.Opened` non basta: vale solo per la sua riga.

**Socket.** Lo stato di un `socket.Socket` si segue nello stesso modo. `Bind`, `Listen` e `Connect` possono non riuscire: lo stato cambia
solo se danno `true`, quindi chi non guarda il risultato non ottiene la dimostrazione.

```
import socket
proc servizio()
  var socket.Socket! s := socket.Socket()
  s.Bind(0)
  s.Listen()
end
proc attento()
  var socket.Socket! s := socket.Socket()
  if s.Bind(0) and s.Listen()
    var socket.Socket c := s.Accept()
    if c <> nil
      c.Send("ciao")
    end
  end
end
proc dimenticato()
  var socket.Socket! s := socket.Socket()
  s.Connect("localhost", 80)
  s.Close()
  s.Send("ciao")
end
proc ciclo(socket.Socket.Listening! s)
  while true
    invariant s.Listening
    var socket.Socket c := s.Accept()
    if c <> nil
      c.Send("ciao")
      c.Close()
    end
  end
end
```

```
$ ./cpl2-verify --all rete
rete:4: pre of Socket.Bind proved
rete:5: pre of Socket.Listen not proved
rete:9: pre of Socket.Bind proved
rete:9: pre of Socket.Listen proved
rete:10: pre of Socket.Accept proved
rete:10: type of c proved
rete:18: pre of Socket.Connect proved
rete:20: pre of Socket.Send refuted
rete:24: invariant proved
rete:24: invariant proved
rete:25: pre of Socket.Accept proved
rete:25: type of c proved
verify: 10 proved, 1 refuted, 1 not proved
```

In `ciclo` serve l'invariante: il ciclo chiude un socket, e senza `verify` dimenticherebbe anche lo stato di `s`. Si controllano pure la
porta e gli altri numeri (`pre of Socket.Connect` con la porta 70000). Non si controllano il carattere 0 di `Send` e i messaggi troppo lunghi.

**Zip.** Uno `zip.Zip` ha gli stati di un file, e `Open` può non riuscire: il modo dipende dal suo risultato.

```
import zip
proc estrai(str! nome)
  var zip.Zip! z := zip.Zip()
  if z.Open(nome)
    z.Extract("out")
  end
end
proc sbagliata()
  var zip.Zip! z := zip.Zip()
  z.Extract("out")
end
proc scorri(zip.Zip.Readable! z)
  for each any f, str nome in z
    ? nome, f.ReadAll().Len
  end
end
```

```
$ ./cpl2-verify --all archivi
archivi:5: pre of Zip.Extract proved
archivi:10: pre of Zip.Extract refuted
archivi:13: for each proved
archivi:13: for each proved
verify: 3 proved, 1 refuted, 0 not proved
```

`for each` su uno `Zip` chiede un archivio in lettura all'inizio e a ogni giro: è `not proved` se il corpo può chiuderlo. `z["a.txt"]` è sempre `key not
proved`, perché che cosa c'è nell'archivio si sa solo aprendolo: se manca, il programma si ferma. Non si controllano i dati rovinati.

**Pipe.** Un `file.Pipe` ha gli stati di un file, e li cambia `os.Exec`: se il risultato non è `nil`, quello passato a `input` è aperto in scrittura, quelli
passati a `output` e `error` in lettura. Se è `nil` può essere rimasto chiuso, quindi il risultato va controllato.

```
import os
import file
proc elenca()
  var file.Pipe! p := file.Pipe()
  if os.Exec("ls", wait := true, output := p) = 0
    ? p.ReadAll()
    os.Exec("ls", output := p)
  end
end
proc sbagliata()
  var file.Pipe! p := file.Pipe()
  os.Exec("sort", wait := true, input := p)
end
```

```
$ ./cpl2-verify --all lancia
lancia:5: operand proved
lancia:6: pre of Pipe.ReadAll proved
lancia:7: pre of os.Exec not proved
lancia:12: pre of os.Exec refuted
verify: 2 proved, 1 refuted, 1 not proved
```

Alla riga 7 manca `p.Close()`. L'obbligo `pre of os.Exec` controlla i `Pipe`, il modo dei `File`, e che un array abbia un programma: di uno non scritto lì è
sempre `not proved`. Che il programma lanciato smetta di leggere non si può sapere prima: `Write` può ancora fallire. `os.Exec` non cambia le variabili di cpl2.

**Attributi per nome.** Se `verify` conosce il testo del nome (una stringa scritta lì, o una costante), `p.LoadAttr("id")` e `p.StoreAttr("id", v)` valgono
come `p.id` e `p.id := v`: stessi obblighi, stessa precisione. Altrimenti l'obbligo `pre of instance.LoadAttr` o `StoreAttr` è `not proved`.

```
class Persona
  var int id := 0
  var str nome := ""
end
proc noto()
  var Persona p := Persona()
  p.StoreAttr("id", 7)
  assert p.id = 7
  p.StoreAttr("nome", 7)
end
proc qualunque(str! colonna)
  var Persona p := Persona()
  p.id := 7
  ? p.LoadAttr(colonna)
  assert p.id = 7
  p.StoreAttr(colonna, 8)
  assert p.id = 7
end
```

```
$ ./cpl2-verify --all nomi
nomi:4: class Persona proved
nomi:8: assert proved
nomi:9: type of nome refuted
  found int, expected str
nomi:14: pre of instance.LoadAttr not proved
  reason: verify does not know the name
nomi:15: assert proved
nomi:16: pre of instance.StoreAttr not proved
  reason: verify does not know the name
nomi:17: operand proved
nomi:17: assert not proved
  possible counterexample: colonna = <other value>
verify: 4 proved, 1 refuted, 3 not proved
```

- `LoadAttr` con un nome qualunque dà un valore qualunque e non cambia niente. Come per `p.x`, si suppone che un accessore non cambi niente di visibile.
- Dopo `StoreAttr` con un nome qualunque ogni attributo di ogni oggetto è sconosciuto (l'accessore `set_x` potrebbe scriverne altri); le variabili dei
  moduli restano. Conviene quindi tenerla in una proc sua.
- In un metodo, `modifies this.x` con dentro `this.StoreAttr(n, v)` è `not proved`; `modifies this` è dimostrato.
- Su un ricevente `any` è una chiamata a codice sconosciuto, come ogni altro metodo: può essere un `ipc.Proxy`.
- Un `Done` che usa `StoreAttr` con un nome qualunque fa dimenticare tutto a ogni riga, anche le variabili dei moduli.

**Gli eventi** (`docs/eventi in cpl2.md`). Ogni osservatore si controlla contro l'evento, una volta sola; chi emette usa solo la dichiarazione
dell'evento. Alla chiamata `cambiato(g)` ci sono `emission of T.cambiato`, `invariant of T` (gli osservatori possono chiamare l'oggetto) e `pre of
T.cambiato`. Dopo, restano noti gli attributi di chi emette e le variabili del suo modulo che il `modifies` dell'evento non nomina; il resto, con i
parametri `@`, è sconosciuto. Senza `modifies` è sconosciuto tutto. Se un osservatore letto non mantiene la clausola, quello che ne segue è
`proved assuming observers`. Nel corpo di un osservatore il `pre` dell'evento è un'ipotesi, letta sull'oggetto osservato. Gli osservatori di
moduli che `verify` non legge non si vedono.

**ipc.** `ipc.Serve` e ogni chiamata a un metodo di un `ipc.Proxy` valgono come una chiamata a codice sconosciuto: mentre il programma aspetta, un altro può
chiamare qualunque metodo degli oggetti registrati. Dopo, `verify` non sa più niente delle variabili dei moduli, degli attributi, dei contenitori e dei
file; le variabili locali che tengono un numero o una stringa restano. Lo stesso vale per `modifies`: `proc p() modifies nil` con una `ipc.Serve` dentro è `not proved`. Il risultato
di una chiamata su un `Proxy` è un valore qualunque, e i suoi argomenti non si controllano: `verify` non sa quale classe c'è dall'altra parte.
Con `multithread` o `threads` `Register` ha l'obbligo `pre of ipc.Register`: `threads` almeno 1 e l'oggetto `const`.
`Register` e `Object` possono dare `nil`: `var ipc.Proxy! c := ipc.Object("conto")` è `type of c not proved`.

### 5.5 Che cosa conosce dei valori

- **Interi e bool:** il valore, con aritmetica esatta a 64 bit (anche la moltiplicazione e `div` fra
  variabili, lasciate al risolutore).
- **Enum:** quale valore è. `=`, `<>` e `switch` fra valori dello stesso enum si decidono, anche dopo un
  `if`; nell'`else` di uno `switch` restano solo i valori non elencati. Due enum diversi non hanno valori
  uguali. Il controesempio scrive il valore (`k = colore.verde`).
- **Stringhe, float, date, contenitori, oggetti:** solo il **genere** o la **classe**: abbastanza per
  `type of x`, non per il valore. `s.Len` di una stringa è un intero non negativo sconosciuto.
- **Operatori sui generi:** con operandi di genere noto `verify` ripete le regole dell'interprete.
  `float` con `float` o `int` in `+ - * /`, nel meno unario e nei confronti dà un float (o un bool)
  senza `operand` né `overflow`; `str + str` dà una stringa; i confronti fra stringhe, fra `date` e
  `datetime` (in ogni ordine) e fra due `clocktime` sono definiti. Il resto è un errore certo
  (`operand refuted`): `div`/`mod` con un float, `str + 1`, `-s` su una stringa, `d + 1` su una data,
  un `clocktime` confrontato con una data, `1.5 = "a"`. Un operando che può essere nil resta un
  `operand` da dimostrare.
- **Attributi:** `o.x`, con `o` un'istanza di una classe del modulo, è un valore del **tipo
  dichiarato** di `x` (nil compreso), su qualunque ricevente: una derivata può solo restringerlo con `redef`, quindi in
  lettura il tipo della base vale sempre. In scrittura no: `p.x := v`, `x := v` in un metodo della base compreso, deve andare bene
  anche per le derivate note che lo restringono, altrimenti è `type of x not proved` con `reason: Uomo.x is Uomo`. In un metodo il nome nudo `x` è `this.x`. Un attributo `T!` non è
  nil, perché la costruzione lo controlla (`value of C.x`): su un'istanza costruita qui (`var punto p := punto()`) è un fatto, altrimenti un'ipotesi
  (`proved assuming attributes`, sezione 4). Fanno eccezione gli attributi
  dentro un `with` di classe, e quelli di `this` in `Init` finché non sono assegnati: leggerli è un obbligo `use of x`.
- **Marchi e congelamento dei contenitori:** un letterale scritto in uno slot `array[T]`/`dict[T]`
  (un `var`, un parametro alla chiamata, un attributo) è marcato **esattamente** con quel tipo, come
  fa l'interprete; anche un costruttore tipizzato (`array[int](1, 2)`), `d.Keys()` (`array[str]`),
  `Values()`/`ToArray()` (`array[any]`) e `Clone()` (lo stesso marchio, mai congelato). Uno scritto
  con un marchio esatto è confutabile (`type of element refuted`). Un contenitore letto da uno slot
  tipizzato (un parametro, un attributo, una variabile dopo una chiamata) ha un marchio che è il tipo
  dello slot o un suo sottotipo: è `refuted` solo se il valore non entra nemmeno nel tipo dello slot,
  altrimenti `proved assuming containers`. Un `var any a := [1]` resta aperto: nessun obbligo. Un
  `const` congela il valore e ciò che contiene (anche un altro nome dello stesso oggetto: `const
  array[int] k := a` poi `a.Append(2)` è `modifiable refuted`); un oggetto costruito qui (un letterale,
  `C()`, `Clone()`) non è congelato finché non passa da un `const`, una chiamata o un ciclo; un
  valore ricevuto da fuori non si sa (`proved assuming containers`). Un elemento letto da un
  contenitore marcato ha il tipo dei suoi elementi.
- **Oggetti che possono delegare** (`docs/classi in cpl2.md` 6.1): un parametro `Finestra! p` può essere un decoratore di un altro
  oggetto, anche di una classe che `verify` non legge. Quindi dopo la scrittura di un altro oggetto, di un contenitore o di una
  variabile di modulo, e dopo una chiamata, il valore di `p.x` non si conosce più. Restano quelli di `this` e degli oggetti costruiti
  lì, se la loro classe ha l'attributo di suo.

  Un attributo inoltrato di un'istanza esatta è quello del delegato: dopo `var Nudo d := Nudo(c)` e `c.saldo := 5`, `d.saldo = 5` è
  `proved`. Se la classe scrive `get_saldo` se ne conosce solo il tipo. Un metodo inoltrato è una chiamata sconosciuta.
- **`get_x` e `set_x` al posto di un attributo inoltrato:** chi legge `p.x` suppone che la lettura non cambi niente, e chi lo scrive
  che non cambino le variabili del modulo. Dove un decoratore scrive l'accessore, `verify` controlla la supposizione con gli obblighi
  `get_x changes nothing visible` e `set_x changes no module variable`: `proved`, oppure `not proved` con il motivo (`reason: it
  changes letture`). Mai `refuted`, perché il programma non si ferma. Un attributo `local` (un risultato salvato) si può scrivere.

```cpl2
proc p(array[int]! a)
  a.Append(5)              -- modifiable e type of element proved assuming containers
  a.Append("z")            -- type of element refuted
end
proc q()
  const array[array[int]] m := [[1]]
  m[0][0] := 2             -- modifiable refuted
end
```

```
$ ./cpl2-verify --all cs
cs:2: modifiable proved assuming containers
cs:2: type of element proved assuming containers
cs:3: modifiable proved assuming containers
cs:3: type of element refuted
  found str, expected int
  counterexample: a = <other value>
cs:7: index proved
cs:7: index not proved
cs:7: modifiable refuted
cs:7: type of element proved assuming containers
verify: 5 proved (4 assuming containers), 2 refuted, 1 not proved
```

- **Valori degli attributi:** il valore di un attributo dipende dall'oggetto e dallo stato. Dopo una
  scrittura `this.n := 3` (o `n := 3`) in un metodo, `n` vale 3; due letture dello stesso attributo
  senza scritture né chiamate in mezzo sono uguali; scrivere un altro attributo, un altro oggetto o un
  contenitore non cambia niente altro, e una scrittura di attributo non cambia le lunghezze dei
  contenitori. Sono **precise** solo le scritture su `this` in un metodo e su un'istanza costruita qui
  di una classe senza invarianti, di un attributo non protetto da uno stato: le altre (`p.n := 3` su un
  parametro) possono eseguire codice (un invariante, anche di una derivata di un altro modulo, una
  condizione di stato) e contano come una chiamata sconosciuta. Una **chiamata risolta** rende sconosciuti
  gli attributi con un nome che il codice chiamato può scrivere, su qualunque oggetto; gli altri restano.
  Una chiamata sconosciuta (un `any`, e in un metodo `q()` o `this.m()`) li rende sconosciuti tutti, come un
  ciclo. `C()` di una classe senza `Init` né valori iniziali dà
  un oggetto diverso da ogni altro, con gli attributi nil.
- **Attributi negli ingressi:** un attributo di un parametro o di `this` letto all'ingresso è un
  ingresso, e compare nel controesempio (`p.visite = nil`). Un attributo né `local` né `const` né
  protetto, di una classe senza invarianti, può avere qualunque valore del suo tipo (lo può scrivere
  chiunque), quindi un obbligo che ne dipende può essere `refuted`; con un invariante è al più `not
  proved`. In `Init` e negli inizializzatori `this` non è un ingresso qualunque. Due parametri possono
  essere lo stesso oggetto: nei controesempi gli oggetti si scrivono `<other value>`, e un aliasing si
  riconosce solo dai valori degli attributi.
- **Invarianti di classe:** gli invarianti di una classe del modulo (propri ed ereditati, nell'ordine
  in cui li controlla l'interprete) si valutano eseguendo le loro condizioni con `this` legato
  all'oggetto, come le condizioni degli stati. Sono l'obbligo `invariant of C` alla fine di ogni
  metodo non `local` (esclusi gli inizializzatori), alla fine di `Init`, sulla riga della costruzione per una
  classe senza un `Init` suo, e dopo una scrittura `o.x := v` fuori dai metodi di `o`. Su un oggetto che può
  essere di una classe derivata (un parametro) l'obbligo si può confutare (una derivata ha almeno gli
  invarianti di `C`) ma non dimostrare (può averne altri). All'ingresso di un metodo, e alla prima
  lettura di un attributo di un oggetto da fuori, l'invariante è un'ipotesi (`proved assuming
  attributes`): l'interprete lo garantisce a ogni chiamata da fuori, non a una chiamata da un altro
  metodo della stessa istanza. Un metodo ereditato si controlla con gli invarianti della classe in cui
  è scritto. Gli attributi di `this` all'ingresso di una classe con invarianti non sono qualunque, per
  questo un metodo che li rompe solo per certi valori resta `not proved`:

```
class Conto
  var int! saldo := 0
  invariant saldo >= 0

  proc versa(int! n)
    pre n > 0
    saldo := saldo + n
  end

  proc preleva(int! n)
    saldo := saldo - n
  end
end

proc chiudi(Conto! c)
  c.saldo := -1
end

proc nuovo()
  var Conto c := Conto()
  c.saldo := -1
end
```

```
$ ./cpl2-verify cc
cc:7: overflow not proved
  possible counterexample: n = 9223372036854775807, this.saldo = 1
cc:11: overflow not proved
  possible counterexample: n = -1, this.saldo = 9223372036854775807
cc:12: invariant of Conto not proved
  possible counterexample: n = 1, this.saldo = 0
cc:16: invariant of Conto refuted
  counterexample: c = <other value>, c.saldo = 0
cc:21: invariant of Conto refuted
verify: 11 proved (2 assuming attributes, 1 assuming containers), 2 refuted, 3 not proved
```

  Con `--all` compare anche `cc:8: invariant of Conto proved assuming attributes`: `versa` conserva
  l'invariante se all'ingresso valeva.

```
import math

class punto
  var float! x := 0.0, y := 0.0
  var int visite

  proc visita()
    visite := 1
    assert visite = 1
  end
end

func float! distanza(punto! a, punto! b)
  result := math.Hypot(a.x - b.x, a.y - b.y)
end

proc conta(punto! p)
  ? p.visite + 1
end
```

```
$ ./cpl2-verify --all at
at:9: assert proved
at:11: class punto proved
at:14: operand proved assuming attributes
at:14: operand proved assuming attributes
at:18: operand refuted
  counterexample: p = <other value>, p.visite = nil
at:18: overflow refuted
  counterexample: p = <other value>, p.visite = 9223372036854775807
verify: 4 proved (2 assuming attributes), 2 refuted, 0 not proved
```

Gli argomenti di `math.Hypot` sono differenze di float, quindi float non nil: nessun obbligo. Alla riga
18 basta un punto con `visite` nil (`p.visite := nil` è permesso: `int` ammette nil), o con il massimo
intero.
- **Lunghezze e chiavi:** un array, una tupla o un dict ha una **lunghezza simbolica**, la stessa
  finché nessuna chiamata può aver cambiato gli oggetti: `a.Len` è quella, e `a[i]` la confronta con
  `i`. Un letterale ha la lunghezza dei suoi elementi, una tupla `tuple[int, str]` due posizioni;
  `Append`/`Insert` la aumentano di 1, `Remove` la diminuisce, `Clear` la azzera, `Sort` la lascia uguale; scrivere `a[i]` non
  la cambia. Per i dict, `d.Has(k)` e una scrittura `d[k] := v` dicono che la chiave c'è; un dict
  scritto nel codice con chiavi costanti sa quali ha. L'obbligo `index` è `refuted` quando un indice
  è certamente fuori per qualche ingresso (negativo, non intero, oltre un letterale o una lunghezza
  in ingresso), `key` solo su un letterale a cui manca la chiave; altrimenti `not proved`.

```
proc p(array[int]! a, int! i, dict[int]! d, str! k)
  if i >= 0 and i < a.Len
    ? a[i]
  end
  ? a[i]
  if d.Has(k)
    ? d[k]
  end
  ? d[k]
  var array[int] b := []
  b.Append(7)
  ? b[0], b[1]
end
```

```
$ ./cpl2-verify ind
ind:5: index refuted
  counterexample: a = <other value>, i = 0, d = <other value>, k = <other value>
ind:9: key not proved
  possible counterexample: a = <other value>, i = 0, d = <other value>, k = <other value>
ind:12: index refuted
  counterexample: a = <other value>, i = 0, d = <other value>, k = <other value>
verify: 3 proved, 2 refuted, 1 not proved
```

Alla riga 5 basta un array vuoto; le righe 3, 7 e `b[0]` sono dimostrate. Su array, tuple e dict
l'indicizzazione non esegue codice, quindi non rende arbitrarie le variabili del modulo (su
un'istanza con `Slice` sì).
- **Classi:** la gerarchia del modulo (basi e conformità). Un'istanza creata con `C()` è esattamente
  `C`; un parametro `C` è `C` o una derivata.
- **Generici:** un parametro di tipo è sconosciuto; i parametri valore `int`/`bool` di una classe, nei
  suoi metodi, sono un ingresso del loro tipo; le istanziazioni scritte con letterali
  (`vector[int, 10]`) sono note, così `var vector[int,10] v := vector[int,20]()` è `refuted`.

---

**Attributi delle classi importate.** Di un attributo di una classe di un altro modulo, o ereditato da una sua classe, `verify` conosce il **tipo**
dichiarato, non il valore:

```
import tui
class Saluto(tui.Window)
  var tui.Field! nome := tui.Field(12)
  proc conferma()
    var str s := "Ciao " + nome.text        -- operand proved assuming attributes, type of s proved
    nome.text := "Ada"
    assert nome.text = "Ada"                -- not proved: dopo una scrittura si sa solo che è un str!
  end
end
```

Leggerlo non conta come codice sconosciuto, e due letture senza niente in mezzo danno lo stesso valore: dopo `if c.n <> nil`, `c.n` non è nil. Scriverlo dà
l'obbligo `type of text`, poi vale come una chiamata a codice che non si vede. Un `T!` non è nil per ipotesi, come per gli attributi del modulo.

### 5.6 Func pure e leggi

**Una func pura è una funzione dei suoi argomenti.** Una chiamata risolta di una func `pure` del
modulo con risultato `int`, `int!`, `bool` o `bool!` non dà un valore qualunque, ma *il* valore della
func per quegli argomenti: due chiamate con gli stessi argomenti hanno lo stesso risultato. Lo stesso
vale chiamando un valore del tipo di un'astratta `pure` (con l'implementazione come argomento in più).
È un fatto, non un'ipotesi: l'esito resta `proved`. Se un parametro non è `int` o `bool` (un oggetto,
un contenitore), conta anche lo **stato**: ogni effetto (una scrittura in un oggetto, una chiamata,
anche di una func pura, che può modificare gli oggetti ricevuti) lo cambia, e dopo la stessa chiamata
può dare un altro risultato. Un oggetto conta per la sua identità, non per il contenuto.

**Le leggi come ipotesi.** Le leggi a una riga (`docs/leggi in cpl2.md`) delle func e delle astratte
pure del modulo sono **ipotesi**: per ogni chiamata del soggetto nell'unità, `verify` lega i parametri
della legge agli argomenti e assume che l'espressione della legge sia vera, se gli argomenti sono dei
tipi dei parametri della legge (con le regole di `is`: `int` non contiene `nil`) e l'espressione si
valuta senza errori. Un obbligo si prova prima senza le leggi; se non basta, con le leggi, e allora
l'esito è `proved assuming laws` e il riepilogo le conta a parte:

```
func int distanza(int a, int b) pure abstract
law distanza.simmetria(int a, int b) distanza(a, b) = distanza(b, a)

func int! resto(int! x) pure
  result := x mod 7
end

proc p(distanza d, int! x, int! y, int z)
  assert resto(x) = resto(x)
  assert d(x, y) = d(y, x)
  assert d(z, y) = d(y, z)
end
```

```
$ ./cpl2-verify --all m
m:9: assert proved
m:10: operand proved
m:10: assert proved assuming laws
m:11: operand proved
m:11: assert not proved
  possible counterexample: d = <other value>, x = -9223372036854774572, y = -9223372036854768089, z = nil
verify: 4 proved (1 assuming laws), 0 refuted, 1 not proved
```

La riga 11 resta aperta: `z` può essere `nil`, e la legge vale solo per gli `int`. Il controesempio di
un obbligo non dimostrato viene dalla query con le leggi, quindi le rispetta. Anche una chiamata
diretta di un'implementazione (`manhattan(x, y)` con `func int manhattan(...) <distanza> pure`) usa le
leggi della sua astratta.

Quali leggi: a una riga, di una func o astratta pura con risultato `int`/`bool`, con parametri `int`,
`bool`, `any` o classi del modulo, in cui una chiamata del soggetto ha come argomenti parametri della
legge che li coprono tutti (`distanza(a, b)` lega `a` e `b`; in `distanza(a, c) <= distanza(a, b) +
distanza(b, c)` nessuna chiamata li lega tutti e tre). Le altre restano test; `VERIFY_UNITA=1` le
elenca con il motivo (sezione 7). Una legge falsa rende "dimostrato" quello che ne dipende, come un
`assume` falso: per questo l'esito lo dice.

## 6. Come aiutare `verify`

- **`T!` invece di `T`.** I tipi senza `!` ammettono `nil`, e un `int` che può essere `nil` rende ogni
  aritmetica un possibile errore `operand`. Molti `refuted` spariscono dichiarando `int!`.
- **`pre` per gli ingressi.** Diventano ipotesi nel corpo e obblighi in ogni chiamata.
- **`post` per le funzioni chiamate.** Dopo una chiamata risolta `verify` conosce del risultato solo il
  tipo e i `post`.
- **`--no-overflow`** quando gli overflow non interessano o non si possono escludere (sezione 1):
  restano tutti gli altri obblighi.
- **`assume` per i fatti esterni** che `verify` non può conoscere (i limiti di un dato letto da un
  file). Con prudenza: un `assume` falso rende "dimostrato" quello che segue.
- **Chiamate risolvibili.** Funzioni del modulo e dei moduli importati, metodi su un'istanza costruita
  nella stessa funzione, generiche con gli argomenti di tipo scritti, senza spread: sono le chiamate di
  cui `verify` usa i contratti (sezione 5.4).
- **Leggi per le func pure.** Di una chiamata `verify` non conosce il risultato; una legge a una riga
  (`law distanza.simmetria(...)`) gli dice una proprietà, segnalata con `proved assuming laws`.
- **Meno stato condiviso.** Una variabile del modulo che le funzioni scrivono diventa sconosciuta a
  ogni chiamata; una costante (`const`) o una variabile stabile no.

---

## 7. Diagnosi

`VERIFY_UNITA=1 ./cpl2-verify m` elenca su stderr le unità trovate, con l'intervallo del p-code, la testa
(`pre` e salvataggi di `old`) e la coda (`post`):

```
func quadrato [3,23) testa [8,15) coda [22,22)
proc usa [24,36) testa [29,29) coda [35,35)
```

Prima delle unità elenca le leggi del modulo, usate come ipotesi o no (con il motivo):

```
law distanza.simmetria: used (2 patterns)
law piu.commuta: not used: not a one-line law
```

I controesempi dipendono dalla versione del risolutore: un'altra versione di `z3` può dare valori
diversi con gli stessi esiti.

---

## 8. Cosa non c'è ancora

L'elenco completo, con esempi, di quello che `verify` non controlla ancora rispetto all'interprete
(con `-c`) è nel file di nota `verify.cpl`. In breve:

- **Invarianti:** gli invarianti di classe delle classi generiche e di altri moduli (dopo `q.C()`,
  la scrittura di un attributo, una chiamata); un metodo
  ereditato non si controlla con gli invarianti della derivata; le scritture attraverso `@x` o in
  contenitori condivisi; gli invarianti di un `repeat` e quelli con un quantificatore non diventano
  ipotesi in testa al ciclo.
- **`Done`:** una chiamata `o.Done()` è opaca (la seconda volta il corpo non gira), quindi i suoi `post` non diventano ipotesi; un `Done` che
  confronta con `=` una variabile del modulo conta come codice sconosciuto (`verify` in un metodo non ne conosce il tipo).
- **Eventi:** il `pre` di un evento di un altro modulo per chi lo osserva; che la condizione di `until` è falsa all'inizio di un osservatore; un
  evento che si emette da solo senza fine; gli osservatori nei moduli non letti.
- **Generatori:** l'errore `the generator is running`; `Next` dopo un ciclo o un `Close` in un solo ramo resta `not proved`; un generatore
  tenuto in un attributo, in un contenitore o ricevuto come parametro (si sa solo il tipo degli elementi).
- **Thread:** gli `own` e i `Join` dentro un `own` attraverso le chiamate; l'uso di un valore ceduto (il suo contenuto è solo sconosciuto); le attese senza
  fine; quello che può fare solo il thread principale (`term`, `ipc`, `import`).
- **Quantificatori** come formule per il risolutore, e i predicati di libreria (`Sorted`,
  `Permutation`...).
- **Contenitori:** il valore degli elementi, gli indici multipli (`m[i, j]`), la lunghezza di un dict
  dopo `Remove`/`Clear`, la lunghezza di una copia `Clone()`; il marchio di un letterale scritto in
  uno slot di un'unione (`array[int]|str`) o passato a una chiamata non risolta; il congelamento di un
  contenitore dentro un'istanza congelata; `COMPR_APPEND`, `MULTISTORESLICE` e le scritture attraverso
  `@x`.
- **Valori** di stringhe, float, date e contenitori (di un float si sa solo che è un float); gli
  attributi delle classi generiche, quelli delle classi di altri moduli (se ne sa solo il tipo, sezione 5.5), quelli di tipo `with`, `C.x` letto dalla classe,
  le scritture di attributi attraverso `@x`; i tipi `with` dentro unioni e contenitori, di altri
  moduli, i predicati che leggono nomi locali (l'interprete dà `name not found`, `verify` `not
  proved`); gli enum di una classe generica;
  quale alternativa di un'unione marca un contenitore; il valore di una costante del
  modulo che non è un letterale (`const int k := f()`, un contenitore, un'istanza).
- **Built-in:** i built-in chiamati con spread, presi con `from` o da una variabile; la
  validità UTF-8 delle stringhe, la fine di un
  file e gli errori del disco (`Open: cannot open ...`); lo stato di un file, di un socket o di uno `Zip` tenuto in un contenitore, e quello di ogni
  file o socket in un programma che usa `Retrieve`; le chiavi di un dict scritto nel codice.
- **Moduli:** le generiche, gli stati e gli invarianti delle classi di altri moduli; il valore degli
  attributi delle loro istanze; una classe di un modulo che deriva da una di
  un altro (`not proved`); i moduli importati da un modulo letto non si verificano.
- **Delega:** una classe con un'interfaccia o un delegato di un altro modulo (`class C not proved`, i suoi membri inoltrati sono
  sconosciuti); il corpo e i contratti dei metodi inoltrati; gli invarianti del decoratore dopo una chiamata o una scrittura inoltrata.
- **Contratti ereditati** da una classe di un altro modulo, dei metodi generici, con argomenti `@` o variadici.
- **Chiamate** ai metodi su un ricevente che può essere di una classe derivata: il corpo non si usa, quindi non si sa che cosa
  altro modificano (gli argomenti e i contratti sì, sezione 5.4). Ai costruttori con lo spread o di un altro modulo con `Init`, al template di una generica quando
  i tipi dedotti non sono esatti (un parametro di una classe base, un array letto da uno slot `any`)
  o gli argomenti sono per nome (con i tipi scritti, `f[int](k := 1)`, si risolve), alle generiche con parametri valore e ai metodi generici: restano opache.
  I vincoli dei metodi generici, delle generiche di altri moduli e quelli scritti nei tipi dei
  parametri non si controllano; l'inferenza attraverso `array[T]` o `pila[T]` non deduce niente. Le referenze `@x` verso una
  func di un altro modulo non si risolvono; il tipo di una referenza con una classe di un altro
  modulo, un'unione o un tipo `with` non si decide (`arguments of f not proved`); un `@x` a un
  parametro che il corpo ripassa con `@` rende la variabile sconosciuta.
- **Astratte:** la chiamata di un valore di cui si sa solo il tipo astratto (un parametro `t1 f`), di
  un metodo astratto su `this` o su un ricevente non esatto, `inherited` verso un metodo astratto: non
  danno l'obbligo `implementation of f`.
- **Leggi:** le leggi con il corpo, quelle delle classi, delle generiche (`law [T] cmp.x`) e dei metodi, i soggetti con un risultato che
  non è `int`/`bool`, le leggi in cui nessuna chiamata del soggetto lega tutti i parametri; dimostrare
  le leggi (`verify` non conosce il risultato esatto di una chiamata). Le istanze si fanno in due giri.
- **Nomi con il punto:** i membri delle classi generiche e di altri moduli, le istanze rese costanti
  da `const`.
- **Stati delle classi** generiche e di altri moduli; `refuted` di `state of C.m` su un ricevente che
  può essere di una derivata; le condizioni che chiamano metodi opachi.
- **Ottimizzazione:** togliere dal `.pcd` i controlli dimostrati. Il formato esiste (`CALL <n> V`), ma
  `verify` non riscrive ancora niente.
