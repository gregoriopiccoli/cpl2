# Le eccezioni in cpl2

Questo manuale descrive le eccezioni di cpl2: `try`/`catch`/`finally`, `raise`, il tipo `error`, gli
errori a runtime e come si propagano.

Ogni esempio è stato eseguito: gli output e i messaggi riportati sono quelli reali.

---

## 1. Panoramica

```
try
  <istruzioni>
catch (T1 e)
  <istruzioni>
catch (T2 e)
  <istruzioni>
finally
  <istruzioni>
end
```

| costrutto | significato |
|---|---|
| `try ... end` | esegue il corpo; se parte un'eccezione cerca un `catch` adatto |
| `catch (T e)` | prende le eccezioni il cui valore appartiene al tipo `T`, con la variabile `e` |
| `catch (error e)` | prende **qualunque** eccezione, come oggetto `error` |
| `finally` | gira **sempre** alla fine, con o senza eccezione |
| `raise(v)` | lancia il valore `v`, di qualunque tipo |
| `raise(v, msg)` | lancia `v` con un messaggio |
| `raise` | dentro un `catch`, rilancia l'eccezione che si sta trattando |

- **Almeno un ramo.** Un `try` ha almeno un `catch` o il `finally`; senza nessuno dei due è un errore
  di compilazione: `'try' needs a catch or a finally`.
- **Un solo meccanismo.** Gli errori a runtime (divisione per zero, indice fuori range, tipo sbagliato
  con `-c`, `pre` falso con `-c` o `--contracts`, ...) e i valori lanciati con `raise` sono **la stessa cosa**: tutti si
  prendono con `try`/`catch`.

---

## 2. Prendere un errore a runtime

```
try
  ? 1 div 0
catch (error e)
  ? "preso: ", e.Message()
  ? e.Value(), " ", e.Module(), " ", e.Line()
end
```

Output:

```
preso: integer division by zero
nil m 2
```

Un errore a runtime non ha un valore (`Value()` è `nil`): si riconosce dal messaggio. `catch (error e)` è
il solo modo di prenderlo.

---

## 3. Lanciare: `raise`

Si può lanciare **qualunque valore**: un intero, una stringa, un'istanza di una classe, ...

```
func float radice(float x)
  if x < 0
    raise("numero negativo")
  end
  result := x
end
try
  ? radice(-1)
catch (str s)
  ? "str: ", s            -- str: numero negativo
end
```

- **`raise(v)`.** Il messaggio è il valore stampato (`print()` di `v`). La posizione (modulo e riga) è
  quella del `raise`.
- **`raise(v, msg)`.** Lancia `v` con il messaggio `msg`:

  ```
  try
    raise(404, "non trovato")
  catch (error e)
    ? e.Value(), " | ", e.Message(), " | ", e      -- 404 | non trovato | non trovato
  end
  try
    raise(404, "non trovato")
  catch (int codice)
    ? "codice ", codice                             -- codice 404
  end
  ```

- **`raise(e)` con un `error`** (sezione 6) lo rilancia **invariato**, con la posizione originale.
- **`raise` è una parola riservata.** Si scrive come una chiamata, ma è un'istruzione del linguaggio.

---

## 4. Scegliere il `catch`: il tipo

Il `catch (T e)` prende l'eccezione se **il valore lanciato appartiene a `T`**, con le regole di `is`:

- `catch (int n)` prende `raise(5)`;
- `catch (str s)` prende `raise("x")`;
- `catch (Base b)` prende un'istanza di `Base`, **di una sua derivata** e di una classe conforme
  (`<Base>`);
- `catch (any x)` prende ogni valore lanciato con `raise`. Per `is`, `nil` appartiene solo ad `any`;
- `catch (error e)` prende **tutto**, anche gli errori a runtime, e `e` è l'oggetto `error`, non il
  valore.

```
class ErroreRete
  var int codice
  proc Init(int codice)
    this.codice := codice
  end
end
class Timeout(ErroreRete)
end
try
  raise(Timeout(504))
catch (ErroreRete er)
  ? "rete ", er.codice, " ", (er is Timeout)      -- rete 504 true
end
```

**Il primo `catch` che combacia vince**, nell'ordine del testo: i tipi più specifici vanno prima.

```
try
  raise(5)
catch (str s)
  ? "str"
catch (int n)
  ? "int ", n          -- questo
catch (any x)
  ? "any"
end
```

**Una gerarchia di classi** è il modo naturale di definire le proprie eccezioni, perché un `catch`
sulla base le prende tutte.

### 4.1 Nessun `catch` adatto

Se nessun `catch` combacia, l'eccezione **continua a salire**: esce dal `try` (dopo il `finally`, se
c'è), dalla funzione, e così via fino al `try` più vicino che la prende. Se nessuno la prende, il
programma si ferma con una riga sullo standard error e il codice di uscita 1:

```
try
  raise(5)
catch (str s)
  ? "no"
end
-- stderr: m:2: 5        (modulo, riga del raise, messaggio)
```

---

## 5. La variabile del `catch`

- **Visibilità.** `e` esiste **solo nel corpo del suo `catch`**. Dopo l'`end` non c'è più (`e name not
  found`), e una `var e` successiva è ammessa.
- **Nessun conflitto.** Un `catch (T e)` con `e` già dichiarato prima, nello stesso corpo o nel
  modulo, è l'errore di compilazione `name 'e' is already declared outside this block`.
- **Nei cicli.** Un `try` in un ciclo dichiara la variabile da capo a ogni giro.
- **Tipo.** Ha il tipo scritto nel `catch`: `catch (int n)` dà un `int`.

---

## 6. Il tipo `error`

Ogni eccezione in volo è un oggetto **`error`**, predefinito. È quello che riceve `catch (error e)`:

| metodo | valore |
|---|---|
| `e.Value()` | il valore lanciato; `nil` per un errore a runtime (e per `raise(nil)`) |
| `e.Message()` | il messaggio: quello dell'errore a runtime, il `msg` di `raise(v, msg)`, o `v` stampato |
| `e.Module()` | il modulo in cui l'eccezione è partita |
| `e.Line()` | la riga in cui è partita |

Un `error` stampato (`? e`) è il suo messaggio, e `(e is error)` è `true`.

Rilanciare un `error` con `raise(e)` conserva **modulo e riga d'origine**. È il modo di aggiungere
qualcosa (un log, una pulizia) senza perdere la posizione dell'errore:

```
func int origine()
  result := 1 div 0          -- riga 31
end
try
  try
    ? origine()
  catch (error e)
    raise(e)
  end
catch (error e2)
  ? "riga originale ", e2.Line()     -- riga originale 31
end
```

---

## 7. Rilanciare: `raise` senza valore

Dentro un `catch`, `raise` da solo rilancia l'eccezione che si sta trattando, così com'è:

```
try
  try
    raise(7)
  catch (int n)
    ? "registro ", n
    raise
  end
catch (int m)
  ? "rilanciato ", m
end
```

Output:

```
registro 7
rilanciato 7
```

Fuori da un `catch` è un errore di compilazione: `'raise' without a value outside a catch`.

---

## 8. `finally`

Il corpo del `finally` gira **sempre**, una volta, alla fine del `try`:

| come finisce il `try` | cosa succede |
|---|---|
| il corpo finisce normalmente | gira il `finally`, poi si continua dopo l'`end` |
| un'eccezione presa da un `catch` | gira il `catch`, poi il `finally`, poi si continua |
| un'eccezione non presa | gira il `finally`, poi l'eccezione continua a salire |
| un errore dentro un `catch` | gira il `finally`, poi sale il **nuovo** errore |
| un errore dentro il `finally` | sale il **nuovo** errore, quello di prima si perde |

```
try
  try
    raise(1)
  catch (int n)
    raise("dal catch")
  finally
    ? "finally gira comunque"
  end
catch (str s)
  ? s
end
```

Output:

```
finally gira comunque
dal catch
```

Il `finally` è il posto per rilasciare le risorse, per esempio chiudere un `file.File` (che comunque si
chiude da solo quando il GC lo raccoglie).

---

## 9. Che cosa resta dopo un'eccezione

- **Gli effetti restano.** Le istruzioni eseguite prima dell'errore **restano fatte**: non c'è
  annullamento.

  ```
  var array[int] log := []
  try
    log.Append(1)
    log.Append(2)
    raise("stop")
    log.Append(3)
  catch (str s)
  end
  ? log            -- [1,2]
  ```

- **Interruzione.** Un'eccezione interrompe a ogni livello: cicli `for`/`for each`, chiamate annidate,
  ricorsione, costruttori. Nei costruttori, se un inizializzatore o `Init` falliscono, l'istanza non
  viene restituita.
- **Contratti.** Un'eccezione che esce da una funzione **salta i suoi `post`**: la funzione non ha
  garantito niente.

  ```
  func int f(int! x)
    post result > 0
    result := 1
    raise("x")
  end
  -- try ... ? f(1) ... catch (str s): prende "x", il post non viene controllato
  ```

---

## 10. Eccezioni e controllo del flusso

In cpl2 non esistono `return` e `break`, per scelta: un corpo finisce arrivando alla fine **o con
un'eccezione**. Le eccezioni non sono però un sostituto di `break`. Per uscire presto da un ciclo si usa
la condizione del ciclo (un `while` con un flag) o un quantificatore (`exists`), e `raise` resta per i
casi eccezionali.

Un esempio d'uso ragionevole: saltare i dati non validi senza fermarsi.

```
func int conta(array[any] a)
  result := 0
  for each any v in a
    try
      result := result + v
    catch (error e)
      ? "salto ", v
    end
  end
end
? conta([1, "a", 2])
```

Output:

```
salto a
3
```

---

## 11. Costo

Un `try` costa qualcosa solo quando lo si esegue. Il codice che non usa `try` non paga niente:
l'interprete gestisce le eccezioni con quelle del C++, senza controlli nelle istruzioni normali.

---

## 12. `verify` e le eccezioni

Per `verify` un `try` è approssimato:

- il corpo si verifica normalmente;
- i `catch` e il codice dopo il `finally` ripartono dallo stato all'ingresso del `try`, con tutte le
  variabili che il corpo scrive rese sconosciute.

Un errore a runtime evitato da un `try` è comunque segnalato come obbligo (`overflow`, `division by
zero`, ...): `verify` dimostra che l'errore **non può** capitare, non che è gestito.

---

## 13. Cosa non c'è ancora

- `catch (T e) with <condizione>`: un filtro sul `catch`.
- `catch` senza variabile.
- Lo stack trace: si conoscono solo il modulo e la riga d'origine.
- Costruire un `error` senza lanciarlo.
- `import`, `class`, `type`, `enum` dentro un `try` (non sono ammessi nel corpo).
