# Proposta: l'accessore `Dict` con i nomi definiti di ogni valore, e il modulo `builtin`

## Why

Un programma oggi non ha modo di sapere quali nomi definisce un oggetto: gli attributi e i metodi
di un'istanza, i nomi di un modulo, i valori di un enum, i metodi di una stringa. Serve
un'introspezione uniforme, valida su tutto quello che esiste, compresi i tipi che in futuro avranno
metodi (`Print`, `Format` sugli interi). I built-in, poi, non hanno un nome con cui raggiungerli:
`builtin.` esiste solo nella stampa, quindi non si possono elencare ne' chiamare quando un nome del
modulo li nasconde.

## What Changes

- Nuovo accessore in sola lettura `v.Dict` su **qualunque valore**: un `array[str]` (marcato) con i
  nomi definiti dal valore, in un ordine non specificato:
  - istanza e classe: attributi e metodi, propri ed ereditati; `get_x`/`set_x` compaiono come tali
    (nessuna `x`);
  - modulo (`q1.Dict`, `thismodule.Dict`, `this.Dict` fuori dalle classi): i nomi che dichiara
    (`var`, func/proc, class, enum, type, simboli di `import`, nomi presi con `from`);
  - modulo nativo (`time.Dict`) e `builtin.Dict`: le sue funzioni e procedure;
  - enum (`alfa.Dict`): i valori;
  - `str`, `array`, `dict`, `tuple`, `date`, `datetime`, `clocktime`, `error`: i metodi built-in
    del tipo (gli accessori col nome `get_X`, come `get_Len`);
  - ogni altro valore (`int`, `float`, `bool`, `nil`, proc, func, tipi, ...): i metodi del suo tipo,
    oggi nessuno, quindi `[]`.
  `Dict` stesso e i nomi nascosti (con un punto: `campi.init`, `catch.e`, `old.x`) non compaiono mai.
- **BREAKING** `Dict` diventa una parola riservata: non puo' essere il nome di una variabile, di un
  parametro, di un membro, di una func/proc, di una classe o di un type. Si scrive solo dopo un punto
  e solo in lettura: `o.Dict := x` e' un errore di sintassi. Nessun sorgente esistente lo usa.
- **BREAKING** `builtin` diventa una parola riservata che vale il contesto dei built-in, come
  `thismodule` vale il modulo: `builtin.At("a","casa")`, `builtin.Dict`, `? builtin` stampa
  `<module builtin>`. Nessun sorgente esistente lo usa come nome.
- **BREAKING** I nomi dei built-in non si assegnano piu': `builtin.At := 1` e anche `At := 5` (che
  oggi sovrascrive il built-in per tutto il processo) sono errori a runtime,
  `builtin: names of a native module cannot be assigned`, come per i moduli nativi.
- Le chiamate e gli accessi a tutti gli altri nomi non cambiano ne' p-code ne' costo.

## Capabilities

### New Capabilities

- `defined-names`: l'accessore `Dict`, i nomi che restituisce per ogni genere di valore, e la parola
  riservata `Dict`.
- `builtin-module`: la parola riservata `builtin`, l'accesso qualificato ai built-in e i nomi dei
  built-in non assegnabili.

### Modified Capabilities

(nessuna: gli accessori di classe e dei built-in, `thismodule` e i moduli nativi restano come sono;
`Dict` e `builtin` non passano dalle loro regole)

## Impact

- `parser.c`: i token `DICT_NOMI` (`Dict`) e `BUILTIN` (`builtin`) in `getTokenCodeFromString`, le
  loro righe in `testiToken[]`.
- `cpl2.gram`: `ref ::= <prefisso> DOT DICT_NOMI` per ogni forma di `ref ... DOT ID` in lettura,
  `ref ::= BUILTIN`; rigenerare `cpl2.c`/`cpl2.h`.
- `pcodes.h`/`pcodes.c`: p-code `NOMI` (138) e `BUILTIN_MOD` (139), `MAX_PCODE` 139.
- `interpreter.cpp`: virtuale `obj::nomiDefiniti()` e le sue ridefinizioni (contesti, classe,
  istanza, enum, tipi con metodi built-in), `pcodeNomi`, `pcodeBuiltinMod`,
  `builtInContainer::store` che rifiuta.
- Test: nuova fixture `test/nomi_dict.cpl` (+ `.out`) e `test/nomi_dict_err.cpl`.
- `AGENTS.md`: il paragrafo su `Dict` e `builtin`, l'elenco dei pcode non implementati invariato.
