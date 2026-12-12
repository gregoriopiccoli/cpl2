# Tasks

## 1. Misura di riferimento

- [x] 1.1 `Ir` callgrind di `fib(22)`, del ciclo di metodi, del programma vuoto e di un ciclo che costruisce istanze di una classe senza inizializzatori

## 2. Compilatore

- [x] 2.1 `cpl2.gram`: `var_init_apri` fra `ASSIGN` e `lexpr` nelle due regole di `var_list`; rigenerare `cpl2.c`/`cpl2.h` (lemon exit 0, nessun conflitto)
- [x] 2.2 `parser.c`: in una classe, posizione e `LINE` dell'intervallo, scope di funzione aperto durante l'espressione, `STORE x`/`POP`, `VAR x` davanti con `emit_rotate` (D1)
- [x] 2.3 Alla chiusura della classe: intervalli in fondo nell'ordine del testo, `PROC campi.init`/`ENDPARM` davanti, `ENDPROC`; niente se non ci sono inizializzatori
- [x] 2.4 Verificare con `./asm`: classe con e senza inizializzatori, `this`, un nome del modulo (`CLASSUSE`), più `var` in una riga, inizializzatore su più righe; p-code fuori dalle classi invariato

## 3. Interprete

- [x] 3.1 `classObj::campi` (cercato prima di `expandBaseClasses`), nomi con un punto non ereditati, elenco `inizializzatori` della gerarchia senza ripetizioni (D2)
- [x] 3.2 `eseguiInizializzatori` (`noinline`) in `costruisci` e `classObj::call`, prima di `Init` (D3)

## 4. Verifica

- [x] 4.1 `test/attributi_init.cpl`/`.out`: gli scenari della spec, un errore di tipo in un inizializzatore sotto `-c` (in un `try`: riga dell'inizializzatore, `Init` non chiamato), un inizializzatore che legge un attributo successivo (`nil`), costruzione con parametri per nome
- [x] 4.2 I `.out` che cambiano (stampe di istanze appena costruite): ogni differenza controllata e spiegata
- [x] 4.3 valgrind e GC sotto stress (`GC_MIN_OBJS=1`, ASan) su una costruzione in ciclo con contenitori negli attributi
- [x] 4.4 Callgrind: nessuna crescita per chiamata rispetto a 1.1
- [x] 4.5 `make && ./runtest` tutto verde
- [x] 4.6 `AGENTS.md`: inizializzatori nel paragrafo delle istanze e dei metodi speciali
