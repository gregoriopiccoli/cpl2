# Proposal: corpi separati

## Why

Un sorgente mescola la struttura (quali funzioni, quali classi, con quali firme e contratti) e i
dettagli dei corpi: per capire com'è fatta una classe bisogna scorrere tutti i suoi metodi. La
proposta nasce da `pf.cpl`: nel punto di dichiarazione si scrive solo la firma, e il corpo sta più
sotto. La testa del file diventa un indice leggibile, con firme e contratti.

## What Changes

- Una func, una proc o un metodo può finire la riga di firma con `...`: il corpo è scritto più avanti
  nello stesso sorgente.
- `... func <nome>` e `... proc <nome>`, al livello del modulo, riprendono una dichiarazione e ne danno
  il corpo, chiuso da `end`; per un metodo il nome è `<Classe>.<metodo>`.

  ```
  func int doppio(int i) >> result = i + i ...

  class aaa
    var int i, j
    proc Init(int _i, int _j) ...
  end

  ... func doppio
    result := i + i
  end

  ... proc aaa.Init
    i := _i
    j := _j
  end
  ```

- Il significato è quello del corpo scritto sul posto: la funzione si può chiamare subito dopo la
  dichiarazione, anche prima del punto in cui è scritto il corpo.
- Corpo mancante, doppio, senza dichiarazione o del genere sbagliato: errori di compilazione contati.
- `...` diventa un token unico: `. . .` con gli spazi, oggi accettato per un variadico, non lo è più.
- Nessun pcode nuovo, nessun bump di `PCODE_VERSIONE`: interprete e `verify` invariati.

## Capabilities

### New Capabilities

- `separate-bodies`: dichiarare una func, proc o metodo con `...` e scriverne il corpo più avanti.

### Modified Capabilities

Nessuna.

## Impact

- `parser.c`: token `...`, `testiToken[]`, pila dei blocchi, testa dei contratti, scope sospesi,
  inserimento dei corpi a fine sorgente.
- `cpl2.gram` (rigenerare `cpl2.c`/`cpl2.h`), `emit.c` (staccare e riattaccare un pezzo del buffer).
- Fixture nuove in `test/` e `test/verifica/`; manuali `parametri`, `classi`, `contratti`; `AGENTS.md`.
