# Tasks

## 1. Riferimento

- [x] 1.1 Compilare in una copia scratch tutte le fixture di `test/` e `test/verifica/` e conservare i `.pcd`; verifica: un `.pcd` per ogni sorgente che compila

## 2. Token e grammatica

- [x] 2.1 `parser.c`: token unico `PUNTINI` per `...` e riga in `testiToken[]`; `cpl2.gram`: il variadico usa `PUNTINI`; verifica: lemon esce con 0, `.pcd` identici a 1.1
- [x] 2.2 `cpl2.gram`: regole di D2, rigenerare `cpl2.c`/`cpl2.h`; verifica: zero conflitti
- [x] 2.3 `tracciaBlocchi`, `testaCorpo` e testo della freccia (D6); verifica: un errore a fine file dopo `func int f() ...` non dà la nota `'func' opened here has no matching 'end'`

## 3. Sospensione e ripresa

- [x] 3.1 `emit.c`: staccare e riattaccare un pezzo del buffer; verifica: `make` senza warning nuovi
- [x] 3.2 `parser.c`: conservare scope, cornice, `old` e destinazione alla dichiarazione, riaprirli alla ripresa (D3); verifica: gli scenari di "Dichiarazione con il corpo separato"
- [x] 3.3 Inserimento a fine sorgente insieme a `CLASSUSE` (D4, D5); verifica: più corpi in ordine diverso dalle dichiarazioni, in una classe con inizializzatori, danno l'output del corpo sul posto
- [x] 3.4 I quattro errori di abbinamento; verifica: gli scenari della spec, con posizione e codice d'uscita

## 4. Test e documentazione

- [x] 4.1 `test/corpi_separati.cpl` + `.out` (func, proc, metodi, generici, stati, `pure`, `local`, `<f>`, freccia, `old`, `inherited`, errori a runtime) e `test/corpi_separati_err.cpl`; verifica: `./runtest`
- [x] 4.2 `test/verifica/corpi_separati.cpl` + `.ver`; verifica: `./verify_test.sh`, stessi esiti del corpo sul posto
- [x] 4.3 Ricompilare tutte le fixture; verifica: `.pcd` identici a 1.1
- [x] 4.4 Manuali `parametri`, `classi`, `contratti` e `AGENTS.md`; verifica: esempi rieseguiti
