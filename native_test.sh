#!/bin/sh
# Prova delle librerie native (change librerie-native), con il compilatore C++ del sistema (CXX, c++):
#  - gli esempi di docs/native: raccordo generato da --native senza avvisi, uso.cpl contro uso.out con le
#    librerie (con e senza -c) e, per testo, con il corpo cpl2 (--no-native, libreria assente);
#  - il caricamento: libreria assente, rovinata, di un'altra versione, con una firma o una funzione
#    diversa, con e senza corpo di riserva;
#  - test/native_v1: la libreria compilata con l'interfaccia 1 di allora, mai aggiornata;
#  - i tipi al confine e le eccezioni; --native: i file che non si riscrivono, gli errori;
#  - gli errori di compilazione elencati in test/native_err.cpl;
#  - "native auto" (change traduzione-cpp): docs/native/numeri.cpl e test/native_auto.cpl tradotti, con la
#    stessa uscita dei corpi cpl2; l'impronta; test/native_v2, i file generati di allora, che si rifiutano; i corpi di
#    test/native_auto_err.cpl, una volta non traducibili; programmi casuali a seme fisso (traduci_casuali.py, SEMI="1 2 ..." per altri);
#  - array e dict in "native auto" (change contenitori-cpp): docs/native/contenitori.cpl,
#    test/native_contenitori.cpl, test/native_v3, programmi casuali (contenitori_casuali.py, SEMIC="...");
#  - oggetti in "native auto" (change oggetti-cpp): docs/native/lista.cpl e conti.cpl, test/native_oggetti.cpl,
#    test/native_v4, ogni fixture di test/ con "module native auto" in testa, programmi casuali con classi
#    (oggetti_casuali.py, SEMIO="...").
# Uso: make && ./native_test.sh
qui=$(cd "$(dirname "$0")" && pwd)
cxx="${CXX:-c++} -std=c++17 -Wall -Wextra -Werror -O1 -shared -fPIC"
tmp=$(mktemp -d) || exit 2
export CPL2_IPC_DIR="$tmp/ipc"     # change modulo-ipc: un elenco dei server solo per questa prova
trap 'rm -rf "$tmp"' EXIT
falliti=0
passati=0
uguale() { # uguale <nome> <atteso> <ottenuto>
  if [ "$2" = "$3" ]; then passati=$((passati+1))
  else falliti=$((falliti+1)); printf 'native_test: FAIL %s\n--- expected\n%s\n--- got\n%s\n' "$1" "$2" "$3" >&2; fi
}
con_rc() { u=$("$@" 2>&1); r=$?; echo "$u ($r)"; }   # l'uscita e il codice
cp "$qui"/docs/native/* "$tmp"/
mkdir "$tmp/v1" "$tmp/v2" "$tmp/v3" "$tmp/v4" "$tmp/err" && cp "$qui"/test/native_v1/* "$tmp/v1"/ && cp "$qui"/test/native_v2/* "$tmp/v2"/ && cp "$qui"/test/native_v3/* "$tmp/v3"/ && cp "$qui"/test/native_v4/* "$tmp/v4"/ && cd "$tmp" || exit 2
C="$qui/cpl2-comp"
I="$qui/cpl2"

cat > tipi.cpl <<'FINE'
func float! misto(int! a, float b, bool c, str d := "zz") native
func bool nega(bool! x) native
func str eco(str s) native
func int! zero() >> result > 0 native
proc strano() native
func bool tanti(int a, int b, int c, int d, int e, int f, int g, int h, int i, str! s) native
func int! delete(int! class_) native
func int! grande() native
? misto(3, nil, true)
? misto(d := "è", a := 1, b := 4)
? nega(true), nega(false), eco(nil) = nil, eco("") = "", eco("perché" + Chr(10) + Chr(0) + "x").Len
? tanti(1, 2, 3, 4, 5, 6, 7, 8, nil, "fine"), " ", delete(4), " ", grande()
try
  zero()
catch (error e)
  ? e.Line(), ": ", e.Message()
end
try
  strano()
catch (error e)
  ? e.Line(), ": ", e.Message()
end
try
  nega(nil)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
FINE
cat > tipi.cpp <<'FINE'
#include "tipi_native.h"
#include <cstdint>
typedef std::optional<int64_t> oi;
double tipi::misto(int64_t a,std::optional<double> b,std::optional<bool> c,const std::optional<std::string>& d){return a/2.0+b.value_or(100)+(c?1000:0)+d->size();}
std::optional<bool> tipi::nega(bool x){if (x) return std::nullopt;return true;}
std::optional<std::string> tipi::eco(const std::optional<std::string>& s){return s;}
int64_t tipi::zero(){return 0;}
void tipi::strano(){throw 3;}
std::optional<bool> tipi::tanti(oi a,oi b,oi c,oi d,oi e,oi f,oi g,oi h,oi i,const std::string& s){return *a+*b+*c+*d+*e+*f+*g+*h==36 && !i && s=="fine";}
int64_t tipi::delete_(int64_t c){return c*2;}
int64_t tipi::grande(){return INT64_MIN;}
FINE
# una sola func, con e senza corpo di riserva: la libreria la fa una firma di prima
printf 'func int! f(int! a) native\n? f(2)\n' > senza.cpl
printf 'func int! f(int! a) native ...\n... func f\n  result := -1\nend\n? f(2)\n' > con.cpl
for m in senza con; do printf '#include "%s_native.h"\nint64_t %s::f(int64_t a){return a+1;}\n' $m $m > $m.cpp; done
cp "$qui/test/native_auto.cpl" . && cp "$qui/test/native_auto.out" "$qui/test/native_contenitori.cpl" "$qui/test/native_contenitori.out" .
cat > mano.cpp <<'FINE'
#include "native_auto_native.h"
int64_t native_auto::mano(int64_t n){if (n==13) throw cpl2::error("tredici");return n*2+(pari(n)?0:0);}
FINE
"$C" uso.cpl uso_numeri.cpl v2/numeri.cpl v2/uso_numeri.cpl uso_contenitori.cpl v3/contenitori.cpl v3/uso_contenitori.cpl && "$C" --native contenitori.cpl native_contenitori.cpl numeri.cpl native_auto.cpl testo.cpl sistema.cpl contatore.cpl tipi.cpl senza.cpl con.cpl && "$C" v1/testo.cpl
uguale "cpl2-comp --native" 0 $?
for m in testo sistema contatore tipi senza con; do $cxx -I"$qui" $m.cpp ${m}_native.cpp -o $m.so & done
$cxx -I"$qui" numeri_native.cpp -o numeri.so &
$cxx -I"$qui" mano.cpp native_auto_native.cpp -o native_auto.so &
(cd v2 && $cxx numeri_native.cpp -o numeri.so) &
for m in contenitori native_contenitori; do $cxx -I"$qui" ${m}_native.cpp -o $m.so & done
(cd v3 && $cxx -I"$qui" contenitori_native.cpp -o contenitori.so) &
(cd v1 && $cxx testo.cpp testo_native.cpp -o testo.so) &
sed 's/l={1,/l={99,/' senza_native.cpp > altra.cpp && $cxx -I"$qui" senza.cpp altra.cpp -o altra.so &
printf 'extern "C" int niente(){return 1;}\n' > vuota.cpp && $cxx vuota.cpp -o vuota.so &
wait
ls *.so v1/*.so v2/*.so v3/*.so > so.txt
uguale "libraries" 15 "$(grep -c . so.txt)"

uguale "uso" "$(cat uso.out)" "$("$I" --contracts uso 2>&1)"
uguale "uso -c" "$(cat uso.out)" "$("$I" -c uso 2>&1)"
uguale "tipi" "1103.5
6.5
niltruetruetrue9
true 8 -9223372036854775808
4: post: result > 0
5: unknown C++ exception
24: x: value nil is not compatible with type bool!" "$("$I" --contracts tipi 2>&1)"

cat > pt.cpl <<'FINE'
import testo
? testo.fib(20), " ", testo.contaVocali("perché no"), " ", testo.ripeti("ab", 3)
FINE
"$C" pt.cpl; cp pt.pcd v1/
uguale "testo, library" "6765 2 ababab" "$("$I" pt 2>&1)"
uguale "testo, --no-native" "6765 2 ababab" "$("$I" --no-native pt 2>&1)"
uguale "testo, interface 1" "6765 2 ababab" "$("$I" v1/pt 2>&1)"
# le funzioni della libreria girano davvero: una che risponde altro
uguale "library used" 3 "$("$I" con 2>&1)"
uguale "library ignored" -1 "$("$I" --no-native con 2>&1)"
uguale "no cpl2 body" "senza.pcd: native 'f' has no cpl2 body" "$("$I" --no-native senza 2>&1)"

prova() { # prova <nome> <libreria> <atteso senza riserva> <atteso con riserva>
  for m in senza con; do
    if [ -n "$2" ]; then cp "$2" $m.so; else rm -f $m.so; fi
    uscita=$("$I" $m 2>&1); rc=$?
    if [ $m = senza ]; then uguale "$1, no cpl2 body" "$3 (1)" "$uscita ($rc)"; else uguale "$1, cpl2 body" "$4 (0)" "$uscita ($rc)"; fi
  done
}
cp senza.so buona.so
prova "missing" "" "native library not found: senza.so" "-1"
prova "version 99" altra.so "native library senza.so: library version 99, this interpreter knows up to 7" \
 "con.pcd: note: native library con.so not used: library version 99, this interpreter knows up to 7
-1"
prova "not a cpl2 library" vuota.so "native library senza.so: it is not a cpl2 native library" \
 "con.pcd: note: native library con.so not used: it is not a cpl2 native library
-1"
prova "another module" testo.so "senza.pcd: native 'f': not found in the library senza.so" \
 "con.pcd: note: native 'f': not found in the library con.so: the cpl2 body is used
-1"
echo rovinata > r.so; cp r.so senza.so; "$I" senza > r.txt 2>&1
uguale "broken library" "1 native library senza.so: /" "$? $(cut -c1-26 r.txt)"
for m in senza con; do sed 's/int! a/str! a/; s/f(2)/f("x")/' $m.cpl > x && mv x $m.cpl && "$C" $m.cpl; done
prova "changed signature" buona.so "senza.pcd: native 'f': the library has func int! (int!), expected func int! (str!)" \
 "con.pcd: note: native 'f': the library has func int! (int!), expected func int! (str!): the cpl2 body is used
-1"
echo 'import senza' > imp.cpl; "$C" imp.cpl
uguale "failed import" "senza.pcd: native 'f': the library has func int! (int!), expected func int! (str!)
imp:1: import failed: senza" "$("$I" imp 2>&1)"

# --native
cp testo.pcd prima.pcd; "$C" testo.cpl
uguale "same p-code without --native" "" "$(cmp prima.pcd testo.pcd 2>&1)"
echo mio > testo_native.h
uguale "a file of the user" "testo.cpl: testo_native.h was not generated by the compiler: not overwritten" "$("$C" --native testo 2>&1)"
# change nomi-dei-programmi: un file scritto quando il compilatore si chiamava compiler si riscrive
mkdir -p marca; cp tipi.cpl marca/; "$C" --native marca/tipi.cpl
uguale "the first line" '// Generated by "cpl2-comp --native tipi.cpl": do not edit' "$(head -1 marca/tipi_native.cpp)"
cp marca/tipi_native.cpp marca/nuovo; for f in marca/tipi_native.cpp marca/tipi_native.h; do sed -i '1s/cpl2-comp/compiler/' $f; echo '// vecchio' >> $f; done
uguale "a file generated before the new names" "" "$("$C" --native marca/tipi.cpl 2>&1)$(diff marca/nuovo marca/tipi_native.cpp)"
uguale "a file of the user, untouched" mio "$(cat testo_native.h)"
cp senza.cpl mio-modulo.cpl
uguale "module name" "mio-modulo.cpl: module name 'mio-modulo' is not a valid C++ name" "$("$C" --native mio-modulo 2>&1)"
uguale "nothing native" "pt.cpl: note: no native func or proc (0)" "$(con_rc "$C" --native pt)"
uguale "standard input" "--native needs a source file" "$("$C" --native < pt.cpl 2>&1)"
printf 'func int! f() native\nvar int x = 3\n' > err/rotto.cpl; "$C" --native err/rotto.cpl 2> /dev/null
uguale "no files after an error" "rotto.cpl rotto.pcd" "$(ls err | tr '\n' ' ' | sed 's/ $//')"
uguale "interactive session" "1:15: 'native' is not allowed in the interactive session" "$(echo 'func int! f() native' | "$C" --repl 2>&1 >/dev/null | head -1)"

# --build (change native-build)
mkdir -p "b/l'altra dir" b/vuota && cp numeri.cpl testo.cpl testo.cpp uso_numeri.cpl uso_numeri.out pt.cpl b/ && cd b || exit 2
CC="${CXX:-c++}"
uguale "--build" " (0)" "$(con_rc env -u CPL2_CXXFLAGS "$C" --build numeri.cpl testo.cpl)"
uguale "--build, files" "numeri.cpl numeri.pcd numeri.so numeri_native.cpp numeri_native.h" "$(LC_ALL=C ls numeri* | tr '\n' ' ' | sed 's/ $//')"
"$C" uso_numeri.cpl pt.cpl
uguale "--build, native auto" "$(cat uso_numeri.out)" "$("$I" -c uso_numeri 2>&1)"
uguale "--build, by hand" "6765 2 ababab" "$("$I" pt 2>&1)"
cp numeri.pcd p1.pcd; cp numeri.so n1.so; "$C" numeri.cpl
uguale "--build, same p-code" "" "$(cmp numeri.pcd p1.pcd 2>&1)"
rm numeri.so; "$C" --native numeri.cpl
uguale "--native does not build" no "$([ -e numeri.so ] && echo si || echo no)"
echo 'questo non e C++' > numeri.cpp
uguale "--build, an unrelated numeri.cpp" " (0) si" "$(con_rc "$C" --build numeri) $([ -e numeri.so ] && echo si)"
printf 'func int! uno() native\nfunc int! due() native ...\n... func due\n  result := 2\nend\n? uno(), due()\n' > man.cpl
uguale "--build, no man.cpp" "man.cpl: cannot open man.cpp: the C++ body of 'uno' goes there (1) man_native.h" "$(con_rc "$C" --build man.cpl) $(ls man_native.h)"
printf '#include "man_native.h"\nint64_t man::uno(){return 1;}\nint64_t man::due(){return 5;}\n' > man.cpp
uguale "--build, man.cpp" "15" "$("$C" --build man.cpl 2>&1; "$I" man 2>&1)"
cp man.so buona.so
sed '/due/d' man.cpp > x && mv x man.cpp
"$C" --build man.cpl 2> e.txt; r=$?
[ "$(uname)" = Linux ] && uguale "--build, a body not written" "1 1" "$r $(grep -c "^man.cpl: C++ compilation failed: $CC " e.txt)"
echo 'errore' >> man.cpp; rm numeri.so
"$C" --build man.cpl numeri.cpl 2> e.txt
uguale "--build, C++ error" "1 1 si" "$? $(grep -c "^man.cpl: C++ compilation failed: $CC " e.txt) $([ -e numeri.so ] && echo si)"
uguale "--build, C++ error: the old library stays" "" "$(cmp man.so buona.so 2>&1; ls | grep tmp)"
uguale "--build, no C++ compiler" "1 numeri.cpl: C++ compilation failed: nonesiste -std" "$(CXX=nonesiste "$C" --build numeri.cpl 2> e.txt; echo $?) $(tail -1 e.txt | cut -c1-50)"
uguale "--build, CXX with options and CPL2_CXXFLAGS" "1 7" "$(printf 'func int! sette() native\n? sette()\n' > se.cpl
printf '#include "se_native.h"\n#include <cmath>\nint64_t se::sette(){return SETTE;}\n' > se.cpp
CXX="$CC -DALTRO" CPL2_CXXFLAGS="-DSETTE=7 -lm" "$C" --build se.cpl 2>&1; echo 1 $("$I" se 2>&1))"
cp numeri.cpl uso_numeri.cpl "l'altra dir/"; "$C" --build "l'altra dir/numeri.cpl"; "$C" "l'altra dir/uso_numeri.cpl"
uguale "--build, spaces and quotes" "si $(cat uso_numeri.out)" "$([ -e "l'altra dir/numeri.so" ] && echo si) $("$I" -c "l'altra dir/uso_numeri" 2>&1)"
cp numeri.cpl vuota/nn.cpl
uguale "--build, compiler in PATH" "si" "$(cd vuota && PATH="$qui:$PATH" cpl2-comp --build nn.cpl 2>&1; [ -e nn.so ] && echo si)"
mkdir bin && ln -s "$C" bin/cplc && rm vuota/nn.so
uguale "--build, a link in PATH" "si" "$(cd vuota && PATH="$tmp/b/bin:$PATH" cplc --build nn.cpl 2>&1; [ -e nn.so ] && echo si)"
cp "$C" bin/solo
uguale "--build, no headers" "vuota/nn.cpl: cpl2_native.h not found: --build needs the headers beside the compiler (1)" "$(con_rc bin/solo --build vuota/nn.cpl)"
# native link (change librerie-da-collegare): una libreria fatta qui, per non dipendere da quelle installate
mkdir lk
echo 'extern "C" int sette_c() { return 7; }' > lk/sette.cpp; $CC -shared -fPIC lk/sette.cpp -o lk/libsette.so
printf 'func int! sette() native\nnative link "sette", "m"\nnative link "sette"\n? sette()\nvar int link := 2\n? link\n' > lk/lk.cpl
printf '#include "lk_native.h"\nextern "C" int sette_c();\nint64_t lk::sette() { return sette_c(); }\n' > lk/lk.cpp
echo 'func int! uno() native auto
  result := 1
end' > lk/no.cpl
uguale "native link" "7 2" "$(CPL2_CXXFLAGS="-L$tmp/b/lk -Wl,-rpath,$tmp/b/lk" "$C" --build lk/lk.cpl lk/no.cpl 2>&1; echo $("$I" lk/lk 2>&1))"
sed 's/"sette", "m"/"nonesiste", "m"/' lk/lk.cpl > lk/lk2.cpl; sed 's/lk/lk2/' lk/lk.cpp | sed 's/lk::/lk2::/' > lk/lk2.cpp
CXX="echo" "$C" --build lk/lk2.cpl lk/no.cpl > e.txt 2>&1
uguale "native link, the command" "1 1 0" "$(grep -c "lk2_native.cpp -lnonesiste -lm -lsette -o " e.txt) $(grep -c "no_native.cpp -o " e.txt) $(grep "no_native.cpp" e.txt | grep -c -e -lm)"
"$C" --build lk/lk2.cpl 2> e.txt; uguale "native link, no library" "1 1" "$? $(grep -c "^lk/lk2.cpl: C++ compilation failed: .* -lnonesiste -lm -lsette -o" e.txt)"
grep -v '^native link' lk/lk.cpl > lk/senza.cpl; "$C" lk/lk.cpl lk/senza.cpl 2>&1
uguale "native link, nothing in the p-code" "" "$("$qui/cpl2-asm" lk/lk.pcd | grep -v LINE > a.txt; "$qui/cpl2-asm" lk/senza.pcd | grep -v LINE | diff a.txt -)"
nolink() { printf 'func int! uno() native\n%s\n' "$1" > lk/x.cpl; echo $(CXX=touch "$C" --build lk/x.cpl 2>&1 | head -1); }
uguale "native link, a command" 'lk/x.cpl:2:1: invalid library name: "z; touch qui"' "$(nolink 'native link "z; touch qui"')"
uguale "native link, an option" 'lk/x.cpl:2:1: invalid library name: "-Wl,x"' "$(nolink 'native link "-Wl,x"')"
uguale "native link, empty" 'lk/x.cpl:2:1: invalid library name: ""' "$(nolink 'native link "z", ""')"
uguale "native link, another word" "lk/x.cpl:2:8: only 'native link' can start a statement, not 'native lib'" "$(nolink 'native lib "z"')"
uguale "native link in a session" "1:1: 'native link' is not allowed in the interactive session" "$(echo 'native link "z"' | "$C" --repl 2>&1 >/dev/null | head -1)"
uguale "native link in a builtin module" "1" "$(printf 'builtin module math\nnative link "z"\n' | "$C" 2>&1 | grep -c "a builtin module can only contain declarations")"
uguale "--build, nothing native" "pt.cpl: note: no native func or proc (0)" "$(con_rc "$C" --build pt)"
uguale "--build, standard input" "--build needs a source file (1)" "$(con_rc "$C" --build < pt.cpl)"
printf 'module native auto\nvar int x = 3\n' > vuota/r.cpl; printf 'func int! g() native auto\n  var int x = 1\nend\n' > vuota/s.cpl
"$C" --build vuota/r.cpl vuota/s.cpl 2> e.txt
uguale "--build, cpl2 errors: no library" "2 2 0 " "$? $(grep -c 'syntax error' e.txt) $(grep -c 'C++ compilation' e.txt) $(cd vuota; ls r.so s.so r_* s_* 2>/dev/null)"
cd ..

# native auto (change traduzione-cpp)
uguale "auto, library" "$(cat uso_numeri.out)" "$("$I" -c uso_numeri 2>&1)"
uguale "auto, --no-native" "$(cat uso_numeri.out)" "$("$I" -c --no-native uso_numeri 2>&1)"
# le librerie tradotte prima della change thread-insieme si rifiutano: gira il corpo cpl2, con una nota
vecchia() { # vecchia <nome> <programma> <uscita> <quante librerie>
  uguale "$1" "$(cat "$3")" "$("$I" -c "$2" 2> e.txt)"
  uguale "$1, the note" "$4" "$(grep -c 'not used: it was compiled by an earlier version of cpl2: compile it again with cpl2-comp --build$' e.txt)"
}
vecchia "auto, interface 2" v2/uso_numeri uso_numeri.out 1
uguale "native_auto, library" "$(cat native_auto.out)" "$("$I" -c native_auto 2>&1)"
uguale "containers, library" "$(cat uso_contenitori.out)" "$("$I" -c uso_contenitori 2>&1)"
uguale "containers, library, no -c" "$(cat uso_contenitori.out)" "$("$I" uso_contenitori 2>&1)"
uguale "containers, --no-native" "$(cat uso_contenitori.out)" "$("$I" -c --no-native uso_contenitori 2>&1)"
vecchia "containers, interface 3" v3/uso_contenitori uso_contenitori.out 1
uguale "native_contenitori, library" "$(cat native_contenitori.out)" "$("$I" -c native_contenitori 2>&1)"
printf 'func int! f(int! n) native auto\n  var array[int!] w := [n]\n  result := w.Len\nend\n' > locale.cpl
"$C" --native locale.cpl
uguale "local containers only: interface 7" 1 "$(grep -c '{{7,"locale",1,' locale_native.cpp)"
uguale "containers in a signature: interface 7" 1 "$(grep -c '{{7,"contenitori"' contenitori_native.cpp)"
sed 's/result \* i/result * i * 1/' numeri.cpl > x
{ echo; echo; cat numeri.cpl; } > y; mv y numeri.cpl; "$C" numeri.cpl
uguale "moved lines: the library is still good" "$(cat uso_numeri.out)" "$("$I" -c uso_numeri 2>&1)"
mv x numeri.cpl; "$C" numeri.cpl
uguale "changed body" "numeri.pcd: note: native 'fattoriale': the cpl2 body has changed: the cpl2 body is used
$(cat uso_numeri.out)" "$("$I" -c uso_numeri 2>&1)"
sed 's/LIMITE := 1000/LIMITE := 100/' numeri.cpl > x; mv x numeri.cpl; "$C" numeri.cpl
uguale "changed constant" "numeri.pcd: note: native 'collatz': the cpl2 body has changed: the cpl2 body is used" "$("$I" -c uso_numeri 2>&1 >/dev/null | head -1)"
$cxx -ffast-math -I"$qui" numeri_native.cpp -o fast.so 2> fast.txt
uguale "-ffast-math" 1 "$(grep -c 'error: #error' fast.txt)"
grep '^-- .*native auto' "$qui/test/native_auto_err.cpl" | grep '\\n' | sed 's/^-- //' > casi.txt
while IFS= read -r r; do
  printf '%b\n' "$r" > caso.cpl; rm -f caso_native.cpp
  uguale "translated now: $r" "0 si" "$("$C" --native caso.cpl 2> e.txt; echo $?) $(grep -v ': note: \|^caso.cpl: note' e.txt)$([ -e caso_native.cpp ] && echo si)"
done < casi.txt

# corpi che usano oggetti, "class ... native auto" e "module native auto" (change oggetti-cpp)
cp "$qui"/test/native_oggetti.cpl "$qui"/test/native_oggetti_mod.cpl "$qui"/test/native_oggetti.out .
"$C" native_oggetti_mod.cpl uso_lista.cpl
uguale "objects, --build" 0 "$("$C" --build lista.cpl conti.cpl native_oggetti.cpl 2> e.txt; echo $?)"
uguale "objects, the note" "native_oggetti.cpl:70: note: native 'piuUno': 3 of 4 instructions run in the interpreter" "$(grep piuUno e.txt)"
uguale "objects, examples" "$(cat uso_lista.out)" "$("$I" -c uso_lista 2>&1)"
uguale "objects, examples, no -c" "$(cat uso_lista.out)" "$("$I" uso_lista 2>&1)"
uguale "objects, examples, --no-native" "$(cat uso_lista.out)" "$("$I" -c --no-native uso_lista 2>&1)"
uguale "objects, native_oggetti" "$(cat native_oggetti.out)" "$("$I" -c native_oggetti 2>&1)"
uguale "objects: interface 7" 1 "$(grep -c '{{7,"lista"' lista_native.cpp)"
(cd v4 && "$C" lista.cpl uso_lista.cpl && for m in lista conti; do $cxx -I. ${m}_native.cpp -o $m.so || exit; done)
vecchia "objects, interface 4" v4/uso_lista uso_lista.out 2
# piu' thread insieme (change thread-insieme): una func scritta a mano gira un thread alla volta; un corpo tradotto lungo
# non ferma gli altri, neanche il GC
mkdir insieme; cd insieme
cat > mano.cpl <<'FINE'
import time
func int! avanti() native
func int! sommaPiano(int! n) native auto
  result := 0
  for int i := 1 to n
    result := (result * 31 + i) mod 1000003
  end
end
func int! fibo(int! n) native auto
  if n < 2
    result := n
  else
    result := fibo(n - 1) + fibo(n - 2)
  end
end
func int! damano(int! n) native auto
  result := 0
  for int i := 1 to n
    result := result + avanti() - avanti() + 1
  end
end
class nodo
  var any v
  var any next
end
func int! oggetti(int! n) native auto
  var any t := nil
  result := 0
  for int i := 1 to n
    var nodo x := nodo()
    x.v := Str(i)
    x.next := t
    t := x
    if i mod 50 = 0
      t := nil
    end
    result := result + 1
  end
end
proc usa(int! n)
  for int i := 1 to n
    avanti()
  end
end
FINE
cat > mano.cpp <<'FINE'
#include "mano_native.h"
#include <thread>
static long conto=0;
int64_t mano::avanti(){long c=conto;if (c%64==0) std::this_thread::yield();conto=c+1;return conto;}
FINE
cat > uso.cpl <<'FINE'
import mano, time
Join([start mano.usa(1000), start mano.usa(1000)])
? mano.avanti()
var thread[int] a := start mano.sommaPiano(400000000), b := start mano.fibo(40)
var thread[int] c := start mano.oggetti(100000), d := start mano.damano(5000)
? c.Result(), " ", d.Result(), " ", a.Finished()
? a.Result(), " ", b.Result()
FINE
"$C" uso.cpl
uguale "threads, --build" 0 "$("$C" --build mano.cpl 2> e.txt; echo $?)"
uguale "threads, library" "2001
100000 0 false
932882 102334155" "$("$I" -c uso 2>&1)"
cd ..
# generatori (change generatori-in-cpp)
cp "$qui"/test/native_generatori.cpl "$qui"/test/native_generatori.out .
# una libreria tradotta prima della change start-max-veloce: si rifiuta, e girano i corpi cpl2
sed 's/{{7,/{{6,/' locale_native.cpp > sei_native.cpp && c++ -std=c++17 -shared -fPIC -I "$qui" sei_native.cpp -o sei.so && cp locale.cpl sei.cpl && "$C" sei.cpl
uguale "version 6" "sei.pcd: note: native library sei.so not used: it was compiled by an earlier version of cpl2: compile it again with cpl2-comp --build" "$("$I" -c sei 2>&1 >/dev/null | sed 's|library .*/sei.so|library sei.so|')"
uguale "generators, --build" "0 7" "$(CPL2_STACK_CHECK=1 "$C" --build native_generatori.cpl 2> e.txt; echo $?) $(grep -c '^module\|{{7,"native_generatori"\|"scala","func any\|"pila.con","func any\|"separato","func any\|"firmato","func any\|"lontano","func any\|"tanti","proc' native_generatori_native.cpp)"
uguale "generators, library" "$(cat native_generatori.out)" "$("$I" -c native_generatori 2>&1)"
uguale "generators, --no-native" "$(cat native_generatori.out)" "$("$I" -c --no-native native_generatori 2>&1)"
printf 'module native auto\nfunc int f(any x) generator\n  yield 1\n  yield x\nend\nvar any g := f("a")\n? g.Next()\n? g.Next()\n' > gt.cpl
uguale "generators, the type of yield without -c" "1 gt:4: yield: value a is not compatible with type int" "$("$C" --build gt.cpl 2> /dev/null; "$I" gt 2>&1 | paste -sd' ')"
uguale "generators, hand-written C++" "gn.cpl:1:30: a generator cannot be 'native'" "$(printf 'func int f(int! n) generator native\n' > gn.cpl; "$C" gn.cpl 2>&1 | head -1)"
sed 's/peso \* k + 1/peso * k + 2 - 1/' lista.cpl > x; mv x lista.cpl; "$C" lista.cpl
uguale "objects, changed method" "lista.pcd: note: native 'nodo.somma': the cpl2 body has changed: the cpl2 body is used" "$("$I" -c uso_lista 2>&1 >/dev/null | head -1)"
errore() { # errore <sorgente> <messaggio>
  printf '%b\n' "$1" > caso.cpl; uguale "error: $1" "$2" "$("$C" caso.cpl 2>&1 | sed -n '1s/^caso.cpl:[0-9]*:[0-9]*: //p')"
}
errore 'var int x\nmodule native auto' "'module native auto' must be the first statement"
errore 'module native altro' "after 'native' only 'auto' is allowed here, not 'altro'"
errore 'class c native altro\nend' "after 'native' only 'auto' is allowed here, not 'altro'"
errore 'class c\n  func int! f() native\nend' "'native' is allowed only for a func or proc of the module"
uguale "error: module native auto in a session" "1:1: 'module native auto' is not allowed in the interactive session" "$(echo 'module native auto' | "$C" --repl 2>&1 >/dev/null | head -1)"

# ogni fixture di test/ con "module native auto" al posto di una prima riga vuota: la stessa uscita
mkdir fa fb; cp "$qui"/test/*.cpl fa/; rm -f fa/*conflicted* fa/moduli_descr* fa/native*
for f in fa/*.cpl; do { echo "module native auto"; cat "$f"; } > "fb/${f#fa/}"; { echo; cat "$f"; } > x; mv x "$f"; done
for d in fa fb; do
  o=; [ $d = fb ] && o=--build
  (cd $d; ls *.cpl | CPL2_CXXFLAGS=-O0 xargs -P 4 -I{} "$C" $o {} > /dev/null 2>&1
   for f in "$qui"/test/*.out; do f=$(basename "$f" .out); [ -f "$f.pcd" ] && echo "$f"; done |
     xargs -P 4 -I{} sh -c '"$0" -c -l "$1" > "$1.o" 2>&1 < /dev/null; echo $? >> "$1.o"' "$I" {})
done
uguale "fixtures with module native auto: libraries" si "$([ $(ls fb/*.so | wc -l) -gt 100 ] && echo si)"
for f in fa/*.o; do uguale "module native auto: ${f#fa/}" "$(cat "$f")" "$(cat "fb/${f#fa/}" 2>&1)"; done

if command -v python3 > /dev/null; then
  casuale() { # casuale <generatore> <cartella> <seme> <func>: con la libreria e in cpl2 la stessa uscita (a parte il segno di un nan)
    ulimit -v 3000000; ulimit -t 30
    mkdir -p $2 && cd $2 && python3 "$qui/$1.py" $3 . $4 && "$C" u$3.cpl &&
    CPL2_CXXFLAGS=-O0 "$C" --build r$3.cpl 2>&1 | { ! grep -v ': note: '; } && [ -e r$3.so ] &&
    "$I" -c --no-native u$3 2>&1 | sed 's/-nan/nan/g' > c$3.txt && "$I" -c u$3 2>&1 | sed 's/-nan/nan/g' > d$3.txt &&
    cmp c$3.txt d$3.txt && [ -s c$3.txt ] && echo ok
  }
  semi=${SEMI:-1 2 3 4 5 6 7 8 9 10 11 12}
  semic=${SEMIC:-1 2 3 4 5 6 7 8 9 10 11 12}
  semio=${SEMIO:-1 2 3 4 5 6 7 8 9 10 11 12}
  k=0
  gruppo() { # gruppo <generatore> <cartella> <func> <semi>
    g=$1; d=$2; n=$3; shift 3
    for i in $*; do
      (casuale $g $d $i $n) > $d$i.txt 2>&1 &
      k=$((k+1)); [ $((k%4)) -eq 0 ] && wait
    done
  }
  gruppo traduci_casuali scalari 12 $semi
  gruppo contenitori_casuali cont 14 $semic
  gruppo oggetti_casuali ogg 5 $semio
  wait
  mkdir -p gener; for i in 0 1 2 3; do CPL2="$I" python3 "$qui/generatori_casuali.py" $((${SEMEG:-1}+i*8)) 8 gener nativo > gener$i.txt 2>&1 & done
  wait
  uguale "random programs with generators" "4" "$(cat gener[0-3].txt | grep -c ', 0 wrong')"
  uguale "random programs with unassigned names" "uso_prima_casuali: 12 passed, 0 failed" "$(python3 "$qui/uso_prima_casuali.py" 1 12 "$tmp/usoprima" "$qui/cpl2" - nativo | tail -1)"
  for i in $semi; do uguale "random program $i" ok "$(cat scalari$i.txt)"; done
  for i in $semic; do uguale "random program with containers $i" ok "$(cat cont$i.txt)"; done
  for i in $semio; do uguale "random program with classes $i" ok "$(cat ogg$i.txt)"; done
else echo "native_test: python3 not found: random programs skipped" >&2; fi

# test/native_err.cpl: "-- <sorgente> | <messaggio>"
grep '^-- .* | ' "$qui/test/native_err.cpl" | sed 's/^-- //' > casi.txt
while IFS= read -r r; do
  printf '%s\n' "${r% | *}" > caso.cpl
  uguale "error: ${r% | *}" "${r##* | }" "$("$C" caso.cpl 2>&1 | sed -n '1s/^caso.cpl:[0-9]*:[0-9]*: //p')"
done < casi.txt

echo "native_test: $passati passed, $falliti failed"
[ $falliti -eq 0 ]
