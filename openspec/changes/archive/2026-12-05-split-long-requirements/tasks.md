# Tasks

## 1. Verifica dei requisiti nuovi

- [x] 1.1 Verificare a mano gli scenari aggiunti a `interpreter-cli` in una directory di appoggio con `x.pcd` e `a.b/c/x.pcd`: `./interpreter x.pcd -c`, `./interpreter x.pcd -g`, `./interpreter -c` (uso su stderr, exit 1), `./interpreter -h primo.pcd fib.pcd` (uso su stdout, exit 0), `./interpreter a.b/c/x`, `./interpreter ./x`, `./interpreter -b x` (misura `x.pcd`), `./interpreter manca` (`cannot open p-code file: manca.pcd`, exit 1)
- [x] 1.2 Verificare a mano gli scenari aggiunti a `interpreter-contexts`: con `PRINT_PCODE_EXECUTION` o con `./asm` controllare che `func int f(int a, int b)` con `var int s` legga `s` come `LOAD_LOCAL s 2`, e che `proc p(bool b)` con `var int x` in un `if` e `var int y` dopo dia `LOAD_LOCAL y 2` chiamata sia con `true` sia con `false`; la stampa di `test/istanza_print.cpl` corrisponde allo scenario dell'istanza
- [x] 1.3 Verificare a mano gli scenari aggiunti a `interpreter-pcodes` con programmi cpl2 equivalenti: la comprensione parallela `{v:w for each v:w in A : B}` (l'unica forma che emette `FOREACH_INIT 2`) su `{a:1}` e `[5]`, su `(1,2)` e `[3,4]`, su `[7]`/`["a"]` (termina) e `[7,8]`/`["a"]` (errore di lunghezze diverse), su `5` e `[1]` (errore di valore non iterabile); una comprensione `{k:v for each v,k in ...}` con una chiave intera che produce la chiave `"1"`

## 2. Validazione

- [x] 2.1 Rileggere ogni requisito accorciato accanto all'originale e controllare che la descrizione più i requisiti aggiunti dicano esattamente quello che diceva l'originale, senza comportamenti nuovi né persi; verificare con `openspec validate split-long-requirements --strict`

## Workflow follow-up

- Archiviare la change sincronizzando `interpreter-cli`, `interpreter-contexts` e `interpreter-pcodes`, poi verificare che `openspec validate --specs --strict` passi 30 su 30.
