#!/bin/sh
# prove di lib/sqlite (change libreria-sqlite). Uso: make && ./sqlite_test.sh [<interprete>]
# Senza lib/sqlite.so (manca il pacchetto di sviluppo di SQLite) non prova niente e lo dice. Le righe casuali vogliono python3
qui=$(cd "$(dirname "$0")" && pwd)
I=${1:-$qui/cpl2}; case $I in /*) ;; *) I=$PWD/$I;; esac
C=$qui/cpl2-comp
[ -e "$qui/lib/sqlite.so" ] || [ -e "$qui/lib/sqlite.dll" ] || { echo "sqlite_test: lib/sqlite.so not found: skipped" >&2; exit 0; }
tmp=$(mktemp -d) && cd "$tmp" || exit 2
trap 'rm -rf "$tmp"' EXIT
passati=0; falliti=0
uguale() { # uguale <nome> <atteso> <ottenuto>
  if [ "$2" = "$3" ]; then passati=$((passati+1))
  else falliti=$((falliti+1)); printf 'sqlite_test: FAIL %s\n--- expected\n%s\n--- got\n%s\n' "$1" "$2" "$3" >&2; fi
}
lancia() { "$C" $1.cpl && "$I" --path "$qui/lib" $2 $1 2>&1; }
cat > base.cpl <<'F'
import sqlite
enum colore rosso, blu
class Cliente
  var str! codice := ""
  var str ragione := "vuota"
  var float sconto
  var bool attivo
  var date nato
  var datetime visto
  var clocktime ora
  var int! altro := 9
  func str! chi()
    result := codice + "/" + Str(ragione)
  end
end
proc prova(any f, any a ...)
  try
    ? f(a!)
  catch (error e)
    ? "! ", e.Message()
  end
end
var sqlite.DB! d := sqlite.DB()
? d.file, " ", d.readonly, " ", d.timeout, " ", d.foreign_keys
var sqlite.Connection! c := d.Connect()
? c.Exec("create table clienti (codice text not null primary key, ragione text, sconto real, attivo int, nato text, visto text, ora text)")
? c.Exec("insert into clienti values (?, ?, ?, ?, ?, ?, ?)", "A1", "D'Angelo è", 12, true, #1990-02-03#, #2026-12-29 10:20:30#, #08:00#)
? c.Exec("insert into clienti values (?, ?, ?, ?, ?, ?, ?), ('C3', '', 1.5, 0, null, '2026-01-02T03:04:05.250', '10:11:12.013')", "B2", nil, nil, nil, nil, nil, nil)
? c.Exec("create table vuota (x int)"), " ", c.Exec("update clienti set sconto = 0 where codice = 'zz'"), " ", c.Exec("select * from clienti")
? "-- righe"
for each Cliente! k in c.Query[Cliente]("select * from clienti order by codice").Rows()
  ? k.chi(), " ", k.sconto, " ", k.attivo, " ", k.nato, " ", k.visto, " ", k.ora, " ", k.altro
end
var any r := c.Query[Cliente]("select codice, codice || '!' as ragione from clienti where codice > ? order by 1", "A1")
? r.Columns
var Cliente! a := r.Next(), b := r.Next()
? a.chi(), " ", b.chi(), " ", r.Eof()
prova(r.Next)
? "-- mescolare Next e Rows, Eof due volte"
r := c.Query[dict[any]]("select codice from clienti order by 1")
? r.Next()["codice"], " ", r.Eof(), " ", r.Eof()
for each dict[any]! k in r.Rows()
  ? k["codice"]
end
? "-- dict"
? c.Query[dict[any]]("select 1 as n, 2.5 as f, 'a' as s, null as z").Next()
? c.Query[dict[int]]("select 1 as n").Next()["n"]
? "-- errori di Query"
prova(c.Query[Cliente], "select codice, 1 as zz from clienti where 1 = 0")
prova(c.Query[Cliente], "select codice, 'x' as codice from clienti")
prova(c.Query[Cliente], "select 1 as chi")
prova(c.Query[Cliente], "select * from client")
prova(c.Query[Cliente], "select codice from clienti; select 2")
prova(c.Query[Cliente], "  -- niente")
prova(c.Query[Cliente], "delete from clienti")
prova(c.Query[Cliente], "select codice from clienti where codice = ?")
prova(c.Query[Cliente], "select codice from clienti where codice = ?", colore.rosso)
? c.Query[Cliente]("select codice from clienti where codice = 'A1'; -- commento").Next().chi()
? "-- errori di una riga"
prova(c.Query[Cliente]("select null as codice").Next)
prova(c.Query[Cliente]("select 'abc' as sconto").Next)
prova(c.Query[Cliente]("select '2026-02-30' as nato").Next)
prova(c.Query[Cliente]("select '2026-02-20 10:00:00' as nato").Next)
prova(c.Query[Cliente]("select x'01' as ragione").Next)
r := c.Query[Cliente]("select 1 as codice union all select 'buona'")
prova(r.Next)
? r.Next().chi()
r := c.Query[dict[any]]("select 1 as n union all select abs(-9223372036854775807 - 1)")
? r.Next()["n"]
prova(r.Next)
prova(r.Next)
? "-- vincoli, transazioni"
prova(c.Exec, "insert into clienti (codice) values ('A1')")
prova(c.Exec, "insert into clienti (codice) values (?)", "x", "y")
c.Exec("begin")
c.Exec("delete from clienti")
c.Exec("rollback")
? c.Query[dict[any]]("select count(*) as n from clienti").Next()["n"]
c.Exec("create table righe (codice text references clienti(codice))")
prova(c.Exec, "insert into righe values ('non c''e''')")
var sqlite.Connection! senza := sqlite.DB(foreign_keys := false).Connect()
senza.Exec("create table a (k int primary key)")
senza.Exec("create table b (k int references a(k))")
? senza.Exec("insert into b values (1)")
? "-- Uses"
? c.Uses("update clienti set sconto = sconto + 1 where codice = ?")
prova(c.Uses, "select * from client")
? "-- modificare durante la lettura"
var int n := 0
for each Cliente! k in c.Query[Cliente]("select codice from clienti order by codice").Rows()
  c.Exec("update clienti set ragione = ? where codice = ?", "r" + Str(n), k.codice)
  n := n + 1
end
? [x["ragione"] for each dict[any]! x in c.Query[dict[any]]("select ragione from clienti order by codice").Rows()]
? "-- chiusure"
r := c.Query[Cliente]("select codice from clienti")
r.Next()
r.Close()
r.Close()
? r.Eof()
r := c.Query[Cliente]("select codice from clienti")
r.Next()
var any g := c.Query[Cliente]("select codice from clienti").Rows()
g.Next()
c.Close()
c.Close()
prova(r.Next)
prova(r.Eof)
prova(g.Next)
r.Close()
prova(c.Query[Cliente], "select 1 as codice")
prova(c.Exec, "select 1")
F
cat > base.out <<'F'
:memory: false 5000 true
0
1
2
0 0 0
-- righe
A1/D'Angelo è 12.0 true 1990-02-03 2026-12-29 10:20:30 08:00:00 9
B2/nil nil nil nil nil nil 9
C3/ 1.5 false nil 2026-01-02 03:04:05.250 10:11:12.013 9
[codice,ragione]
B2/B2! C3/C3! true
! Next: no more rows (select codice, codice || '!' as ragione from clienti where codice > ? order by 1)
-- mescolare Next e Rows, Eof due volte
A1 false false
B2
C3
-- dict
DICT
1
-- errori di Query
! column 'zz': name 'zz' not found in istance of class base.Cliente (select codice, 1 as zz from clienti where 1 = 0)
! column 'codice': it appears twice, use 'as' (select codice, 'x' as codice from clienti)
! column 'chi': chi is not an attribute of base.Cliente (select 1 as chi)
! sqlite: no such table: client
! sqlite: only one statement at a time
! sqlite: empty statement
! the statement gives no rows, use Exec (delete from clienti)
! the statement has 1 parameters, got 0
! parameter 1 cannot be saved: colore.rosso
A1/vuota
-- errori di una riga
! column 'codice': codice: value nil is not compatible with type str! (select null as codice)
! column 'sconto': sconto: value abc is not compatible with type float (select 'abc' as sconto)
! column 'nato': nato: value 2026-02-30 is not compatible with type date (select '2026-02-30' as nato)
! column 'nato': nato: value 2026-02-20 10:00:00 is not compatible with type date (select '2026-02-20 10:00:00' as nato)
! column 'ragione': a blob cannot be read (select x'01' as ragione)
! column 'codice': codice: value 1 is not compatible with type str! (select 1 as codice union all select 'buona')
buona/vuota
1
! sqlite: integer overflow
! Next: no more rows (select 1 as n union all select abs(-9223372036854775807 - 1))
-- vincoli, transazioni
! sqlite: UNIQUE constraint failed: clienti.codice
! the statement has 1 parameters, got 2
3
! sqlite: FOREIGN KEY constraint failed
1
-- Uses
[read clienti.codice,read clienti.sconto,update clienti.sconto]
! sqlite: no such table: client
-- modificare durante la lettura
[r0,r1,r2]
-- chiusure
true
! the connection is closed
! the connection is closed
! the connection is closed
! the connection is closed
! the connection is closed
F
norma() { sed 's/^{.*n:1.*}$/DICT/'; }
uguale "with -c" "$(cat base.out)" "$(lancia base -c | norma)"
uguale "without options" "$(cat base.out)" "$(lancia base | norma)"

# su file: sola lettura, due connessioni, il database occupato, un file che non si apre
cat > suFile.cpl <<'F'
import sqlite
class N
  var int! n := 0
end
proc prova(any f, any a ...)
  try
    ? f(a!)
  catch (error e)
    ? "! ", e.Message()
  end
end
prova(sqlite.DB("manca.db", readonly := true).Connect)
prova(sqlite.DB("non/c'e'/x.db").Connect)
var sqlite.DB! db := sqlite.DB("x.db", timeout := 50)
var any a := db.Connect(), b := db.Connect()
a.Exec("create table t (n int)")
a.Exec("insert into t values (1), (2)")
? b.Query[N]("select sum(n) as n from t").Next().n
var any l := sqlite.DB("x.db", readonly := true).Connect()
? l.Query[N]("select max(n) as n from t").Next().n
prova(l.Exec, "insert into t values (3)")
a.Exec("begin immediate")
prova(b.Exec, "insert into t values (3)")
a.Exec("commit")
? b.Exec("insert into t values (3)")
var any r := a.Query[N]("select n from t")
a := nil
b := nil
? r.Next().n
F
uguale "files" "! cannot open manca.db: unable to open database file
! cannot open non/c'e'/x.db: unable to open database file
3
2
! sqlite: attempt to write a readonly database
! sqlite: database is locked
1
1" "$(lancia suFile -c)"

# la connessione resta viva finche' c'e' un suo ResultSet; quelli abbandonati si chiudono da soli; la memoria non cresce
cat > vita.cpl <<'F'
import sqlite
class N
  var int! n := 0
  var str s
end
const str! TANTI := "with recursive x(i) as (select 1 union all select i + 1 from x where i < 300000) select i as n, 'riga ' || i as s from x"
func any soloRighe()
  result := sqlite.DB().Connect().Query[N](TANTI).Rows()
end
var int! k := 0
for each N! x in soloRighe()
  k := k + x.n
end
? k
var sqlite.Connection! c := sqlite.DB().Connect()
for int i := 1 to 20000
  c.Query[N](TANTI).Next()
end
? "fine"
F
"$C" vita.cpl
uguale "lifetime and memory" "45000150000
fine" "$( (ulimit -v 400000; "$I" --path "$qui/lib" vita 2>&1) )"

# valori a caso, scritti e riletti da cpl2 e da python
if command -v python3 > /dev/null && python3 -c 'import sqlite3' 2> /dev/null; then
  uguale "random rows" "ok" "$(SEME=${SEME:-1} python3 "$qui/sqlite_casuali.py" "$tmp" "$I" "$C" "$qui/lib" 2>&1 | tail -20)"
else echo "sqlite_test: python3 with sqlite3 not found: random rows skipped" >&2; fi
echo "sqlite_test: $passati passed, $falliti failed" >&2
[ $falliti -eq 0 ]
