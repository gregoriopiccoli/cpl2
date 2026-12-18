# Tasks

## 1. Variadici e `Len`

- [x] 1.1 `dividiInUnita` (D1): un `PARM_VA` ha `t=T_OTHER`, `cls="#array"`, un `PARM_VD` `cls="#dict"`; `preparaUnita` crea il valore con `nonNil(p.t)`; verifica: in una proc con `int v ...` `v := nil` non dà errori di tipo
- [x] 1.2 `passo()`, caso `P_LOADX` (D2): `Len` su `#str`/`#array`/`#dict`/`#tuple` è un int `>= 0`, approssimato, senza effetti; verifica: `assert v.Len >= 0` e `assert d.Len >= 0` dimostrati, `var int! n := s.Len` senza obbligo aperto, `assert t.Len > 0` non dimostrato
- [x] 1.3 Riga 7 di `deptypes.cpl` (`var int l := values.Len`): non compare più nel rapporto

## 2. Parametri valore

- [x] 2.1 `leggiParametriValore` e la tabella `parametriValore`, chiamata da `dividiInUnita` su ogni `GENERIC_CLASS` (D3)
- [x] 2.2 `passo()`, caso `P_LOAD_PARTIPO` (D3): costante dell'unità in `Esec::valoriParametri`, ingresso con il nome del parametro; verifica: in `deptypes.cpl` `l > dim` e `dim - 1` dimostrati, il `pre 0<=idx<dim` con `int idx` confutato con `idx = nil, dim = 0`
- [x] 2.3 `deptypes.cpl`: `int! idx` in `Slice`/`Storeslice`; verifica: `./verify deptypes` dà `5 proved, 0 refuted, 0 not proved`, l'interprete stampa come prima
- [x] 2.4 Le note in fondo a `deptypes.cpl` registrano lo stato (2026-12-18)

## 3. Inferenza dei parametri valore (riga 41 di `deptypes.cpl`)

- [x] 3.1 `Val::modello`/`istTempl`/`istArgs`/`istTipo`, `ugualiVal`, `unisciVal`; `classiGeneriche` da ogni `GENERIC_CLASS`; `GENERIC_INST` su un template di classe e il costruttore (D4)
- [x] 3.2 `Var::modello`: `dichiara`/`scrivi` tengono il valore in uno slot dichiarato con un'istanziazione (D4)
- [x] 3.2b `Var::istTempl`/`istArgs`, `valoreModello`, `stessoTipo`: l'obbligo `type of x` su uno slot dichiarato con un'istanziazione (D4b); verifica: `var vector[int,10] d1 := vector[int,20]()`, `vector[str,10]` da `vector[int,10]`, `vector[int!,10]` da `vector[int,10]`, `d5 := vector[int,30]()` confutati e l'interprete con `-c` rifiuta ognuno; `vector[A,10]` uguale non elencato e accettato; un alias come argomento `not proved` e accettato dall'interprete
- [x] 3.2c Nelle funzioni (D4b): `istModulo`, `argomentiPortabili`, `istanziazioneModulo` in `leggiModulo`/`scrivi`; `modello`/`generica` per i template letti con `LOAD_MODULE`; verifica: `e1 := vector[int,20]()` in una proc confutato (l'interprete con `-c` lo rifiuta), `p(a, b)` con locali 10 e 20 in una proc confutato
- [x] 3.3 `leggiModelli`, `modelliFunz`, `controllaInferenza`, l'obbligo `infer n of p` (D5); verifica: `deptypes:41: infer n of p refuted`, la riga 37 (10 e 10) non elencata
- [x] 3.4 `calcolaStabili` e `effetti()` (D6); verifica: le `.ver` di `test/verifica/` invariate tranne `freccia_contratti` (due `not proved` -> `proved`, controllato a mano: `y` vale 2), `controesempi.cpl` con la stessa uscita, `rifiutato`, `blocchi_modulo`, `classi_modulo` escono con 1
- [x] 3.5 `test/verifica/inferenza_valori.cpl` + `.ver`: conflitto confutato, uguali non elencati, variabile scritta da una proc (`not proved`), argomento nil (nessun obbligo), i casi di 3.2b; `verify` esce con 1, l'interprete si ferma alla stessa riga con `cannot infer n of proc inferenza_valori.p: 10 and 20`

## 4. Il tipo dichiarato per i valori (interprete e verify)

- [x] 4.1 Interprete, `classObj::checkIstanziazioni` a `ENDCLASS` prima di `expandBaseClasses` (D7); verifica: `class D(v[int,10], v[int,20])` e `class E(v[int,10]) <v[int,20]>` si fermano alla riga di `end` con il messaggio; `doppia[int]` va, `doppia[str]` si ferma (in `test/parametri_valore.cpl` dentro un `try`); i due casi di dichiarazione annotati in `test/parametri_valore_err.cpl`; callgrind invariato
- [x] 4.2 Interprete, `deduciModello` segue `conformita()` (D8); verifica: `pp(conf, conf)` con `class conforme <piccola[int,3]>` stampa `pp 3` (prima `cannot infer T`); `test/parametri_valore.out` rigenerata (solo le righe nuove in fondo)
- [x] 4.3 `verify` (D9): `istDich`, `istNonNil`, `valoreDichiarato`, `valutaTipi` con le istanziazioni, `controllaInferenza` con i nil e `altro`, `valoreModello` con nil e `!`; verifica: i casi di `test/verifica/inferenza_funzioni.cpl` (nuovo: i casi nelle funzioni spostati da `inferenza_valori.cpl`), ognuno confutato eseguito in `controesempi.cpl` con la stessa riga e il messaggio dell'interprete; in `inferenza_valori.cpl` `p(v1, w)` dopo `cambia()` non è più elencato (certamente giusto)

## 5. Test e documentazione

- [x] 5.1 `test/verifica/tipi.cpl`: l'esempio opaco con `s.At("a")` (stessa `.ver`), casi `lunghezza` e `variadici`
- [x] 5.2 `test/verifica/parametri_valore.cpl`: commento aggiornato, caso `Ultimo()` (`pre dim > 0`, `dim - 1` dimostrato); `.ver` rigenerata
- [x] 5.3 Le altre `.ver` di `test/verifica/` danno gli stessi esiti (le differenze di tre controesempi in `aritmetica`, `chiamate`, `contratti` ci sono anche con il `verify` di prima: dipendono da z3); `./runtest` passa (177)
- [x] 5.4 AGENTS.md: sezione `verify` (variadici, `Len`, parametri valore, inferenza, variabili stabili, tipo dichiarato), classi generiche (D7, con l'eccezione sul p-code vecchio), inferenza (D8); note in fondo a `deptypes.cpl` (riga 41)
