#!/bin/sh
# Prova delle descrizioni dei moduli interni, nativi/<modulo>.cpl (change moduli-descrittivi):
#  - ogni file si compila e non lascia un .pcd;
#  - c'e' un file per ogni modulo interno (i NATIVE_MODULE di interpreter.cpp piu' builtin);
#  - le firme, default compresi, sono quelle della tabella VERIFY_FIRME (che verify_test.sh confronta
#    con l'interprete), tutte e sole; le costanti e i tipi sono i nomi dei Dict dei moduli;
#  - dopo ogni firma il commento descrive ogni parametro ("<nome>: ...") e per una func "ritorna: ";
#  - ogni riga "esempio: <codice> -> <uscita>" e "errore: <codice> -> <messaggio>" e' vera: il codice
#    ("; " separa le istruzioni; senza un "?" si stampa l'ultima) e' eseguito dall'interprete con -c.
# Uso: make && ./nativi_test.sh [directory delle descrizioni]
qui=$(cd "$(dirname "$0")" && pwd)
dir=$(cd "${1:-$qui/nativi}" && pwd) || exit 2
tmp=$(mktemp -d) || exit 2
export CPL2_IPC_DIR="$tmp/ipc"     # change modulo-ipc: un elenco dei server solo per questa prova
trap 'rm -rf "$tmp"' EXIT
falliti=0
passati=0
esito() { # esito <0 = passato> <nome>
  if [ "$1" -eq 0 ]; then passati=$((passati+1)); else falliti=$((falliti+1)); echo "nativi_test: FAIL $2" >&2; fi
}
cp "$dir"/*.cpl "$tmp"/ && cd "$tmp" || exit 2

for f in *.cpl; do
  "$qui/cpl2-comp" "$f"; rc=$?
  [ $rc -eq 0 ] && [ ! -e "${f%.cpl}.pcd" ] && [ "$(sed -n 1p "$f")" = "builtin module ${f%.cpl}" ]
  esito $? "$f (exit $rc, or a .pcd was written, or the first line is not 'builtin module ${f%.cpl}')"
done

{ echo builtin; sed -n 's/^NATIVE_MODULE\(_PURO\)\{0,1\}(\([a-z]*\)).*/\2/p' "$qui/interpreter.cpp" "$qui/ipc.cpp"; } | sort > moduli.attesi
ls *.cpl | sed 's/\.cpl$//' | sort > moduli.descritti
diff moduli.attesi moduli.descritti >&2
esito $? "modules (< in the interpreter, > described)"

# le descrizioni lette riga per riga: firme.descritte, nomi.descritti (costanti e tipi dei moduli),
# commenti.errori, e il programma degli esempi con l'uscita attesa
awk '
function mancante(testo) { print testo > "commenti.errori" }
function chiudiFirma(   i) {
  if (firma=="") return
  for (i=1;i<=np;i++) if (!(par[i] in descritto)) mancante(dove ": parameter " par[i] " of " firma " is not described")
  if (genere=="func" && !ritorno) mancante(dove ": " firma " has no \"ritorna:\"")
  if (genere=="proc" && ritorno) mancante(dove ": " firma " is a proc but has \"ritorna:\"")
  if (!testo) mancante(dove ": " firma " has no description")
  firma=""
}
function istruzioni(codice,   v,n,i,stampa) {
  n=split(codice,v,"; ")
  for (i=1;i<=n;i++) if (v[i] ~ /^\?/) stampa=1
  for (i=1;i<=n;i++) print "  " (i==n && !stampa ? "? " : "") v[i] > "esempi.cpl"
}
BEGIN {
  printf "" > "commenti.errori"; printf "" > "nomi.descritti"
  print "import math\nimport file\nimport time\nimport socket\nimport ipc\nimport param\nimport zip\nimport os\nimport term\nclass Prova\n  var int x\nend\nfunc int conta(int! n) generator\n  for int i := 1 to n\n    yield i\n  end\nend\nfunc int doppio(int! n)\n  result := n * 2\nend\nproc pausa(int! n)\n  time.Sleep(n)\nend" > "esempi.cpl"
}
FNR==1 { chiudiFirma(); modulo=FILENAME; sub(/\.cpl$/,"",modulo); classe="" }
/^type / { alias=$NF; tipo=$0; sub(/^type +/,"",tipo); sub(/ +[^ ]+$/,"",tipo) }
/^class / { classe=$2; sub(/\(.*/,"",classe); if (modulo!="builtin") print modulo, classe > "nomi.descritti" }
/^end/ { chiudiFirma(); classe="" }
/^ *event / { chiudiFirma() }
/^const / { print modulo, $3 > "nomi.descritti" }
/^ *(func|proc) / {
  chiudiFirma()
  s=$0; sub(/^ +/,"",s); s=substr(s,1,index(s,")"))
  a=index(s,"("); testa=substr(s,1,a-1); arg=substr(s,a+1,length(s)-a-1)
  gsub(/ := /,":=",arg); if (alias!="") gsub(alias "!",tipo "!",arg)
  nome=testa; sub(/.* /,"",nome); sub(/ [^ ]+$/,"",testa)
  c=(classe!="" ? classe : modulo)
  print c, nome, testa " " c "." nome "(" arg ")" > "firme.descritte"
  if (classe=="" && modulo!="builtin") print modulo, nome > "nomi.descritti"
  genere=$1; firma=c "." nome; dove=FILENAME ":" FNR; ritorno=0; testo=0
  split("",descritto); np=split(arg,par,/, */)
  for (i=1;i<=np;i++) { sub(/:=.*/,"",par[i]); sub(/ [.][.][.]$/,"",par[i]); sub(/.* /,"",par[i]) }
  next
}
/^ *-- *(esempio|errore): .* -> / {
  tipoRiga=($2=="errore:"); r=$0; sub(/^ *-- *(esempio|errore): /,"",r)
  i=index(r," -> "); while ((j=index(substr(r,i+4)," -> "))>0) i+=j+3
  n++
  print "? \"@" FILENAME ":" FNR "\"\nproc t" n "()" > "esempi.cpl"
  if (tipoRiga) print "try" > "esempi.cpl"
  istruzioni(substr(r,1,i-1))
  if (tipoRiga) print "  ? \"no error\"\ncatch (error errore)\n  ? errore.Message()\nend" > "esempi.cpl"
  print "end\nt" n "()" > "esempi.cpl"
  print "@" FILENAME ":" FNR "\n" substr(r,i+4) > "esempi.attesi"
  next
}
/^ *--/ && firma!="" {
  if ($2=="ritorna:") ritorno=1
  else if ($2 ~ /^[A-Za-z_][A-Za-z_0-9]*:$/) descritto[substr($2,1,length($2)-1)]=1
  if (!testo && NF>2) testo=1
}
END { chiudiFirma(); print n+0 > "esempi.numero" }
' *.cpl
rc=$?
[ $rc -eq 0 ] && [ ! -s commenti.errori ]; esito $? "comments"
cat commenti.errori >&2

# le firme: Clone di un istanza non e' nella tabella di verify, la stampa l'interprete
printf 'class Prova\nend\nvar any p := Prova()\n? p.Clone\n' > clone.cpl
# e la classe time.Timer, scritta in cpl2 (change modulo-time): le sue firme, senza gli eventi
printf 'import time\nvar any t := time.Timer()\n' > timer.cpl
for m in Init get_interval set_interval Active Stop Fire; do printf '? "Timer %s ", t.%s\n' $m $m; done >> timer.cpl
{ VERIFY_FIRME=1 "$qui/cpl2-verify"
  "$qui/cpl2-comp" clone.cpl && printf 'instance Clone %s\n' "$("$qui/cpl2" clone)"
  "$qui/cpl2-comp" timer.cpl && "$qui/cpl2" timer | sed 's/<methf /<func /;s/<methp /<proc /;s/time\.//;s/ -- pcode>/ -- built-in>/'   # non stampa i default
} | sed 's/ <\(.*\) -- built-in>$/ \1/' | sort > firme.attese
sed '/^Timer /s/:=[^,)]*//g' firme.descritte | sort > firme.ordinate
diff firme.attese firme.ordinate >&2
esito $? "signatures (< in the interpreter, > described)"

# i nomi dei moduli da importare, costanti e tipi compresi
{ grep -v '^builtin$' moduli.attesi | while read -r m; do
    printf 'import %s\nfor each str n in %s.Dict\n  ? "%s ", n\nend\n' "$m" "$m" "$m"
  done; } > nomi.cpl
"$qui/cpl2-comp" nomi.cpl && "$qui/cpl2" nomi | sort > nomi.attesi
sort nomi.descritti | diff nomi.attesi - >&2
esito $? "names of the modules (< in the interpreter, > described)"

"$qui/cpl2-comp" esempi.cpl && "$qui/cpl2" -c esempi > esempi.uscita
rc=$?
diff esempi.attesi esempi.uscita > esempi.diff
if [ $rc -eq 0 ] && [ ! -s esempi.diff ] && [ "$(cat esempi.numero)" -gt 0 ]; then esito 0
else
  esito 1 "examples (exit $rc; < written, > printed)"
  diff -U 1 esempi.attesi esempi.uscita | sed 1,2d >&2
fi
echo "nativi_test: $(wc -l < firme.ordinate) signatures, $(cat esempi.numero) examples: $passati passed, $falliti failed" >&2
[ $falliti -eq 0 ]
