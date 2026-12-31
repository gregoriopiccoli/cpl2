#!/bin/bash
# Ogni fixture completa di test/ gira importata da un programma in cui altri thread lavorano senza sosta (change
# thread-a-turno e thread-insieme): l'uscita deve restare la sua. Trova uno stato globale che non e' thread_local.
#   ./thread_parassiti.sh <interprete> <cartella> [<fixture>...]
# Fuori leggi (i test girano solo nel programma principale), param_mod (gli argomenti), thread_own, thread_generatori e
# native_own (provano "all threads are waiting", che qui non succede mai), import_se_stesso e var_default (il nome del
# modulo, qui cambiato). Con tutte ci vogliono una decina di minuti.
# L'interprete che serve e' compilato con -DSOSTA_A_OGNI_RIGA; accanto ci deve essere cpl2-comp.
interprete=$(realpath "$1"); mkdir -p "$2"; cart=$(realpath "$2"); shift 2
cd "$(dirname "$0")/test" || exit 1
cp -- *.cpl "$cart"
cat > "$cart/parassita.cpl" <<'P'
var bool basta := false shared
class [T] Pila
  var array[T] a := []
  invariant a.Len >= 0
  proc Metti(T x)
    post a.Len > 0
    a.Append(x)
  end
  func T Togli()
    pre a.Len > 0 : "vuota"
    result := a.Remove(a.Len - 1)
  end
  func str Print() pure
    result := "P" + Str(a)
  end
end
func int conta(int! n) generator
  for int i := 1 to n
    yield i
  end
end
func [T] int quanti(array[T]! a, T x)
  result := 0
  for each T y in a
    if y = x
      result := result + 1
    end
  end
end
proc gira(int! chi)
  var bool! fermo := false
  var int! giri := 0
  while not fermo
    giri := giri + 1
    var Pila[int] p := Pila[int]()
    var int! s := 0
    for each int g in conta(5)
      p.Metti(g * chi)
      s := s + g * chi
    end
    var str! t := Str(p) + Str({"a": 1.5}) + Str(|1, "b"|)
    try
      while true
        s := s - p.Togli()
      end
    catch (error e)
      if e.Message() <> "pre: vuota" or s <> 0
        raise(chi, "parassita: " + e.Message() + " " + Str(s))
      end
    end
    if t <> "P[" + Str(chi) + "," + Str(2 * chi) + "," + Str(3 * chi) + "," + Str(4 * chi) + "," + Str(5 * chi) + "]{a:1.5}|1,b|"
      raise(chi, "parassita: " + t)
    end
    if quanti([1, chi, 1], chi) < 1
      raise(chi, "parassita: quanti")
    end
    own basta
      fermo := basta
    end
  end
end
proc ferma()
  own basta
    basta := true
  end
end
P
"$(dirname "$interprete")/cpl2-comp" "$cart/parassita.cpl" || exit 1
prova(){
  x=$1
  # il nome puo' essere una parola riservata: il modulo si chiama x_<nome>, e l'uscita si confronta senza x_
  printf 'import parassita\nvar thread p1 := start parassita.gira(1), p2 := start parassita.gira(7)\nimport %s\nparassita.ferma()\nJoin([p1, p2])\n' "x_$x" > "$cart/zz_$x.cpl"
  mkdir -p "$cart/d_$x"; cp "$cart"/*.cpl "$cart/d_$x/" 2>/dev/null; cp "$cart/parassita.pcd" "$cart/d_$x/"; cp "$x.cpl" "$cart/d_$x/x_$x.cpl"
  (cd "$cart/d_$x" && timeout 100 "$interprete" -c --jit --path "$lib" "zz_$x" 2> ../zz_$x.e | sed "s/\\bx_$x\\b/$x/g" > ../zz_$x.u;echo ${PIPESTATUS[0]} > ../zz_$x.r)
  if cmp -s "$cart/zz_$x.u" "$x.out"; then echo "ok $x"; else echo "DIVERSO $x $(cat "$cart/zz_$x.r") $(head -c 200 "$cart/zz_$x.e" | tr '\n' ' ')"; fi
  rm -rf "$cart/d_$x"
}
export -f prova; lib=$(realpath ../lib); export cart interprete lib
if [ $# -gt 0 ]; then printf '%s\n' "$@"; else for f in *.out; do echo "${f%.out}"; done | grep -vx 'leggi\|param_mod\|thread_own\|thread_generatori\|native_own\|import_se_stesso\|var_default'; fi | xargs -P 6 -I{} bash -c 'prova {}' > "$cart/esiti"
grep -v "^ok" "$cart/esiti"
echo "thread_parassiti: $(grep -c '^ok' "$cart/esiti") uguali, $(grep -vc '^ok' "$cart/esiti") diversi"
