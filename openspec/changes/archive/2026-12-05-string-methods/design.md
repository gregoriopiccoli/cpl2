# Design

## Context

- `v.Nome` compila in `LOADX Nome`, che chiama `obj::load(intern)` sul valore (dopo l'inline
  cache, che vale solo per i contenitori: `contestoPosizionale()` di `strObj` è `nullptr`). Su
  `strObj` oggi è il `load` di `obj`: `load not implemented`. `v.Nome := x` è `STOREX`, cioè
  `obj::store`.
- `v.Nome(args)` è `LOADX Nome` seguito da `CALL n`: la chiamata trova sullo stack il valore
  letto e gli argomenti, quindi un metodo deve essere un oggetto chiamabile che porta con sé il
  ricevente.
- I built-in (`cppFunc` + macro `BUILTIN_FUNC`/`BUILTIN_PROC`/`END_BUILTIN`) hanno già firma,
  abbinamento posizionale/per nome (`builtinArgs`), check di tipo sempre acceso e stampa. I
  moduli nativi (`NATIVE_MODULE`) mostrano già come le stesse macro registrino altrove
  ridichiarando `bi_modulo` in un namespace.
- `ref` parte solo da `ID`, `result`, `this`, ...; un letterale stringa e `(expr)` sono `fact`.

## Goals / Non-Goals

**Goals:**
- Un registro generico (per tipo), usato ora solo da `str`, scritto con le macro dei built-in.
- Metodi di `str` a caratteri UTF-8, portabili (nessun locale, nessun `wchar_t`).
- `At`/`RAt` liberi e metodi con lo stesso codice.

**Non-Goals:**
- Metodi per altri tipi (array, date, ...): il registro li permette, non si scrivono ora.
- Metodi scritti in cpl2 su tipi base, override o estensione da sorgente.
- Un pcode di chiamata di metodo senza allocazione (vedi D3).
- Indici o slice sulle stringhe.

## Decisions

**D1 — Registro per tipo con fabbriche, come i moduli nativi.** `NATIVE_METHODS(str)` apre un
namespace che ridichiara `bi_modulo="str"` e un `bi_metodi=true`; `END_BUILTIN` registra la
fabbrica in `metodiNativi()` (nome del tipo -> nome interno -> fabbrica) invece che in
`theBuiltIn` o nel registro dei moduli. Le fabbriche di un tipo girano alla prima ricerca di un
metodo di quel tipo, a GC fermo; i `cppFunc` creati restano in una tabella `intern -> cppFunc*`
bloccata per tutto il processo e sbloccata in `releaseSysObjs` (come i frame e `theBuiltIn`).
`modulo` del `cppFunc` vale il nome del tipo, quindi la stampa esistente dà già
`<func str str.Left(not int count) -- built-in>`.
- *Alternativa scartata:* metodi come `virtual` di `strObj`. Ogni metodo ripeterebbe a mano
  firma, controllo degli argomenti e stampa, e un tipo nuovo non avrebbe nulla da riusare.

**D2 — Il metodo legato è un oggetto piccolo; il ricevente arriva al corpo come `self`.**
`metodoLegato : obj` tiene il ricevente e il `cppFunc` (entrambi tracciati dal GC); `call` e
`callPerNome` delegano al `cppFunc` passando il ricevente, `print` è quella del `cppFunc`. Nel
corpo C++ il ricevente è `self`, già col tipo C++ del tipo (`const string&` per `str`): il
namespace di `NATIVE_METHODS(str)` dichiara come leggerlo (`static_cast<strObj*>(o)->value`),
come `BI_VAL_*` fa per i parametri. Per i built-in senza ricevente il corpo non ha `self`.
- *Alternativa scartata:* mettere il ricevente sullo stack come primo argomento nascosto. Il
  `CALL n` del compilatore conta solo gli argomenti scritti, e i parametri per nome
  (`abbinaArgomenti`) si sposterebbero di uno.

**D3 — `strObj::load` alloca un metodo legato a ogni lettura.** È il costo di `s.Left(3)`: una
ricerca nella tabella e una `new`. È accettato per ora; se misure future lo mostrano rilevante,
un pcode `CALLX Nome n` (emesso per `ref DOT ID LPAR ... RPAR`, con ricaduta su `LOADX`+`CALL`
per i contenitori) può evitare l'allocazione senza cambiare il comportamento.

**D4 — Gli errori nel tipo che ha i metodi.** `strObj::load` cerca il nome: assente dà
`str: method '<nome>' not found`. `strObj::store` dà `str: i metodi non si assegnano`. Un tipo
senza metodi registrati non ridefinisce `load`/`store` e conserva gli errori di oggi.

**D5 — UTF-8 scritto a mano, in poche funzioni.** Una funzione valida e conta i caratteri, una
dà l'offset in byte del carattere k; una stringa non valida (byte di continuazione isolato,
sequenza troncata o troppo lunga, surrogati, oltre U+10FFFF) fa lanciare
`<metodo>: stringa UTF-8 non valida`. `At`/`RAt` (liberi e metodi) cercano in byte come oggi e
convertono il risultato in indice di carattere: un `find` UTF-8 valido non può combaciare a
partire da un byte di continuazione, quindi il passo `p+1` per le sovrapposte resta corretto.
`Left`/`Right`/`Substr` convertono gli indici di carattere in offset di byte e tagliano con
`substr`.

**D6 — Upper/Lower con una tabella Latin-1 implicita.** Si decodifica, si converte il code point
(ASCII `a`-`z` <-> `A`-`Z`; U+00E0–U+00FE <-> U+00C0–U+00DE tranne U+00F7/U+00D7) e si
ricodifica: i caratteri convertiti hanno la stessa lunghezza in byte, ma la ricodifica evita di
contarci. `ß` (U+00DF) e `ÿ` (U+00FF) non hanno corrispondente nel Latin-1 e restano. `Trim`
toglie solo ` `, `\t`, `\r`, `\n`, quindi lavora sui byte.

**D7 — Due regole di `ref` per il ricevente.**
`ref ::= STR_CONST DOT ID` emette `STR_CONST` e `LOADX`; `ref ::= LPAR expr RPAR DOT ID` emette
solo `LOADX` (l'espressione è già sullo stack). Provate su una copia di `cpl2.gram`: lemon
esce con 0 e nessun conflitto. Il resto della catena (`(...)`, `.Nome`, `[...]`) si aggancia
alle regole esistenti di `ref`. Il letterale da solo non diventa un `ref`, quindi `"a"[0]` e
`"a".x := 1` restano errori di sintassi; l'errore di assegnazione di D4 si raggiunge da una
variabile (`s.Left := 1`).

**D8 — Messaggi col nome nudo del metodo.** Come per i built-in (`At: ...`), gli errori di
argomento e quelli di D5/negativi iniziano con il nome del metodo (`Left: count negativo`),
senza il tipo; il tipo compare solo negli errori di D4, che riguardano il valore.

## Risks / Trade-offs

- [Le funzioni libere `At`/`RAt` cambiano risultato su testo non ASCII] → è la scelta richiesta
  (tutto a caratteri); le fixture attuali sono ASCII e non cambiano; la spec
  `builtin-functions` viene aggiornata.
- [Allocazione per chiamata di metodo] → D3, misurabile in seguito con callgrind.
- [Le fabbriche di un tipo girano durante l'esecuzione] → a GC fermo e una volta sola per tipo,
  come i moduli nativi.
