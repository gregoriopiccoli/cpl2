# Tasks

## 1. Misure e copie di riferimento

- [x] 1.1 Prima di toccare il codice: callgrind `Ir` di `fib(22)` e di un ciclo di chiamate di metodo; copia nello scratchpad dei `.pcd` di ogni fixture di `test/` compilati con il compilatore attuale; verifica: numeri e copie salvati
- [x] 1.2 Con il compilatore attuale scrivere `test/pcd_vecchi/generici_0_0_2.cpl` (classe generica con vincolo, func generica, metodo generico, istanziati e chiamati anche per inferenza) e conservarne il `.pcd` compilato **ora** come `test/pcd_vecchi/generici_0_0_2.pcd`, con l'uscita attesa in `.out`; verifica: `./interpreter` lo esegue con quell'uscita

## 2. Grammatica e compilatore

- [x] 2.1 `cpl2.gram` (D1, D3): `generic_par ::= type ID` (azione: parametro valore) e `targ` con `INT_CONST`, `MINUS INT_CONST`, `STR_CONST`, `TRUE`, `FALSE`, `DATE_CONST` in `targ_list`; rigenerare `cpl2.c`/`cpl2.h`; verifica: lemon esce con 0 e nessun conflitto (altrimenti i ripieghi di D1/D3, annotati nel design)
- [x] 2.2 `parser.c` (D2): `parTipoAggiungi` con il genere valore -> `"dim=1"`; `classeApri`/`genericoFunzione`/`parTipoFunzione`/`parametroDiTipoFunz` tolgono il suffisso con `:` o `=`; `partipoValore` nello scope e il messaggio `'n' is a value parameter and cannot be declared` in `controllaNonParTipo`; verifica: `./asm` di `class [T, int dim] vector` mostra `INT_TYPE`, `GENERIC_CLASS vector T:0 dim=1`; `dim` in un metodo è `LOAD_PARTIPO vector dim`; gli scenari di compilazione di "Un parametro valore non si assegna né si ridichiara"
- [x] 2.3 Letterali negli argomenti (D3): `emitIntConst`/`emitMenoUnario` per gli interi (anche `-9223372036854775808`), `emitDateConst` per le date; verifica: gli scenari di "Argomenti letterali di un generico istanziato" (`generic-syntax`), `integer constant out of range` su un letterale troppo grande
- [x] 2.4 Il p-code dei sorgenti senza parametri valore non cambia; verifica: `cmp` di ogni `.pcd` di `test/` con le copie di 1.1

## 3. Interprete: template e istanziazione

- [x] 3.1 `pcodeGenericClass`/`pcodeGenericFunc` (D2, D4): leggono `nome=k`, `templateObj::tipiValore` (tracciati) presi dalla pila nell'ordine dei parametri; `print` del template con `int dim`; verifica: `? vector` stampa `<generic class m.vector[T, int dim]>`, il `.pcd` di 1.2 gira invariato
- [x] 3.2 Tipi ammessi alla dichiarazione (`controllaVincoli`, D4); verifica: gli scenari di "Tipi ammessi per un parametro valore"
- [x] 3.3 `istanzia` (D4): controllo del valore con le regole di `is` e il predicato `with`, cache con `valoriUguali`, nome con i valori (stringhe fra virgolette); verifica: gli scenari di "L'argomento di un parametro valore è un valore del suo tipo" e "Identità e nome delle istanziazioni con valori"
- [x] 3.4 `istanziaClasse`/`istanziaFunzione`: il parametro valore come membro costante con il tipo dichiarato, in `parametriTipo`; verifica: gli scenari di "Il parametro valore nel corpo è una costante" (l'esempio di `deptypes.cpl` corretto, `vector[int,7].dim`, `Dict`, il nome del modulo nascosto in una func)
- [x] 3.5 Ridefinizione dei metodi generici in `expandBaseClasses` (D8); verifica: gli scenari di "Ridefinizione di un metodo con parametri valore"

## 4. Inferenza

- [x] 4.1 `variabileTipo` di valore in `schemaFirma`, `deduci`/`deduciTipo`/`lega` con `valoriUguali` e senza allargamenti (D7); verifica: gli scenari di "L'inferenza deduce i parametri valore" e "I valori dedotti devono coincidere", senza e con `-c`
- [x] 4.2 Un metodo generico con un parametro valore chiamato per inferenza su un'istanza e con `inherited`; verifica: casi nella fixture di 5.1. **Fatto in parte**: nella fixture c'è il metodo con il valore esplicito (`d.m[3](2)`, anche con `inherited`). L'inferenza in un metodo è **rinviata a una change a parte**, per decisione dell'utente (2026-12-16): un nome del modulo nei tipi dei parametri di un metodo generico (`vector[T,n]`) non si trova quando il metodo viene istanziato dopo `ENDCLASS`. Il difetto c'era già prima di questa change ed è annotato in AGENTS.md e in deptypes.cpl

## 5. Test

- [x] 5.1 `test/parametri_valore.cpl` + `.out` per tutti i requisiti di `generic-value-parameters` (l'esempio di `deptypes.cpl` corretto, classi, func, metodi, inferenza, enum/str/date/bool, alias `with`), con i casi di errore a runtime in fondo dentro `try`/`catch`; `test/parametri_valore_err.cpl` compile-only con i casi non presi in un `try` (dichiarazioni: tipo non ammesso, ridefinizioni) e gli errori di compilazione nei commenti; verifica: `./runtest` passa
- [x] 5.2 `runtest` (o uno script accanto) esegue anche i `.pcd` conservati di `test/pcd_vecchi/` senza ricompilarli e ne confronta l'uscita con `.out` (AGENTS.md: richiesto dalla prima change che ne ha bisogno; qui serve a provare D2 anche senza bump); verifica: il `.pcd` di 1.2 passa, e fallisce se si altera la sua uscita attesa

## 6. verify, prestazioni, documentazione

- [x] 6.1 `verify.cpp` (D9): `vincoliGenerico` conta `=k`, nomi dei parametri con `find_first_of(":=")`, niente `funcGeneriche` con parametri valore; `test/verifica/parametri_valore.cpl` + `.ver`; verifica: `./verify --all` uguale al `.ver`, gli altri `.ver` invariati
- [x] 6.2 Le fixture `classi_generiche*`, `funzioni_generiche*`, `metodi_generici*`, `inferenza_generici*`, `generici_vincoli` passano invariate; verifica: `./runtest`
- [x] 6.3 Callgrind: `Ir` di `fib(22)` e del ciclo di metodi come in 1.1 (o differenza spiegata dal disassemblato di `procObj::call`); verifica: numeri nel rapporto finale
- [x] 6.4 `AGENTS.md` (paragrafo sui parametri valore accanto ai generici, l'operando `dim=1` e perché non c'è bump, i `.pcd` conservati e come `runtest` li esegue), `deptypes.cpl` (note aggiornate: fatto/non fatto, esempio corretto), `docs/` sui generici se ne parla; verifica: gli esempi scritti girano
- [x] 6.5 `make`, `./runtest`, `jit_test`, `cli_test`, `openspec validate --specs --strict`; verifica: tutto verde
