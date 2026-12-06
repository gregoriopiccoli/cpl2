## Why

Una classe oggi non ha costruttore ne' indicizzazione: `C(5)` ignora l'argomento e lascia lo
stack sbilanciato (l'interprete finisce in un'asserzione, codice 134), `c[0]` e `c[0] := x` su
un'istanza sono `slice not implemented`/`storeslice not implemented`. Servono per scrivere classi
contenitore come il `vector` di `deptypes.cpl`, e sono il primo passo verso le classi con
parametri.

## What Changes

- Tre metodi con un nome riservato al loro ruolo, scritti con la maiuscola come i metodi built-in:
  - `Init`: il costruttore. `C(args)` crea l'istanza, chiama `Init` con gli argomenti (anche per
    nome: `C(n:=3)`) e restituisce l'istanza.
  - `Slice`: `c[i]` sull'istanza chiama `c.Slice(i)` e vale il suo risultato.
  - `Storeslice`: `c[i] := v` sull'istanza chiama `c.Storeslice(i, v)`.
- La forma dei tre metodi si controlla alla chiusura della classe (anche quelli ereditati):
  `Init` una proc, `Slice` una func con un parametro, `Storeslice` una proc con due parametri;
  altrimenti la definizione della classe fallisce con un errore a runtime.
- Restano metodi normali: si ereditano, si ridefiniscono e si possono chiamare direttamente
  (`c.Init(2)`, `c.Slice(0)`).
- **BREAKING (piccolo)**: `C(1)` su una classe senza `Init` diventa un errore chiaro invece
  dell'argomento ignorato (e dell'asserzione a fine programma); `C()` resta com'era.
- Un'istanza senza `Slice`/`Storeslice` indicizzata da' un errore che nomina la classe e il metodo
  mancante, al posto di `slice not implemented`.

Fuori da questa change: l'indicizzazione con piu' indici (`m[i,j]`, un futuro `Multislice`;
oggi si puo' passare una tupla, `m[|i,j|]`), i parametri delle classi di `deptypes.cpl`
(`vector[int,10]`), la chiamata dell'`Init` della classe base da quello derivato (`inherited`),
operatori, `Len` e `for each` sulle istanze.

## Capabilities

### New Capabilities

- `class-special-methods`: i metodi `Init`, `Slice`, `Storeslice` di una classe: quando si
  attivano, la forma richiesta, il controllo alla chiusura della classe, gli errori.

### Modified Capabilities

(nessuna: i parametri per nome verso un costruttore con `Init` ricadono nelle regole esistenti
dei metodi, e l'accesso indicizzato di array e tuple non cambia)

## Impact

- `interpreter.cpp`: `classObj::call` (e una `callPerNome` per le classi), il controllo in
  `pcodeEndClass`, `slice`/`storeslice` di `instanceObj`.
- Nessun cambio di compilatore, grammatica o formato del p-code: `CALL`, `SLICE` e `STORESLICE`
  restano quelli di oggi.
- Nuovi fixture in `test/`, `AGENTS.md`.
