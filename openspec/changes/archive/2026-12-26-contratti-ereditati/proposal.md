## Why
Chi ha in mano un `Conto` conta sul contratto di `Conto`, ma un metodo ridefinito ha solo i suoi `pre` e `post`: un `ConCommissione` che preleva una unita' in piu' viola il `post` della base e nessuno lo dice. Per lo stesso motivo `verify` non puo' usare nessun contratto quando l'oggetto puo' essere di una classe derivata, cioe' quasi sempre.

## What Changes
- **BREAKING** (solo per i sorgenti ricompilati): una ridefinizione deve mantenere anche i `post` della base e delle interfacce `<I>`, controllati a runtime sempre, anche senza `-c`, con i valori passati da chi chiama. Valgono solo se all'ingresso valevano i `pre` della base.
- Una classe `not liskov` non promette i suoi `post`; quelli che ha ereditato si'.
- **`verify`**: `post of C.m` e `pre wider than C.m` per ogni ridefinizione; il contratto della classe dichiarata su un ricevente non esatto; `inherited(...)` si risolve.
- Un `pre` della derivata piu' severo di quello della base lo segnala solo `verify`.

## Capabilities

### New Capabilities
- `inherited-contracts`: quali `post` si ereditano, quando e con quali valori si controllano, il messaggio.

### Modified Capabilities
- `contract-verifier`: i nuovi obblighi, le chiamate su un ricevente non esatto, `inherited`.
- `native-translation`: i metodi tradotti con dei post da mantenere.

## Impact
- `parser.c`, `pcodes.*` (`POSTS`, 179, nessuna versione nuova), `interpreter.cpp`, `oggetti.cpp`, `verify.cpp`, `domande.c`, `traduci.c`.
- Manuali `contratti`, `classi`, `verify`, `cpl2 per LLM`; note `liskov.cpl`, `purefunctions.cpl`, `verify.cpl`; `AGENTS.md`.
- Fuori: un'opzione per spegnere tutti i contratti (change a parte); gli invarianti aggiunti da una derivata; i contratti dei metodi generici; `reads`/`modifies` ereditati.
