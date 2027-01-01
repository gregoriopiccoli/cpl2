#!/usr/bin/env python3
# change ipc-multithread: un server casuale (multithread o threads, uno o due oggetti, Serve() o tanti Serve(n)) e piu' clienti
# insieme, ognuno con chiamate casuali di cui si sa la risposta. Si controllano le risposte, quante chiamate insieme e i totali.
#   ./ipc_thread_casuali.py <primo seme> <quanti> <directory> <interprete>
import os, random, subprocess, sys, time
QUI = os.path.dirname(os.path.abspath(__file__))

SERVER = """import ipc
import time
var int totale := 0, insieme := 0, massimo := 0, oltre := 0, finiti := 0 shared
class guasto
  var int n
  proc Init(int x)
    n := x
  end
end
class punto
  var int x := 1
end
class Conti
  const int! quale
  const int! posti
  func int! entra()
    own insieme, massimo, oltre
      insieme := insieme + 1
      massimo := Max(massimo, insieme)
      if insieme > LIMITE
        oltre := oltre + 1
      end
    end
    result := 0
  end
  proc esci(int! n)
    own insieme, totale
      insieme := insieme - 1
      totale := totale + n
    end
  end
  func int! doppio(int! n)
    entra()
    result := n * 2
    esci(n)
  end
  func int! lento(int! n)
    entra()
    time.Sleep(n mod 5)
    result := n + 1
    esci(n)
  end
  func array[int]! lista(int! n)
    entra()
    var array[int]! a := []
    for int i := 1 to n
      a.Append(i)
    end
    result := a
    esci(n)
  end
  func any eco(any x, any y := nil)
    result := [x, y]
  end
  proc rompi(int! n)
    raise(guasto(n), "rotto " + Str(n))
  end
  proc finito()
    var bool! ultimo := false
    own finiti
      finiti := finiti + 1
      ultimo := finiti = CLIENTI
    end
    if ultimo
      SERVERS
    end
  end
end
"""
def server(r, nome, clienti):
    quanti = r.choice([1, 1, 2]); posti = [r.choice([1, 2, 3, 8, None]) for _ in range(quanti)]
    limite = 10**6 if None in posti else sum(posti)
    nomi = [f'{nome}_{j}' for j in range(quanti)]
    t = SERVER.replace('  const int! quale\n  const int! posti\n', '').replace('LIMITE', str(limite)).replace('CLIENTI', str(clienti)).replace('SERVERS', '\n      '.join(f's{j}.Unregister()' for j in range(quanti)))
    t += 'const Conti! c := Conti()\n'
    for j, p in enumerate(posti):
        come = 'multithread := true' if p is None else r.choice([f'threads := {p}', f'multithread := true, threads := {p}'])
        t += f'const any s{j} := ipc.Register("{nomi[j]}", c, {come})\n'
    t += r.choice(['var int! n := ipc.Serve()\n', f'var int! n := 0\nwhile ipc.Servers(group := "").Len >= 0 and not ({" and ".join(f"Str(s{j}).Right(7) = {chr(34)}closed>{chr(34)}" for j in range(quanti))})\n  n := n + ipc.Serve({r.choice([0, 1, 20])})\nend\nn := n + ipc.Serve()\n'])
    t += 'own totale, insieme, oltre\n  ? n, " ", totale, " ", insieme, " ", oltre\nend\n'
    return t, nomi
def cliente(r, nomi, ultimo):
    t = ['import ipc', 'import GEO' if False else 'class guasto', '  var int n', 'end']
    t += [f'var any c{j} := ipc.Object("{n}")' for j, n in enumerate(nomi)]; attese = []; somma = 0; servite = 0
    for _ in range(r.randint(10, 60)):
        c = f'c{r.randrange(len(nomi))}'; n = r.randint(0, 9); z = r.randrange(6); servite += 1
        if z == 0: t.append(f'? {c}.doppio({n})'); attese.append(str(n * 2)); somma += n
        elif z == 1: t.append(f'? {c}.lento(n := {n})'); attese.append(str(n + 1)); somma += n
        elif z == 2: t.append(f'? {c}.lista({n})'); attese.append('[' + ','.join(map(str, range(1, n + 1))) + ']'); somma += n
        elif z == 3: t.append(f'? {c}.eco("a{n}", y := [{n}, |1, {n}|])'); attese.append(f'[a{n},[{n},|1,{n}|]]')
        elif z == 4: t += ['try', f'  {c}.rompi({n})', 'catch (error e)', '  ? e', 'end']; attese.append(f'rotto {n}')
        else: t += ['try', f'  {c}.manca{n}()', 'catch (error e)', '  ? e.Message().Right(9)', 'end']; attese.append('not found')
    t.append('c0.finito()')
    return '\n'.join(t) + '\n', '\n'.join(attese) + '\n', somma, servite + 1

def prova(seme, d, igc):
    r = random.Random(seme); nome = f'mt{seme}'; k = r.randint(1, 6)
    t, nomi = server(r, nome, k); open(f'{d}/{nome}.cpl', 'w').write(t)
    cl = [cliente(r, nomi, False) for _ in range(k)]; file = [f'{nome}c{i}' for i in range(k)]
    for f, c in zip(file, cl): open(f'{d}/{f}.cpl', 'w').write(c[0])
    x = subprocess.run([QUI + '/cpl2-comp'] + [f'{d}/{f}.cpl' for f in [nome] + file], capture_output=True, text=True)
    if x.returncode: return 'NON COMPILA ' + x.stderr[:400]
    amb = dict(os.environ, CPL2_IPC_DIR=f'{d}/ipc'); uno = lambda f, i: subprocess.Popen([i, '-c', f], env=amb, cwd=d, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    s = uno(nome, igc); tutti = [s]
    try:
        for _ in range(3000):
            if all(os.path.exists(f'{d}/ipc/{n}.srv') for n in nomi) or s.poll() is not None: break
            time.sleep(.01)
        time.sleep(.02); pp = [uno(f, igc) for f in file]; tutti += pp
        for i, p in enumerate(pp):
            o, e = p.communicate(timeout=120)
            if o + e != cl[i][1]: return f'CLIENTE {i}\n{o[-400:]}{e[-400:]}\n--- atteso\n{cl[i][1][-400:]}'
        o, e = s.communicate(timeout=120)
    except subprocess.TimeoutExpired: return 'FERMO'
    finally:
        for p in tutti:
            if p.poll() is None: p.kill()
    atteso = f'{sum(c[3] for c in cl)} {sum(c[2] for c in cl)} 0 0\n'
    return '' if o + e == atteso else f'SERVER {o[-400:]}{e[-800:]} atteso {atteso}'

if __name__ == '__main__':
    d = os.path.abspath(sys.argv[3]); os.makedirs(d, exist_ok=True); male = 0
    for seme in range(int(sys.argv[1]), int(sys.argv[1]) + int(sys.argv[2])):
        e = prova(seme, d, os.path.abspath(sys.argv[4]))
        if e: male += 1; print(seme, e)
    print(f'ipc_thread_casuali: {sys.argv[2]} programs, {male} wrong')
    sys.exit(1 if male else 0)
