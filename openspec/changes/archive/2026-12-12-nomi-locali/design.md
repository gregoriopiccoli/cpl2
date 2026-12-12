# Design

## Context

Motivazione in `proposal.md`; requisiti in `specs/`. Stato attuale rilevante:

- La grammatica accetta `local` in `vardecl ::= VAR type var_list local` (anche `const`) e in
  `funcdecl`/`procdecl` dopo `impl` (`local ::= LOCAL {emit(P_LOCAL);}`). `LOCAL` (79) non ha
  operando e non e' in `makePCode()`: va a `pcodeNotImpl`. Per una func/proc e' emesso **dentro** il
  corpo, dopo `ENDPARM`; per `var a, b := 2 local` uno solo, dopo l'ultimo nome.
- I nomi nudi non passano mai da `LOADX`/`STOREX`: nel modulo `LOAD_LOCAL`/`LOAD_MODULE`/`LOAD`
  (`contextObj::load`), nei metodi `methVars` -> `instanceObj::loadDirect`/`storeDirect`, che leggono
  lo slot della classe per posizione. `classObj::load` dopo `ENDCLASS` e' raggiunto solo dagli
  accessi qualificati (`C.x`).
- `layout::costante` (`vector<char>`, `mutable`) marca le costanti per posizione; `STOREX` sull'hit
  della cache lo legge gia' (`costanteSlot(cachePos)`); `expandBaseClasses` copia il bit ai membri
  ereditati; `aggiungi` azzera il bit di una posizione riusata; `FROM` copia il bit.
- `inheritedObj` ha `contestoPosizionale()` `nullptr` e trova il metodo con `metodoDelleBasi`, senza
  passare da `instanceObj::load`.

## Goals / Non-Goals

**Goals:**
- nessun costo sui nomi nudi, sulle chiamate e su `STOREX`; su `LOADX` un solo test sull'hit;
- il bit `local` vive accanto al bit `const`, nello stesso layout, con le stesse regole di
  ereditarieta' e riuso;
- p-code invariato per i sorgenti senza `local`.

**Non-Goals:**
- sola lettura tramite accessori `get_x` su un membro `local`;
- `local` sui template generici e sui loro metodi (resta il comportamento del corpo istanziato, non
  verificato in questa change);
- protezione dagli accessi per riflessione oltre a `Dict`.

## Decisions

### P-code: `LOCAL "<nome> <nome> ..."` dopo la dichiarazione

`local ::= LOCAL` non emette piu' nulla: controlla la posizione (scope di modulo senza blocchi aperti
o scope di classe, altrimenti l'errore contato) e alza `parserState::localePendente`.
- `vardecl`: i nomi della lista vengono raccolti mentre `var_list` si riduce (`varSenzaValore`,
  `varInitChiudi`); l'azione di `vardecl`, dopo `constChiudi` per `const`, emette `LOCAL "a b"` e li
  aggiunge a `scope::locali`.
- `funcdecl`/`procdecl`: l'azione emette `LOCAL f` dopo `ENDFUNC`/`ENDPROC` (dopo `ABSTRACT` per le
  astratte), con il nome salvato nello scope della funzione prima di `scopeChiudi`.

Perche': il runtime deve sapere a quali nomi si applica, e per le func il pcode dentro il corpo
girerebbe a ogni chiamata. Alternativa scartata: un flag nell'operando di `VAR`/`FUNC` (cambierebbe il
p-code di tutti i sorgenti e i loro parser). `LOCAL` senza operando (p-code vecchio) resta `pcode not
implemented`: nessun programma lo eseguiva con successo.

### Runtime: `layout::costante` diventa `layout::flag`

Un `vector<char>` di bit: `FLAG_COSTANTE` (1), `FLAG_LOCALE` (2). `costanteSlot`/`marcaCostante`
restano come funzioni sopra i bit; nuove `localeSlot`/`marcaLocale`; `aggiungi` azzera tutti i bit di
una posizione riusata; `expandBaseClasses` e `FROM` copiano/controllano i bit. `pcodeLocal` (nomi
internati al caricamento) marca i nomi nel contesto corrente: modulo o classe in costruzione (le
istanze usano `layoutProprio()` della classe, quindi vedono il bit). In ogni altro contesto (p-code
scritto a mano) e' l'errore `local is allowed only at module level and in a class body`.

### Dove si controlla

| Percorso | Controllo | Costo |
|---|---|---|
| nome nudo (modulo, metodi, `LOAD_MODULE`, `loadDirect`) | nessuno | 0 |
| `STOREX`, hit | il test esistente diventa `flag[pos] != 0`; il ramo freddo distingue const/local | 0 |
| `LOADX`, hit | `localeSlot(cachePos)` -> `erroreLocale` (`noinline`/`cold`) | ~+3-5 `Ir` |
| `LOADX`/`STOREX`, miss con contesto posizionale (moduli, istanze) | `posizioneDi` + bit prima di `load`/`store`; la posizione serve poi a `aggiornaCache` | trascurabile |
| `C.x` (`classObj::load`/`store`, contesto non posizionale) | bit quando la classe non e' in costruzione | percorso gia' lento |
| `FROM` | bit del nome nel modulo | freddo |
| `NOMI` (`Dict`) | salta i nomi col bit | freddo |
| `inheritedObj` | nessuno: non passa da `instanceObj::load` | 0 |

Il controllo **non** va in `contextObj::load`/`store`: servono anche ai nomi nudi del modulo.
L'hit di `LOADX` va controllato perche' la stessa riga puo' vedere oggetti diversi (`o.x` con `o` di
classi o moduli diversi) con lo stesso nome alla stessa posizione, `local` in uno solo.

Alternativa a costo zero per `LOADX`, solo se la misura la giustifica: lo slot `local` registra in
`layout::nomi` il nome con un bit di marcatura, cosi' `slotDichiarato(cachePos, x)` fallisce da solo;
ma `LOAD_LOCAL`/`LOAD_MODULE` per posizione di quei nomi devono usare il nome marcato (compilatore e
`moduloPerPosizione`). Piu' invasiva: si tiene in riserva.

Messaggio: `erroreLocale(intern, contesto)` chiama un virtuale freddo `descriviLocale()` del
contesto raggiunto: `class <modulo>.<Classe>` per istanze e classi (la classe dell'oggetto),
`module <nome>` per i moduli.

### Compilatore: `this.x` e `thismodule.x`

`scope::locali` (insieme di nomi) nello scope di classe e di modulo. Le azioni che emettono `THIS`/
`THISMODULE` ricordano la posizione nel buffer (come `refCatenaInizia`); `ref ::= ref DOT ID` e
`assegna_x ::= ref DOT ID ASSIGN`, se la catena e' appena iniziata da `THIS` in un metodo (scope di
classe sopra) o da `THISMODULE` (anche `this` fuori dalle classi) e il nome e' in `locali` dello scope
giusto, danno l'errore contato `'x' is local: use the bare name` (posizione con `ultimoId`). Un membro
`local` ereditato non e' noto al compilatore: resta l'errore a runtime.

### verify

`LOCAL` diventa un no-op in `passo()` (come `BEGIN`/`ENDBEGIN`): oggi ferma l'unita' come
`unsupported LOCAL`. `LOADX`/`STOREX` restano opachi: un accesso vietato e' un errore a runtime che
`verify` non modella (come oggi per i nomi inesistenti).

## Risks / Trade-offs

- [gcc smette di inlinare qualcosa sul percorso caldo, come gia' successo con `const`] -> callgrind
  prima/dopo su `fib(22)`, sul ciclo metodo/campo e su un ciclo di `LOADX` (`o.x` e `q1.x`);
  `erroreLocale` fuori linea; se `LOADX` cresce oltre ~5 `Ir` si passa al nome marcato.
- [qualche percorso per nome dopo `ENDCLASS` arriva a `classObj::load` da un nome nudo] -> verificarlo
  nell'implementazione (task dedicato) prima di mettere li' il controllo.
- [il messaggio nomina la classe dell'oggetto, non quella che dichiara il membro] -> scelta voluta
  (e' quella che il programmatore vede); documentata nella spec.
- [sessione interattiva: i nomi dei pezzi precedenti sono per nome] -> nomi nudi, quindi ammessi;
  `thismodule.x` di un pezzo precedente e' un errore a runtime, non di compilazione.

## Migration Plan

Nessuna: `LOCAL` non girava. I `.pcd` esistenti senza `local` restano validi; quelli con il vecchio
`LOCAL` senza operando continuano a fallire come prima e vanno ricompilati.
