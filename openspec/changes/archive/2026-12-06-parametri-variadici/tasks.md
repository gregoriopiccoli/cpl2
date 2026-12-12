# Tasks

## 1. Misura di riferimento

- [x] 1.1 Prima di toccare il codice: `Ir` callgrind di `fib(22)` e di un ciclo di chiamate di metodi posizionali, con lo stesso `.pcd` (annotare i numeri)

## 2. Compilatore: ordine dei parametri

- [x] 2.1 `parserState`: stato `parVA`/`parVD` della lista corrente, azzerato all'apertura della lista dei parametri
- [x] 2.2 Azioni di `pardecl`/`pardecla` e delle regole `...`/`*`: errori `only one '...' parameter is allowed`, `only one '*' parameter is allowed`, `parameter '<n>' follows the variadic parameter '<va>'`, `parameter '<n>' follows the named variadic parameter '<vd>'`, posizionati sul nome e contati
- [x] 2.3 Rigenerare `cpl2.c`/`cpl2.h` con lemon (exit 0, nessun conflitto) se la grammatica cambia

## 3. Interprete: dichiarazione

- [x] 3.1 `procParm`: `posVA`, `posVD`, `limite`; aggiornati dai pcode dei parametri
- [x] 3.2 `pcodeParmVA`/`pcodeParmVD` (`arrayType(T)`/`dictType(T)` costruito una volta, registrazione nel `procParm`, controllo d'ordine difensivo) e `case P_PARM_VA`/`P_PARM_VD` in `makePCode()`
- [x] 3.3 `procParm::print` e `firmaType` (`parametroFirma::variadico`, stampa `T nome ...`/`T nome*`/`T ...`/`T*`); `makeProcOrFunc` imposta il flag
- [x] 3.4 `firmaType::accettaSottotipo`: ignora i parametri variadici della firma candidata

## 4. Interprete: chiamate

- [x] 4.1 `initParms`: `parmCnt>limite` al posto di `pnp<parmCnt`, ramo freddo `initParmsVariadici`; contenitori vuoti marcati nel ramo "non passato"
- [x] 4.2 `abbinaArgomenti`: `posVA`/`posVD` opzionali (default -1), extra posizionali e nomi non dichiarati, errore `parameter '<n>' is variadic calling <f>`
- [x] 4.3 `initParmsPerNome`: costruisce i due contenitori (legati allo slot prima di riempirli, scrittura con `elemento()`)
- [x] 4.4 Verificare metodi e `Init` con variadici (posizionali e per nome)

## 5. Verifica

- [x] 5.1 `test/variadici.cpl`/`.out`: scenari della spec (extra, vuoti, default, nomi, misto, promozione, stampa, `is`), dict stampati con `Keys()`
- [x] 5.2 `test/variadici_err.cpl` (compile-only): rifiuti a runtime nei commenti (`pa(a:=[1,2])`, `pd(d:=1)`, elementi incompatibili sotto `-c`, `too many`/`not found` senza variadico), verificati a mano
- [x] 5.3 Errori d'ordine del compilatore verificati a mano (diagnostica, posizione, exit code) su sorgenti temporanei
- [x] 5.4 `parms.cpl` compila ed esegue con exit 0
- [x] 5.5 Callgrind dopo la modifica: `Ir` di `fib(22)` e del ciclo di metodi non superiori al punto 1.1
- [x] 5.6 `make && ./runtest` tutto verde
- [x] 5.7 `AGENTS.md`: `PARM_VA`/`PARM_VD` fuori dall'elenco dei non implementati (106 -> 108), paragrafo sui variadici (regole, firma, costo nullo, `abbinaArgomenti`)
