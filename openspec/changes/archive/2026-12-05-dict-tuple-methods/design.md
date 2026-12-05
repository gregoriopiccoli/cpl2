# Design

## Context

- Il registro dei metodi built-in (`NATIVE_METHODS`, `metodoLegato`, `cercaMetodo`) serve già
  `str` e `array`: un tipo nuovo richiede `BI_SELF_<tipo>` e gli override di `load`/`store`.
- `dictObj` tiene un `unordered_dense::map<string,obj*>`: la chiave è sempre il `print()` del
  valore usato (`d[1]` e `d["1"]` sono la stessa voce); una lettura assente lancia
  `<k>: key not found in dict`. Ha già `trova`, `chiavi`, `storekey`.
- `tupleObj` ha `size()`, `elem(i)`, `elementi()`.
- Le macro dei built-in hanno `P_ANY` ma non un `any` che rifiuta `nil`, e i ritorni
  `int`/`str`/`bool`/`date`/`any`. Il nome di ogni parametro diventa una variabile C++ del corpo.

## Goals / Non-Goals

**Goals:**
- I metodi di dict e tuple con il protocollo dei built-in e un output deterministico per
  `Keys`/`Values`.

**Non-Goals:**
- Cambiare l'ordine del `for each` sui dict (resta quello della hash map).
- Controllare i valori rispetto al tipo dichiarato del dict (il dict non lo conosce, come
  l'array).
- Metodi che cambiano la lunghezza di una tupla.

## Decisions

**D1 — Metodi in `NATIVE_METHODS(dict)` e `NATIVE_METHODS(tuple)`.** `BI_SELF_dict` dà
`dictObj*`, `BI_SELF_tuple` dà `tupleObj*`; `load`/`store` ricalcano quelli di `arrayObj`
(`<tipo>: method '<nome>' not found`, `<tipo>: i metodi non si assegnano`). I nomi `Len` e
`Remove` esistono anche negli altri tipi: il registro è per tipo, quindi non si scontrano.

**D2 — La chiave come in `d[k]`.** `Has`, `Get`, `Remove` calcolano `key->print()` e usano
`trova` o una cancellazione dalla mappa (`map.erase`, esposta da un metodo nuovo di `dictObj`).
Il messaggio di `Remove` è quello della lettura con il nome del metodo davanti:
`Remove: <k>: key not found in dict`.

**D3 — `Keys`/`Values` ordinati con `std::sort` su `std::string`.** Le chiavi si raccolgono con
`chiavi()`, si ordinano con l'`operator<` di `std::string` (byte per byte, senza locale, uguale
su ogni piattaforma) e diventano `strObj` in un `arrayObj` nuovo; `Values` usa lo stesso ordine
e prende i valori con `trova`. Costo `O(n log n)` per chiamata, accettato: è il prezzo di un
output stabile, e il `for each` non lo paga.

**D4 — `P_NOTANY` e i ritorni array.** `bi_notany`: tipo cpl2 `notType(theNil)` (stampa
`not any`), tipo C++ `obj*`. I ritorni si nominano con un token per la macro `BI_RIT_##`:
`BI_RIT_array_any` (`arrayType(theNil)`, stampa `array[any]`) e `BI_RIT_array_str`
(`arrayType(theStrType)`); si scrivono `BUILTIN_FUNC(array_any, Values, ())`. Gli oggetti tipo
nascono a GC fermo nel costruttore, come gli altri della firma.

**D5 — `fallback` invece di `default`.** `BI_VAR` dichiara una variabile C++ col nome del
parametro, e `default` è una parola riservata del C++. Rinominare tutte le variabili del corpo
(`p_find`, ...) per salvare un nome costerebbe più del beneficio: il parametro si chiama
`fallback`, parola inglese come gli altri.

**D6 — Letterali come riceventi.** `ref ::= dict_const DOT ID` e `ref ::= tuple_const DOT ID`
emettono `LOADX` dopo il p-code del letterale (`DICT n`, `TUPLE n`). Provate su una copia di
`cpl2.gram`: lemon esce con 0, nessun conflitto.

## Risks / Trade-offs

- [`Keys()` ordina byte per byte: `"10"` prima di `"9"`, accentate dopo l'ASCII] → è
  deterministico e documentato nella spec; un ordinamento numerico o per lingua sarebbe una
  scelta diversa, non un difetto di questa.
- [`Remove` o `Clear` dentro un `for each` sullo stesso dict] → già gestito: `dictIter` copia le
  chiavi all'inizio e salta quelle che alla visita non ci sono più (`trova` restituisce
  `nullptr`), quindi una chiave tolta nel corpo non viene visitata e il ciclo non si rompe.
