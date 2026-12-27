#!/bin/bash
# prove di =? (change elaborazione): impronte e scadenze, errori di compilazione, native auto.
# make && ./domande_test.sh     (non serve z3; per la parte native auto serve un compilatore C++)
RADICE="$(cd "$(dirname "$0")" && pwd)"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT; cd "$T" || exit 1
ok=0; no=0
esito(){ if [ "$2" = "$3" ]; then ok=$((ok+1)); else no=$((no+1)); echo "FAILED  $1"; echo "  expected: $2"; echo "  found:    $3"; fi; }
# imp <n>: l'impronta calcolata dell'n-esima domanda del sorgente su stdin
imp(){ cat > i.cpl; "$RADICE/cpl2-comp" i.cpl && "$RADICE/cpl2-asm" i.pcd | grep '^QUESTION' | sed -n "$1p" | cut -d' ' -f4; }

base='const int K := 2
type int with this > 0 positivo
func int aiuto(int n)
  result := n + 1
end
func int vista(int n)
  =? "il successivo di n"
  pre n >= 0
  result := n + 1
end
class c
  var int s := 0
  proc m(int n)
    =? "somma"
    s := s + n
  end
end
func int f(int n) pure
  =? "calcola f"
  post result >= 0
  var positivo p := 3
  for int i := 1 to 3
    if i > 2
      begin "dentro"
        =? "aumenta p"
        post p > 0
        p := p + K
      end
    end
  end
  result := aiuto(n) * K + vista(n) + p
end'
n(){ printf '%s\n' "$base" | sed "$2" | imp "$1"; }       # n <domanda> <sed>
F="$(n 3 '')"; B="$(n 4 '')"; V="$(n 1 '')"; M="$(n 2 '')"
esito "impronta: 8 cifre" 1 "$(printf %s "$F" | grep -cE '^[0-9a-f]{8}$')"
uguale(){ esito "uguale: $1" "$2" "$(n "$3" "$4")"; }
diverso(){ local x; x="$(n "$3" "$4")"; if [ "$x" != "$2" ] && [ -n "$x" ]; then ok=$((ok+1)); else no=$((no+1)); echo "FAILED  diverso: $1 ($x)"; fi; }
uguale  "commenti e righe vuote"      "$F" 3 's/^  for /\n  -- un commento\n  for /'
uguale  "righe prima"                 "$F" 3 '1i -- prima\n\n'
uguale  "un blocco prima (nomi nascosti, etichette)" "$F" 3 '1i if true\n  var int z := 1\n  begin\n    ? z\n  end\nend'
uguale  "esito scritto"               "$F" 3 's/"calcola f"/"calcola f" ok #12345678/'
uguale  "corpo di una func con domanda" "$F" 3 '9s/n + 1/1 + n/'
uguale  "una legge"                   "$F" 3 '$a law f.x(int n) f(n) >= 0'
uguale  "aiuto dichiarata dopo"       "$F" 3 '3,5d;$a func int aiuto(int n)\n  result := n + 1\nend'
diverso "la frase"                    "$F" 3 's/calcola f/calcola F/'
diverso "il corpo"                    "$F" 3 's/i > 2/i > 1/'
diverso "un post"                     "$F" 3 's/result >= 0/result > 0/'
diverso "un parametro"                "$F" 3 's/f(int n) pure/f(int! n) pure/'
diverso "il risultato"                "$F" 3 's/func int f/func int! f/'
diverso "una costante"                "$F" 3 's/K := 2/K := 3/'
# change redef-e-liskov: LISKOV 1 non conta (un .pcd di prima da' le stesse impronte), not liskov e redef si'
lk='class B not liskov
  var any x
end
class c(B)
  =? "tiene x"
  redef int x
  proc p(int a)
    x := a
  end
end'
l(){ printf '%s\n' "$lk" | sed "$1" | imp 1; }
L="$(l '')"
esito "redef: 8 cifre" 1 "$(printf %s "$L" | grep -cE '^[0-9a-f]{8}$')"
for q in 's/redef int x/redef int! x/' '/redef int x/d' 's/class B not liskov/class B/;/redef/d' 's/class c(B)/class c(B) not liskov/'; do
  x="$(l "$q")"; if [ -n "$x" ] && [ "$x" != "$L" ]; then ok=$((ok+1)); else no=$((no+1)); echo "FAILED  redef e liskov: $q ($x)"; fi
done
# change liskov-sui-membri: promettere un membro cambia l'impronta solo in una classe aperta; un motivo sempre
esito "liskov su un membro di una classe normale" "$L" "$(l '/^class c/,$s/p(int a)/p(int a) liskov/')"
for q in 's/  var any x/  var any x liskov/' 's/B not liskov/B not liskov : "m"/' '/^class c/,$s/p(int a)/p(int a) liskov : "m"/'; do
  x="$(l "$q")"; if [ -n "$x" ] && [ "$x" != "$L" ]; then ok=$((ok+1)); else no=$((no+1)); echo "FAILED  liskov sui membri: $q ($x)"; fi
done
esito "liskov scritto non cambia l'impronta" "$L" "$(l 's/class c(B)/class c(B) liskov/')"
esito "impronta di una classe scritta prima di LISKOV" 96aa88f5 "$(printf 'class A\n  proc p()\n  end\nend\nclass c(A) <A>\n  =? "x"\n  proc p()\n  end\nend\n' | imp 1)"
diverso "un tipo"                     "$F" 3 's/this > 0/this > 1/'
diverso "una func senza domanda"      "$F" 3 '4s/n + 1/1 + n/'
diverso "il contratto di una func con domanda" "$F" 3 's/pre n >= 0/pre n > 0/'
diverso "la frase di una func con domanda"     "$F" 3 's/il successivo di n/il successivo/'
diverso "la domanda di un blocco dentro"       "$F" 3 's/aumenta p/aumenta/'
diverso "il corpo di vista, per vista" "$V" 1 '9s/n + 1/1 + n/'
diverso "un metodo"                   "$M" 2 's/s + n/n + s/'
diverso "un blocco"                   "$B" 4 's/p + K/p - K/'
diverso "una costante, nel blocco"    "$B" 4 's/K := 2/K := 3/'
uguale  "fuori dal blocco"            "$B" 4 's/i > 2/i > 1/'
esito   "uguale: corpo separato" "$V" "$(printf '%s\n' "$base" | sed '6s/$/ .../;7,10d;$a ... func vista\n  =? "il successivo di n"\n  pre n >= 0\n  result := n + 1\nend' | imp 1)"
# change istruzione-state: contano lo stato e l'oggetto, non le etichette ne' la riga
base='import file
func int s(file.File! f)
  =? "a"
  state f.Opened
  switch state f
    case Readable
      result := 1
  end
end'
F="$(n 1 '')"
diverso "lo stato di state"           "$F" 1 's/f.Opened/f.Closed/'
diverso "lo stato di un case"         "$F" 1 's/Readable/Writable/'
uguale  "la riga di switch state"     "$F" 1 's/^  state f.Opened/&\n\n/'
# la ricorsione, diretta e fra due funzioni
esito "ricorsione" 1 "$(printf 'func int a(int n)\n  =? "a"\n  result := b(n)\nend\nfunc int b(int n)\n  result := a(n) + b(n)\nend\n' | imp 1 | grep -c .)"

# --- la domanda di una classe (change domande-classi)
base='const int K := 2
func int aiuto(int n)
  result := n + 1
end
class nonno
  proc saluta()
    ? "ciao"
  end
end
class base(nonno)
  var int b := 1
  func int m(int n)
    pre n > 0
    result := n
  end
end
class conto(base)
  =? "un conto"
  var int s := K
  with s > 0 Attivo
    proc preleva(int n)
      s := s - n
    end
  end
  invariant s >= 0
  proc versa(int n)
    =? "aggiunge n"
    pre n > 0
    s := s + aiuto(n)
  end
  func int doppio(int n)
    result := n * 2
  end
  func int fuori(int n) ...
end
... func conto.fuori
  result := n + 7
end'
F="$(n 1 '')"; V="$(n 2 '')"
esito "classe: 8 cifre" 1 "$(printf %s "$F" | grep -cE '^[0-9a-f]{8}$')"
uguale  "classe: commenti e righe prima" "$F" 1 '1i -- prima\n\n'
uguale  "classe: righe vuote dentro"     "$F" 1 's/^  invariant /\n  -- nota\n  invariant /'
uguale  "classe: leggi e test"           "$F" 1 '$a law conto.x(int n) n = n\ntest conto for each [1]'
uguale  "classe: un nome del modulo in piu'" "$F" 1 '$a func int altra()\n  result := 1\nend'
uguale  "classe: corpo di un metodo con domanda" "$F" 1 's/s + aiuto(n)/aiuto(n) + s/'
uguale  "classe: corpo separato o no"    "$F" 1 's/fuori(int n) \.\.\./fuori(int n)\n    result := n + 7\n  end/;/^\.\.\. func/,$d'
diverso "classe: la frase"               "$F" 1 's/un conto/il conto/'
diverso "classe: un attributo"           "$F" 1 's/s := K/s := K + 1/'
diverso "classe: un metodo"              "$F" 1 's/n \* 2/n * 3/'
diverso "classe: un corpo separato"      "$F" 1 's/n + 7/n + 8/'
diverso "classe: lo stato"               "$F" 1 's/with s > 0/with s > 1/'
diverso "classe: l'invariante"           "$F" 1 's/s >= 0/s >= 1/'
diverso "classe: contratto di un metodo con domanda" "$F" 1 '/aggiunge n/,/pre/s/pre n > 0/pre n > 1/'
diverso "classe: frase di un metodo"     "$F" 1 's/aggiunge n/aggiunge/'
diverso "classe: una costante"           "$F" 1 's/K := 2/K := 3/'
diverso "classe: un metodo della base"   "$F" 1 's/^    result := n$/    result := n + 0/'
diverso "classe: la base della base"     "$F" 1 's/"ciao"/"ehi"/'
diverso "classe: le basi"                "$F" 1 's/conto(base)/conto(nonno)/'
diverso "classe: il corpo del metodo, per lui" "$V" 2 's/s + aiuto(n)/aiuto(n) + s/'
uguale  "classe: un altro metodo, per lui"     "$V" 2 's/n \* 2/n * 3/'
# la base ha una sua domanda: contano firme e contratti dei suoi metodi, non i corpi
base="$(printf '%s\n' "$base" | sed 's/^class base(nonno)/&\n  =? "la base"/')"; F="$(n 2 '')"
uguale  "base con domanda: un corpo"      "$F" 2 's/^    result := n$/    result := n + 0/'
diverso "base con domanda: un contratto"  "$F" 2 '/func int m/,/pre/s/pre n > 0/pre n > 1/'
diverso "base con domanda: una firma"     "$F" 2 's/func int m(int n)/func int m(int! n)/'
diverso "base con domanda: la frase"      "$F" 2 's/la base/base/'
diverso "base con domanda: un attributo"  "$F" 2 's/b := 1/b := 2/'
base='class [int dim] g
  =? "generica"
  var int s := dim
end'
F="$(n 1 '')"
diverso "classe generica: il corpo"       "$F" 1 's/:= dim/:= dim + 1/'
diverso "classe generica: i parametri"    "$F" 1 's/int dim/int! dim/'

# --- errori
primo(){ printf "$1" > e.cpl; "$RADICE/cpl2-comp" e.cpl 2>&1 | head -1; }
dove="'=?' must be the first statement of a func, proc, method, class or begin block"
esito "errore: modulo"        "e.cpl:1:1: $dove" "$(primo '=? "x"\n')"
esito "errore: dopo un'istruzione" "e.cpl:3:3: $dove" "$(primo 'proc p()\n  ? 1\n  =? "x"\nend\n')"
esito "errore: dopo un pre"   "e.cpl:3:3: $dove" "$(primo 'proc p()\n  pre 1 = 1\n  =? "x"\nend\n')"
esito "errore: due"           "e.cpl:3:3: $dove" "$(primo 'proc p()\n  =? "x"\n  =? "y"\nend\n')"
esito "errore: in un if"      "e.cpl:2:3: $dove" "$(primo 'if true\n  =? "x"\nend\n')"
esito "errore: in una classe, dopo"  "e.cpl:3:3: $dove" "$(primo 'class c\n  var int x\n  =? "x"\nend\n')"
esito "errore: in una classe, due"   "e.cpl:3:3: $dove" "$(primo 'class c\n  =? "x"\n  =? "y"\nend\n')"
esito "errore: in un with di classe" "e.cpl:3:5: $dove" "$(primo 'class c\n  with 1 = 1\n    =? "x"\n  end\nend\n')"
sola="'-?' must be the only statement of a class body"
esito "errore: -? prima di un attributo" "e.cpl:2:3: $sola" "$(primo 'class c\n  -? "x"\n  var int x\nend\n')"
esito "errore: -? dopo un attributo"     "e.cpl:3:3: $sola" "$(primo 'class c\n  var int x\n  -? "x"\nend\n')"
esito "errore: -? dopo una domanda"      "e.cpl:3:3: $sola" "$(primo 'class c\n  =? "x"\n  -? "y"\nend\n')"
esito "errore: -? in un with di classe"  "e.cpl:3:5: $sola" "$(primo 'class c\n  with 1 = 1\n    -? "x"\n  end\nend\n')"
esito "errore: esito"         "e.cpl:2:10: after '=?' only 'ok', 'ko' or 'ask' is allowed, not 'forse'" "$(primo 'proc p()\n  =? "x" forse #3f2a91c0\nend\n')"
esito "errore: impronta"      "e.cpl:2:13: malformed fingerprint" "$(primo 'proc p()\n  =? "x" ok #3f2a\nend\n')"
esito "errore: senza impronta" "e.cpl:2:12: syntax error: unexpected end of line, expected a fingerprint" "$(primo 'proc p()\n  =? "x" ok\nend\n')"

# --- native auto: la libreria compilata senza la domanda vale ancora, e viceversa
if command -v "${CXX:-c++}" > /dev/null; then
  nat(){ cat <<E2
class nodo
  $1
  var int v := 0
  proc somma(int n) native auto
    $1
    pre n > 0
    var array[int] a := [n]
    begin
      $2
      a.Append(v)
    end
    for each int! x in a
      v := x + v
    end
  end
end
func int! pura(int! n) native auto
  $1
  post result > n
  result := n + 1
end
E2
  }
  printf 'import m\nvar m.nodo x := m.nodo()\nx.somma(3)\nx.somma(4)\n? x.v, " ", m.pura(1)\n' > u.cpl
  "$RADICE/cpl2-comp" u.cpl
  corri(){ "$RADICE/cpl2" -c u 2>&1; }
  nat '-- a' '-- b' > m.cpl; "$RADICE/cpl2-comp" --build m.cpl > b.txt 2>&1; atteso="$(corri)"; cp m_native.cpp senza.cpp
  esito "native: risultato" "$("$RADICE/cpl2" -c --no-native u)" "$atteso"
  nat '=? "a"' '=? "b"' > m.cpl; "$RADICE/cpl2-comp" m.cpl
  esito "native: libreria senza domanda, .pcd con" "$atteso" "$(corri)"
  "$RADICE/cpl2-comp" --build m.cpl > b.txt 2>&1
  esito "native: libreria con la domanda" "$atteso" "$(corri)"
  esito "native: stesso C++" "$(grep -v '^ *//' senza.cpp)" "$(grep -v '^ *//' m_native.cpp)"
  nat '-- a' '-- b' > m.cpl; "$RADICE/cpl2-comp" m.cpl
  esito "native: libreria con la domanda, .pcd senza" "$atteso" "$(corri)"
fi
echo "domande_test: $ok passed, $no failed"
[ "$no" = 0 ]
