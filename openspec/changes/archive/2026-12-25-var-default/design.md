# Disegno

## Che cosa fa il vecchio cpl (letto nel sorgente: `cpl.lr1`, `cplvar.cpp`, `cplenv.cpp`, `date.cpp`)

- `vardecl := ['ref'|'default'] type id [':=' expr] ...`: `default` sta prima del tipo e vale per tutta la lista, come qui.
- Il valore vuoto lo da' il tipo (`GetDefaultValue`): `Date()` e' 2001-01-01, `Time()` e' 00:00:00, una **classe** e' chiamata senza argomenti, un
  tipo senza valore vuoto da' `nil` in silenzio.
- `default` con `:=` e' ammesso: il salvataggio rivaluta l'espressione e non scrive l'attributo se e' uguale.
- `Marshall` non scrive nemmeno gli attributi `const`, ne' quelli `nil` senza `default`. Con `var int i := 7` e `i` messo a `nil` il file non ha `i`, che
  si rilegge 7. cpl2 scrive `i=nil` e questo errore non ce l'ha: non lo cambiamo.

- **Il formato dei file di questo sorgente non e' quello di `serialization.cpl`**: `Im.C`, `Nil`, `True`, `'testo`, `L12`. cpl2 non rilegge quei file, ne'
  prima ne' dopo questa change: e' un punto a parte.

## Decisioni

- **D1. Sintassi.** `var_apri ::= VAR DEFAULT`. Lo scanner da' `TOK_DEFAULT` solo se il token precedente e' `VAR`; altrove `default` e' un nome.
  `local` in coda resta ammesso.
- **D2. Niente `:=`**, diversamente dal vecchio: `default` vuol dire sempre il valore vuoto. Con un valore scelto, cambiarlo nella classe cambierebbe
  anche gli oggetti gia' salvati, senza avvisi; e `Save` dovrebbe rivalutare un'espressione. Per portare un sorgente basta togliere `default`: un
  attributo che manca nel file prende comunque il valore dell'inizializzatore. Errore: `a default variable cannot have a value`.
- **D3. Niente `const`** (`'default' and 'const' cannot be used together`) e niente `default` dentro un `with` di classe (l'errore che c'e' gia' per un
  inizializzatore).
- **D4. I tipi.** `int`, `float`, `bool`, `str`, `date`, `datetime`, `clocktime`, `array[...]`, `dict[...]`, anche con `!`, con un alias o con un
  `with` (il valore della base; il predicato lo controlla `-c`, come in ogni assegnazione). Gli altri (`any`, classi, enum, unioni, tuple,
  firme) sono l'errore a runtime `x: type m.punto has no default value`, sulla riga della dichiarazione: il compilatore non conosce i tipi. Le classi restano
  fuori: un attributo della propria classe costruirebbe istanze all'infinito, e il vecchio le salvava comunque. Si scrive `var punto p := punto()`.
- **D5. Generici.** In `class [T] pila` si puo' scrivere `var default T x`: il tipo si guarda all'istanziazione, con lo stesso errore.
- **D6. P-code.** `EMPTY` (167): sullo stack c'e' il tipo, aggiunge il suo valore vuoto; segue il solito `VAR_STORE`/`BLOCK_VAR_STORE`. In una classe
  `VAR x` + `DEFAULT x` (168: controlla il tipo e segna l'attributo) e, in `campi.init`, `EMPTY_OF x` (169: il valore vuoto dal tipo dichiarato dello
  slot) + `STORE x` + `POP`. Nessuno dei tre in `pcodejump[]`.
- **D7. Il segno sta nella classe, non nei flag del layout.** Un flag acceso manderebbe ogni `o.x := v` nel ramo lento di `STOREX`. E' un insieme di
  `classObj`, ereditato dalle basi: lo legge solo `Save`.
- **D8. Quando un attributo si omette.** Il valore ha lo stesso genere del valore vuoto ed e' uguale; un contenitore ha lunghezza 0. `-0.0` si scrive, per
  non perdere il segno. Un contenitore vuoto gia' scritto altrove nello stesso `Save` si scrive `O<n>`, come oggi.
- **D9. Limite accettato.** Due attributi `default` che si riferiscono allo **stesso** contenitore vuoto, dopo la rilettura ne hanno due distinti. Un
  contenitore omesso non riceve un numero, ne' in scrittura ne' in lettura: i `O<n>` del file restano giusti.
- **D10. verify.** `EMPTY`/`EMPTY_OF` danno il valore esatto per `int` e `bool` e un valore non nil del genere giusto per gli altri. L'attributo conta come uno
  con inizializzatore letterale (`iniziali`), quindi `C()` resta una costruzione nota. Un tipo che certamente non ha valore vuoto e' l'obbligo
  `default of x`, `refuted`.
- **D11. `native auto`.** Scalari e contenitori dei tipi traducibili sono costanti C++ e contenitori vuoti; il resto e' un passo dell'interprete. I tre
  pcode entrano nell'impronta (`domande.c`, `traduci.c`) e in `effettoP` di `misto.c`.
- **D12. elaborate.** `var default ? x` non ha un valore da cui dedurre il tipo: il `?` resta e viene segnalato come gli altri non dedotti.

Fuori: `redef` e `ref` del vecchio cpl, `HasDefaultValue`, `default` per classi, enum e tuple, omettere gli attributi `const`.
