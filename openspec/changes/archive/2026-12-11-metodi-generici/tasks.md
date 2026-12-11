# Tasks

## 1. Misure di riferimento

- [x] 1.1 Callgrind di `fib(22)` e del ciclo di metodi, copie dei `.pcd` di ogni fixture di `test/`; verifica: numeri e copie nello scratchpad

## 2. Compilatore

- [x] 2.1 `genericoFunzione` emette `GENERIC_FUNC` anche quando lo scope in cima è una classe; `parametroDiTipoFunz` ed `emitAccessoNome` emettono `LOAD_PARTIPO "U"` in un metodo, prima del controllo dei parametri della classe (D1); verifica: `./asm` di un metodo generico in una classe generica mostra `GENERIC_FUNC`, `LOAD_PARTIPO U`, `LOAD_PARTIPO B T`; gli errori di compilazione per `U := ...` e `var int U`
- [x] 2.2 Il p-code dei sorgenti senza metodi generici non cambia; verifica: `cmp` con le copie di 1.1 (attesi diversi solo `generici_vincoli.pcd` e `funzioni_generiche_err.pcd`)

## 3. Interprete

- [x] 3.1 `LOAD_PARTIPO` con un nome solo (D2); `contestoTipi` conserva gli argomenti; verifica: `U` nel corpo, nella firma e nel tipo del risultato, anche con un campo `U` nell'istanza
- [x] 3.2 Template di metodo (`GENERIC_FUNC` in una classe) e `templateLegato`, binding in `instanceObj::loadDirect`, `C.m[int]` non legato, `GENERIC_INST` sul template legato e su un metodo non generico (D3); verifica: gli scenari di "Un metodo generico è un template membro della classe", "L'istanziazione si lega all'istanza", "Errori di istanziazione dei metodi"
- [x] 3.3 Ricorsione dinamica; verifica: gli scenari di "Nel corpo la ricorsione passa dall'istanza"
- [x] 3.4 `metodoDelleBasi` e `inheritedObj` con i template, `inherited(args)` con gli argomenti correnti (D4); verifica: gli scenari di "inherited nei metodi generici" e l'errore con un numero diverso di parametri
- [x] 3.5 `expandBaseClasses`, `checkMetodiSpeciali`, `checkAccessori` (D5); verifica: gli scenari di "Ridefinizione e conflitti"

## 4. Test, verify, prestazioni

- [x] 4.1 Fixture `test/metodi_generici.cpl` + `.out` (requisiti di `generic-methods`, errori a runtime in fondo dentro `try`/`catch`), `test/metodi_generici_err.cpl` compile-only (errori a `ENDCLASS` e di compilazione nei commenti, un caso non preso); aggiornare `test/generici_vincoli.cpl` e `test/funzioni_generiche_err.cpl`; verifica: `./runtest` passa
- [x] 4.2 `verify.cpp` (D6) e `test/verifica/metodi_generici.cpl` + `.ver`; verifica: `./verify_test.sh` passa
- [x] 4.3 Callgrind: `fib(22)` e ciclo di metodi come in 1.1 (o differenza spiegata); verifica: numeri nel rapporto finale

## 5. Documentazione e chiusura

- [x] 5.1 `AGENTS.md` (paragrafo sui metodi generici, conteggio e lista del `COMMENT`: resta `invariant`), `docs/classi in cpl2.md` (sezione sui metodi generici, "Cosa non c'è ancora"), `docs/tipi in cpl2.md`; verifica: gli esempi della documentazione girano come scritto
- [x] 5.2 `make`, `./runtest`, `./verify_test.sh`, `./repl_test.sh`, `jit_test`, `openspec validate --specs --strict`; verifica: tutto verde
