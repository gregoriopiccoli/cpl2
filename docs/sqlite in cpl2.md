# Database: la libreria `sqlite`

Con `import sqlite` un programma usa un database SQLite. La libreria è in `lib/sqlite.cpl`, con il suo C++ in `lib/sqlite.cpp`, e ha tre classi:

| classe | a che cosa serve |
|---|---|
| `DB` | dice com'è il database, e dà una connessione |
| `Connection` | esegue le frasi SQL |
| `ResultSet[T]` | le righe di una query, una alla volta, ognuna un oggetto di classe `T` |

Ogni blocco `cpl2` di questo manuale è un programma intero, seguito da quello che stampa.

## 1. Un primo esempio

```cpl2
import sqlite
class Cliente
  var str! codice := ""
  var str ragione
  var float sconto
end
var sqlite.DB! db := sqlite.DB()
var sqlite.Connection! c := db.Connect()
c.Exec("create table clienti (codice text not null primary key, ragione text, sconto real)")
c.Exec("insert into clienti values (?, ?, ?)", "A1", "D'Angelo", 12.5)
c.Exec("insert into clienti values (?, ?, ?)", "B2", "Bianchi", 3)
for each Cliente! k in c.Query[Cliente]("select * from clienti where sconto > ?", 4.0)
  ? k.codice, " ", k.ragione, " ", k.sconto
end
```

```
A1 D'Angelo 12.5
```

## 2. `DB`: il database

`sqlite.DB(file, readonly, timeout, foreign_keys)` descrive un database, senza aprirlo. Tutti i parametri hanno un default, e sono anche attributi che si possono cambiare prima di `Connect()`.

| parametro | default | che cosa dice |
|---|---|---|
| `file` | `":memory:"` | il file. Se non c'è si crea. `":memory:"` è un database in memoria |
| `readonly` | `false` | con `true` il file deve esistere e non si può modificare |
| `timeout` | `5000` | quanti millisecondi aspettare un database occupato da un altro |
| `foreign_keys` | `true` | le chiavi esterne si rispettano. SQLite da solo le ignora |

`Connect()` apre una connessione nuova. Se non riesce è un errore: `cannot open manca.db: unable to open database file`. Con `":memory:"` ogni connessione ha un database vuoto tutto suo.

## 3. `Connection`: le frasi

- **`Query[T](sql, valori...)`** dà le righe (capitolo 4). Il tipo fra parentesi quadre si scrive sempre.
- **`Exec(sql, valori...)`** esegue una frase e dà il numero di righe cambiate, `0` per una `create table`.
- **`Uses(sql)`** dice che cosa tocca una frase, senza eseguirla.
- **`Close()`** chiude la connessione, e con lei i suoi `ResultSet`. Se non la si chiama ci pensa cpl2 quando la connessione non serve più.

**I valori** vanno al posto dei `?`, mai dentro il testo della frase: così un apice in un nome non dà fastidio e nessuno può infilare SQL in un campo. Si passano `int`, `float`, `bool`
(salvato come `0` o `1`), `str`, `date`, `datetime`, `clocktime` (salvati come testo) e `nil` (`NULL`). Il loro numero è controllato sempre: `the statement has 3 parameters, got 1`.

Le transazioni si scrivono in SQL:

```cpl2
import sqlite
var sqlite.Connection! c := sqlite.DB().Connect()
c.Exec("create table conti (nome text, saldo int check (saldo >= 0))")
c.Exec("insert into conti values ('a', 10), ('b', 0)")
proc sposta(int! quanto)
  c.Exec("begin")
  try
    c.Exec("update conti set saldo = saldo + ? where nome = 'b'", quanto)
    c.Exec("update conti set saldo = saldo - ? where nome = 'a'", quanto)
    c.Exec("commit")
  catch (error e)
    c.Exec("rollback")
    ? e
  end
end
sposta(4)
sposta(40)
? c.Query[dict[any]]("select saldo from conti where nome = 'b'").Next()["saldo"]
? c.Uses("update conti set saldo = 0 where nome = 'a'")
```

```
sqlite: CHECK constraint failed: saldo >= 0
4
[read conti.nome,update conti.saldo]
```

## 4. `ResultSet[T]`: le righe

Un `ResultSet[T]` è un `Iterable[T]` (`docs/classi in cpl2.md` 6.3): si mette direttamente in un `for each`, che ne scorre le righe che restano. Le righe si leggono quando servono: una query da milioni di righe
usa poca memoria, purché il programma non le tenga tutte.

| metodo | che cosa fa |
|---|---|
| `Eof()` | `true` se non ce ne sono altre |
| `Next()` | la prossima riga; dopo l'ultima è un errore |
| `Close()` | lascia le altre; dentro un `for each` lo fa finire |
| `Columns` | i nomi delle colonne |

Ogni riga è un **oggetto nuovo**: resta buona quando si passa alla successiva, e si può mettere in una lista.

```cpl2
import sqlite
class Numero
  var int! n := 0
  var int quadrato
  func bool! pari() pure
    result := n mod 2 = 0
  end
end
var sqlite.Connection! c := sqlite.DB().Connect()
const str! NUMERI := "with recursive x(i) as (select 1 union all select i + 1 from x where i < 5) select i as n, i * i as quadrato from x"
var sqlite.ResultSet[Numero]! r := c.Query[Numero](NUMERI)
var Numero! primo := r.Next()
while not r.Eof()
  var Numero! x := r.Next()
  if x.pari()
    ? x.n, " ", x.quadrato
  end
end
? primo.n, " ", r.Columns
var array[Numero]! tutti := [x for each Numero! x in c.Query[Numero](NUMERI)]
? tutti.Len
```

```
2 4
4 16
1 [n,quadrato]
5
```

### 4.1 Colonne e attributi

La colonna `x` va nell'attributo `x`, o in `set_x` se la classe ha quello. Maiuscole e minuscole contano.

- **Nomi diversi:** si rinomina la colonna, `select RAG_SOC as ragione`.
- **Una colonna senza attributo** è un errore già alla `Query`, anche se non ci sono righe. Per questo con `select *` il programma si ferma quando alla tabella si aggiunge una colonna: se
  non va bene, si scrivono le colonne che servono. È un errore anche la stessa colonna due volte.
- **Un attributo senza colonna** tiene il suo valore iniziale: la classe può avere altro.
- **La classe** si costruisce senza argomenti a ogni riga: il suo `Init` non deve volerne, e se c'è gira ogni volta.

### 4.2 I tipi

Un valore entra solo se sta nel tipo dell'attributo, **anche senza `-c`**. `NULL` è `nil`, quindi non entra in un `T!`. SQLite non ha tutti i tipi di cpl2, e questi si convertono:

| attributo | in SQLite |
|---|---|
| `bool` | un intero: `0` è `false`, gli altri `true` |
| `date` | `2026-12-29` |
| `datetime` | `2026-12-29 10:20:30`, anche con i millesimi o con la `T`; una data è la sua mezzanotte |
| `clocktime` | `10:20:30`, anche con i millesimi |
| `float` | anche un intero |

```cpl2
import sqlite
class Persona
  var str! nome := ""
  var date nato
  var bool attivo
end
var sqlite.Connection! c := sqlite.DB().Connect()
var Persona! p := c.Query[Persona]("select 'Anna' as nome, '1990-02-03' as nato, 1 as attivo").Next()
? p.nome, " ", p.nato.Year(), " ", p.attivo
proc prova(str! sql)
  try
    c.Query[Persona](sql).Next()
  catch (error e)
    ? e
  end
end
prova("select 'Anna' as nome, 3 as figli")
prova("select null as nome")
prova("select 'ieri' as nato")
```

```
Anna 1990 true
column 'figli': name 'figli' not found in istance of class persone.Persona (select 'Anna' as nome, 3 as figli)
column 'nome': nome: value nil is not compatible with type str! (select null as nome)
column 'nato': nato: value ieri is not compatible with type date (select 'ieri' as nato)
```

Gli errori sono segnalati con una riga di `sqlite.cpl`, non del programma: per questo il messaggio dice la colonna e la frase.

### 4.3 Senza una classe

`Query[dict[any]]` dà un dict per riga. Va bene per una query scritta dal programma o per un valore solo; un nome sbagliato però si scopre solo quando lo si legge.

```cpl2
import sqlite
var sqlite.Connection! c := sqlite.DB().Connect()
? c.Query[dict[any]]("select count(*) as n from sqlite_master").Next()["n"]
```

```
0
```

### 4.4 Quando si chiude

Letta l'ultima riga, la query si chiude da sola. Se ne restano, resta aperta finché non si chiama `Close()` o l'oggetto non è rilasciato, in un momento che non si può prevedere. Su un file
una query aperta può impedire a un altro di scrivere (`sqlite: database is locked`). Chi esce prima della fine la chiude:

```cpl2
import sqlite
var sqlite.Connection! c := sqlite.DB().Connect()
var sqlite.ResultSet[dict[any]]! r := c.Query[dict[any]]("select 1 as n union all select 2 union all select 3")
try
  ? r.Next()["n"]
finally
  r.Close()
end
? r.Eof()
```

```
1
true
```

Se nel ciclo si modifica la tabella che si sta leggendo, SQLite non dice se le righe nuove si vedranno: conviene raccogliere prima le righe in una lista.

## 5. Compilare la libreria

`make` la compila se trova il pacchetto di sviluppo di SQLite (`libsqlite3-dev` su Debian); altrimenti lo dice e va avanti, e `import sqlite` è `native library not found: .../sqlite.so`.
Chi usa un cpl2 già compilato ha bisogno solo della libreria normale. Su Windows non è mai stata provata.

## 6. `verify`

Nel corpo del ciclo la riga ha il tipo dichiarato, quindi `k.codice` è controllato come sempre. Le chiamate alla libreria no: `verify` non segue le classi generiche di altri moduli, e il `for each`
è `not proved`. Le colonne di una frase SQL non le conosce nessuno prima di aprire il database.

## 7. Cosa non c'è ancora

- Frasi preparate da rieseguire con altri valori, e una transazione come oggetto.
- I blob: leggerne uno è un errore.
- Altri database.
- Generare una classe da una tabella.
