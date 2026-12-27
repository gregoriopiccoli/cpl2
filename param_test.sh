#!/bin/sh
# Prova del modulo param e della riga di comando dell'interprete (change modulo-param): gli argomenti non si possono dare
# a un programma di test/. Uso: make && ./param_test.sh [<interprete>]
qui=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d) || exit 2
trap 'rm -rf "$tmp"' EXIT
cd "$tmp" && exec python3 - "$qui" "${1:-$qui/interpreter}" <<'FINE'
import os, shutil, subprocess, sys
QUI, INT = sys.argv[1], os.path.abspath(sys.argv[2])
QUA = os.path.realpath(os.getcwd())
falliti = passati = 0

def esito(nome, atteso, avuto):
    global falliti, passati
    if atteso == avuto: passati += 1
    else: falliti += 1; print(f'param_test: FAIL {nome}\n  expected {atteso!r}\n  got      {avuto!r}', file=sys.stderr)

def compila(nome, testo):
    open(nome + '.cpl', 'w').write(testo)
    subprocess.run([QUI + '/compiler', nome + '.cpl'], check=True)

def lancia(*riga, prog=INT, dentro='', cwd=None, env=None):
    p = subprocess.run([prog, *riga], input=dentro.encode(), capture_output=True, cwd=cwd, env=env, timeout=60)
    return p.returncode, p.stdout.decode(errors='surrogateescape'), p.stderr.decode(errors='surrogateescape')

def prova(nome, riga, out, err='', rc=0, **k): esito(nome, (rc, out, err), lancia(*riga, **k))

# --- gli argomenti
compila('args', 'import param\nvar array[str] a := param.Args()\n?? a.Len\nfor each str s in a\n  ?? "|", s\nend\n? ""\n')
prova('nessuno', ['args'], '0\n')
prova('tutti', ['args', 'dati.txt', '-v', 'altro'], '3|dati.txt|-v|altro\n')
prova('spazi, vuoti, accenti', ['args', 'a b', '', 'perché', '*', '"'], '5|a b||perché|*|"\n')
prova('opzioni dell\'interprete dopo il programma', ['args', '-c', '--bench', '-h', '-g', '--', '-z'], '6|-c|--bench|-h|-g|--|-z\n')
prova('-- prima del programma', ['-c', '--', 'args', '-c'], '1|-c\n')
prova('programma che sembra un\'opzione', ['--', '-args.pcd', 'x'], '1|x\n') if shutil.copy('args.pcd', '-args.pcd') else None
prova('non UTF-8', ['args', b'\xff'.decode(errors='surrogateescape')], '1|\udcff\n')
prova('molti', ['args'] + ['x'] * 5000, '5000' + '|x' * 5000 + '\n')

# --- Count e Param
compila('conta', '''import param
? param.Count(), " ", param.Param(1), " ", param.Param(2), " ", param.Param(3), " ", param.Param(9)
? param.Count(true), " ", param.Param(2, true), " ", param.Param(3, true), " ", param.Param(4, full := true), " ", param.Param(5, true), " ", param.Param(-1)
? param.Param() = param.Param(0, true)
''')
prova('numeri', ['-c', 'conta', 'dati.txt', '-v', 'altro'], '3 conta dati.txt altro nil\n4 dati.txt -v altro nil nil\ntrue\n')
prova('numeri senza argomenti', ['conta.pcd'], '1 conta.pcd nil nil nil\n1 nil nil nil nil nil\ntrue\n')
compila('zero', 'import param\n? param.Param(0)\n')
prova('Param(0)', ['zero'], INT + '\n')

# --- Opt e Val
compila('opt', '''import param
for each str n in ["v", "-v", "--v", "tutto", "-tutto", "--tutto", "x", "o", "a b"]
  ?? param.Opt(n), " "
end
? ""
''')
prova('Opt', ['opt', '-v', '--tutto', '-o=1', 'x', '-a b'], 'true true false true false true false false true \n')
compila('val', '''import param
for each str n in ["o", "-o", "--o", "n", "v", "z", "lungo", "--lungo", "-lungo", "vuoto"]
  ?? "[", param.Val(n), "]"
end
? ""
''')
prova('Val', ['val', '-output=x', '-o=y', '-n5', '-v', '--lungo=a=b', '-vuoto=', 'z'], '[y][y][nil][5][][nil][a=b][a=b][nil][]\n')
prova('Val attaccato', ['val', '-output=x', '--nome', '-n', '-n=2'], '[utput=x][utput=x][nil][][nil][nil][nil][nil][nil][nil]\n')
prova('Val, vale il primo', ['val', '--o=2', '-o=1'], '[2][1][2][nil][nil][nil][nil][nil][nil][nil]\n')
compila('numero', 'import param\n? IntVal(param.Val("n"), 10) + 1\n')
prova('numero dato', ['numero', '-n=5'], '6\n')
prova('numero assente', ['numero'], '11\n')
prova('numero sbagliato', ['numero', '-n=5x'], '11\n')
compila('vuoto', 'import param\ntry\n  param.Opt("")\ncatch (error e)\n  ? e\nend\nparam.Val("")\n')
prova('nome vuoto', ['vuoto', 'a'], 'Opt: name cannot be empty\n', 'vuoto:7: Val: name cannot be empty\n', 1)

# --- i percorsi
compila('dove', 'import param\n? param.WorkingPath()\n? param.RunningProgram()\n')
os.makedirs('altra dir/giù')
shutil.copy('dove.pcd', 'altra dir/giù/dove.pcd')
VERO = os.path.realpath(INT)
prova('qui', ['dove'], f'{QUA}/\n{VERO}\n')
prova('in una sottocartella', ['altra dir/giù/dove'], f'{QUA}/altra dir/giù/\n{VERO}\n')
prova('assoluto', [QUA + '/dove'], f'{QUA}/\n{VERO}\n', cwd='/')
# lanciato dal PATH, da un collegamento, con os.Cd prima della domanda: sempre il file vero
compila('dopo_cd', 'import param, os\nos.Cd("/")\n? param.RunningProgram()\n')
os.symlink(VERO, 'collegato')
os.symlink(VERO, 'altra dir/interp_nel_path')
for nome, riga, amb in (('dal PATH', ['interp_nel_path', 'dove'], dict(os.environ, PATH=QUA + '/altra dir:' + os.environ['PATH'])),
                        ('da un collegamento', ['./collegato', 'dove'], None), ('dopo os.Cd', ['./collegato', 'dopo_cd'], None)):
    u = subprocess.run(riga, capture_output=True, text=True, env=amb)
    esito(f'RunningProgram {nome}', (0, VERO, ''), (u.returncode, u.stdout.split('\n')[-2], u.stderr))
prova('con ..', ['../dove'], f'{QUA}/\n{VERO}\n', cwd='altra dir')
prova('trovato nel PATH', ['dove'], f'{QUA}/\n{VERO}\n', prog='interpreter', env={**os.environ, 'PATH': os.path.dirname(VERO) + ':' + os.environ['PATH']}) if os.path.basename(VERO) == 'interpreter' else None

# --- la nota
compila('senza', '? "ok"\n')
NOTA = 'note: senza does not import param: its arguments are ignored: '
prova('nota', ['senza', '-c'], 'ok\n', NOTA + '-c\n')
prova('nota, piu\' argomenti e percorso', ['./senza.pcd', 'a', 'b'], 'ok\n', NOTA + 'a b\n')
prova('nessuna nota', ['-c', 'senza'], 'ok\n')
compila('errore', '? 1 div 0\n')
prova('nota dopo un errore', ['errore', 'a'], '', 'errore:1: integer division by zero\n' + NOTA.replace('senza', 'errore') + 'a\n', 1)
prova('niente nota se non parte', ['manca', 'a'], '', 'cannot open p-code file: manca.pcd\n', 1)
compila('usa', 'import args\n')
prova('param importato da un modulo', ['usa', 'a'], '1|a\n')

# --- con le altre opzioni
prova('interattiva', ['-i', 'args', '-c', 'x'], '2|-c|x\n2 args\n', dentro='? param.Args().Len, " ", param.Param(1)\n')
prova('interattiva senza programma', ['-i'], f'[] 1\n{QUA}/\n', dentro='import param\n? param.Args(), " ", param.Count()\n? param.WorkingPath()\n')
prova('--jit', ['--jit', 'args.cpl', 'x'], '1|x\n')
compila('leggi', 'import param\nfunc int! due()\n  result := 2\nend\ntest due() = 2\n? param.Args()\n')
prova('--laws', ['-l', 'leggi', '-l'], '[-l]\n', 'test: 1 passed, 0 failed\n')
rc, out, err = lancia('-b', 'args', 'x')
esito('misura', (0, True, True), (rc, out.count('1|x\n') > 1, 'note' not in err))
rc, out, err = lancia()
esito('istruzioni d\'uso', (1, '', True), (rc, out, 'usage: interpreter [options] <file.pcd> [arguments of the program]' in err))
rc, out, err = lancia('-h', 'args', 'x')
esito('help', (0, True, ''), (rc, 'import param' in out, err))
rc, out, err = lancia('-z', 'args')
esito('opzione sconosciuta', (1, '', 'unknown option: -z'), (rc, out, err.split('\n')[0]))

# --- in un contesto puro, e un modulo dell'utente con questo nome non si legge
compila('puro', 'import param\nfunc bool! verboso() pure\n  result := param.Opt("v")\nend\n? verboso()\n')
prova('puro', ['-c', 'puro', '-v'], 'true\n')

print(f'param_test: {passati} passed, {falliti} failed', file=sys.stderr)
sys.exit(1 if falliti else 0)
FINE
