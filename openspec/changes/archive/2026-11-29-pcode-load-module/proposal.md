# Proposal

## Why

Dopo i locali posizionali, i frame pre-dimensionati, il layout delle istanze e la cache di
`LOADX`, l'accesso piu' frequente che resta per nome e' quello ai **nomi del proprio modulo**:
`LOAD fib` dentro `fib` (due per chiamata, e ognuno prima manca nel frame e poi cerca nel
modulo), e tutto il codice al livello del modulo (`LOAD i`, `STORE tot`, ... nei cicli del
programma principale). Nel benchmark ad accessi ripetuti la cache di `LOADX` ha reso poco
proprio perche' il resto del ciclo e' fatto di questi accessi. `purelexical.cpl` 12.2 e 15.2
li indicano come il secondo passo dopo i locali: i nomi del proprio modulo hanno posizioni
note al compilatore.

## What Changes

- **Codice al livello del modulo**: il modulo diventa uno scope del compilatore come il corpo
  di una funzione. I nomi che il modulo dichiara (`var`, func/proc, class, simboli di
  `import`) contano posizioni nell'ordine del testo, e una lettura o un assegnamento di un nome
  gia' dichiarato nel modulo si compila nei `LOAD_LOCAL`/`STORE_LOCAL` gia' esistenti: al
  livello del modulo il contesto corrente e' proprio il modulo.
- **Due nuovi pcode** per il corpo di una func/proc **non metodo**:
  - `LOAD_MODULE <nome> <pos>` — legge il nome del modulo che contiene la funzione
  - `STORE_MODULE <nome> <pos>` — lo assegna (regole di `STORE`)

  Il compilatore li emette per un nome nudo che non e' un locale gia' dichiarato del corpo ed
  e' gia' dichiarato al livello del modulo (es. la ricorsione di `fib`, un contatore globale).
- **Equivalenza garantita** come per i pcode precedenti: il risultato e' sempre quello di
  `LOAD`/`STORE`. A runtime si usa lo slot del modulo solo se:
  - il frame non e' quello di un metodo (nei metodi un nome nudo cerca prima nell'istanza);
  - il layout del frame non contiene il nome (verificato una volta per layout e ricordato
    nel pcode: un `var` dello stesso nome piu' avanti nel corpo puo' renderlo locale);
  - nel contesto esterno del frame (il modulo) la posizione contiene quel nome, dichiarato.

  Altrimenti si cerca per nome.
- Nei metodi e nei corpi di classe non cambia nulla: restano `LOAD`/`STORE` (i campi
  dell'istanza nascondono i nomi del modulo, e il compilatore non conosce i campi ereditati).
- I nomi dichiarati nel modulo **dopo** la funzione (ricorsione mutua) restano per nome: il
  compilatore e' a una passata.
- `asm` mostra i due nuovi pcode; nessun cambio di intestazione del `.pcd`.

Fuori da questo change: hoisting dei nomi del modulo (servirebbe per la ricorsione mutua),
posizioni presunte per gli accessi tra moduli (`LOADX nome ~pos`), percorso veloce per
`LOAD_MODULE` se le misure non lo giustificano.

## Capabilities

### New Capabilities
(nessuna)

### Modified Capabilities
- `local-variable-access`: il livello del modulo usa `LOAD_LOCAL`/`STORE_LOCAL` per i nomi del
  modulo gia' dichiarati (oggi resta `LOAD`); i nomi del modulo letti o assegnati dal corpo
  di una func/proc non metodo diventano `LOAD_MODULE`/`STORE_MODULE`; nuovi requisiti per i
  due pcode e la loro equivalenza con `LOAD`/`STORE`.

## Impact

- `pcodes.h`/`pcodes.c`: `P_LOAD_MODULE` 120, `P_STORE_MODULE` 121, `MAX_PCODE` 121; `asm`
  ricompilato.
- `parser.c`: tipo di scope "modulo" in fondo alla pila, dichiarazioni contate anche li',
  emissione di `LOAD_MODULE`/`STORE_MODULE`; `cpl2.gram` probabilmente invariato (le azioni
  chiamano gia' `scopeDichiara`/`emitLoadNome`/`emitStoreNome`), `cpl2.c` rigenerato solo se
  serve.
- `pcodeinterp.h`/`interpreter.cpp`: classi dei due pcode con la cache del layout verificato,
  flag "frame di metodo" nei frame dei metodi, `makePCode`, percorso veloce se misurato utile.
- Test: fixture con p-code atteso nei commenti (`test/parm_default.cpl`, ...) da aggiornare
  dove compaiono nomi del modulo; nuovi test di equivalenza.
- Prestazioni: `fib(32)` (due `LOAD fib` per chiamata), benchmark ad accessi ripetuti e a
  oggetti (cicli al livello del modulo), prima e dopo.
- `AGENTS.md`.
