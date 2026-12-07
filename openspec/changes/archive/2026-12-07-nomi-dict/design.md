# Design: accessore `Dict` e modulo `builtin`

## Context

- `o.X` si compila in `LOADX X`, con la cache in linea (`cachePos`) e, a runtime, `load()` del
  valore: `instanceObj::load` (membro, poi `leggiAccessore`), `classObj::load`, `contextObj`/moduli,
  `enumType::load`, `caricaNativo` per i tipi con metodi built-in (metodo, poi accessore
  `get_X`), `load not implemented` per gli altri.
- I nomi di un contesto stanno nel suo **layout** (`nomi` per posizione). Un'istanza usa il layout
  della sua classe, che dopo `expandBaseClasses` contiene anche gli ereditati; un modulo usa il
  proprio, che cresce a ogni dichiarazione. I nomi nascosti hanno un punto (`campi.init`,
  `catch.e`, `old.x`).
- I metodi built-in di un tipo sono in `metodiNativi()[tipo].fabbriche` (nome -> fabbrica); i nomi
  si leggono senza costruire i `cppFunc` (la tabella diventa "pronta" solo alla prima ricerca).
- `theBuiltIn` e' un `builtInContainer` (un `contextObj`, superlevel finale di ogni modulo); il suo
  `store` assegna senza controllo, quindi oggi `At := 5` a livello di modulo sovrascrive il built-in;
  `print()` e' quello generico dei contesti (elenca i nomi).
- `thismodule` e' un token che emette `THISMODULE` (123); il lessico in `getTokenCodeFromString`
  distingue maiuscole e minuscole (`dict` e' `TOK_DICT`).

## Goals / Non-Goals

**Goals:**
- `v.Dict` su qualunque valore, senza toccare `LOADX`, la sua cache, `caricaNativo` ne' il costo di
  nessun altro accesso.
- Un solo punto da estendere quando un tipo riceve metodi (gli `int` con `Print`/`Format`).
- `builtin` come nome del contesto dei built-in, con le regole di un modulo nativo.

**Non-Goals:**
- Un ordine dei nomi (ordinarli e' lavoro del programma); i valori (un dict nome -> valore).
- `Dict` sui frame di proc/func/metodo: non sono valori raggiungibili dal sorgente.
- `builtin` nei tipi (`btype ::= dottedid`: `catch (builtin.error e)` resta un errore di sintassi).
- Gli altri accessori built-in (`Year`, `Message`, ...).

## Decisions

### D1. `Dict` e' un token e si compila in un pcode proprio, non in `LOADX Dict`

Il lessico riconosce `Dict` come `TOK_DICTNOMI` (riga in `testiToken[]`: `reserved word 'Dict'`).
La grammatica aggiunge, accanto a ogni forma di lettura `... DOT ID` di `ref`, la gemella
`... DOT DICTNOMI` che emette il prefisso come oggi e poi `NOMI` (138, senza operando, non in
`pcodejump[]`):

```
ref ::= ref DOT DICTNOMI.            ref ::= STR_CONST DOT DICTNOMI.
ref ::= LPAR expr RPAR DOT DICTNOMI. ref ::= array_const DOT DICTNOMI.
ref ::= dict_const DOT DICTNOMI.     ref ::= tuple_const DOT DICTNOMI.
ref ::= DATE_CONST DOT DICTNOMI.
```

Non c'e' una forma con `ASSIGN`, quindi `o.Dict := x` e' un errore di sintassi; essendo un token,
`Dict` non puo' essere un `ID` in nessuna dichiarazione, e il suggerimento sulla parola riservata
gia' esistente scatta da se'. Da verificare all'apply: lemon senza conflitti.

*Alternativa scartata:* `LOADX Dict` intercettato in ogni `load()` o in `caricaNativo`. Avrebbe
aggiunto un confronto a percorsi caldi o richiesto di toccare ogni `load`, e la cache di `LOADX`
avrebbe dovuto sapere che `Dict` non e' uno slot. Con un pcode proprio nessun altro accesso cambia.

### D2. Un solo virtuale: `obj::nomiDefiniti(vector<int>&)`

`pcodeNomi::exec` sostituisce il valore in cima con un `arrayObj` marcato con il tipo
`array[str]` (lo stesso oggetto tipo usato per `Keys()`), riempito con gli `strObj` dei nomi
interni che `nomiDefiniti` raccoglie, scartando quelli con un punto e `Dict` (difesa: un pcode
scritto a mano potrebbe dichiararlo). Ridefinizioni:

| oggetto | nomi |
|---|---|
| `obj` (default) | i metodi built-in del suo tipo: `nomeTipoMetodi()` (virtuale, `nullptr` di default) -> `metodiNativi()[nome].fabbriche`; nessuna tabella: niente |
| `strObj`, `arrayObj`, `dictObj`, `tuplaObj`, `dateObj`, `datetimeObj`, `clocktimeObj`, `erroreObj` | solo `nomeTipoMetodi()` = `"str"`, `"array"`, ... (lo stesso nome che passano a `caricaNativo`) |
| `contextObj` (moduli, moduli nativi, `builtin`) | i nomi del layout nelle posizioni dichiarate |
| `classObj` | i nomi del suo layout (propri + ereditati) |
| `instanceObj` | i nomi del layout della classe, anche negli slot non ancora materializzati |
| `enumType` | i valori, in ordine di dichiarazione |

Quando `int` avra' metodi, basta `NATIVE_METHODS(int)` e `nomeTipoMetodi()` in `intObj`: `Dict`
li elenca senza altre modifiche. I nomi degli accessori built-in compaiono come `get_Len`, perche'
si leggono le fabbriche e non la tabella `accessori`.

### D3. `builtin` e' un token che emette `BUILTIN_MOD`

`ref ::= BUILTIN.` emette `BUILTIN_MOD` (139, `MAX_PCODE` 139, non in `pcodejump[]`), che spinge
`theBuiltIn`. Poi `LOADX`/`CALL`/`NOMI` funzionano come su `thismodule`: `builtInContainer`
restituisce gia' `nullptr` da `contestoPosizionale()`, quindi la cache di `LOADX`/`STOREX` non lo
scavalca. `builtInContainer::print()` restituisce `<module builtin>`; il suo `load` di un nome
assente resta `<nome> name not found`.

### D4. `builtInContainer::store` rifiuta sempre

Diventa `throw domain_error("builtin: names of a native module cannot be assigned")`, lo stesso
testo di `nativeModuleObj::store` con il nome del modulo. La registrazione dei built-in passa da
`add` (`adx`), non da `store`, quindi non cambia. Cosi' `builtin.At := 1` fallisce, e anche
`At := 5` quando nessun contesto piu' interno dichiara `At` (la ricerca risale fino a
`theBuiltIn`): e' un cambiamento di comportamento voluto, perche' sovrascrivere un built-in
valeva per tutto il processo, compresi gli altri moduli. Un nome locale uguale a un built-in si
assegna come prima (non arriva a `theBuiltIn`).

### D5. Nessun ordine

Si restituisce l'ordine in cui il layout o l'elenco li tiene (dichiarazione), ma la spec non lo
garantisce: i test stampano gli elementi e confrontano con un dict, oppure contano.

## Risks / Trade-offs

- **Parole riservate nuove** (`Dict`, `builtin`): un sorgente che le usa come nome non compila piu'.
  Nessun `.cpl` del repository le usa (`builtin` compare solo nei commenti dei documenti di
  disegno). -> Messaggio con il suggerimento della parola riservata.
- **`At := 5` diventa un errore**: un programma che contava sulla sovrascrittura si ferma a runtime
  con un messaggio chiaro. -> Si dichiara il nome nel modulo (`var any At := 5`).
- **Instanza di una classe con layout cresciuto dopo** (impossibile dal sorgente): `nomiDefiniti`
  legge il layout della classe, quindi elenca i nomi attuali, come la lettura per posizione.
- **Costo**: nessun pcode esistente cambia; `NOMI` alloca un array e una stringa per nome, accettabile
  per un'introspezione. Verifica con callgrind solo per escludere regressioni (`fib(22)`, ciclo di
  metodi): `Ir` per chiamata invariati.
