# Proposta: `LoadAttr`, `StoreAttr` e `AttrType`, un attributo con il nome deciso a runtime

## Why

Un modulo che riempie oggetti di classi che non conosce (una riga di `sqlite` in un'istanza) oggi non puo' farlo: `o.x` vuole il nome scritto nel
sorgente. Serve un minimo di indirezione, solo sugli attributi gia' dichiarati.

## What Changes

- **`o.LoadAttr(name)`** su ogni istanza e' `o.x` con `x` il testo di `name`: un attributo, un accessore, uno stato, un membro inoltrato; per un metodo
  da' il metodo legato all'istanza, che si puo' chiamare.
- **`o.StoreAttr(name, value)`** e' `o.x := value`, con le stesse regole ed errori. Il tipo e' controllato **sempre**, anche senza `-c`. Su un metodo e' un errore.
- **`o.AttrType(name)`** da' il tipo dichiarato dell'attributo, come valore (`nil` per `any`): si usa con `is`, `switch type`, `Str`.
- Non ci sono sulle classi (`C.LoadAttr`) ne' sui moduli. Non creano attributi e non raggiungono i nomi `local`.
- **I tre nomi non si possono dichiarare in una classe**: errore di compilazione.
- **`verify`**: con il nome costante valgono come `o.x`; altrimenti un obbligo `pre of instance.LoadAttr`/`StoreAttr`, mai dimostrato.

## Impact

- `interpreter.cpp`, `parser.c`, `verify.cpp`, `nativi/builtin.cpl`, test, manuali. Grammatica e p-code non cambiano.
- **P-code gia' compilato**: nessuna compatibilita' da mantenere (deciso dal proprietario del progetto, 2026-12-29).
- Fuori: la revisione di `sqlite`, che sara' una change a parte.
