## Why

`reads` e `modifies` parlano solo delle variabili dei moduli. Un metodo che scrive `zzz := xxx`, con `zzz` attributo, ha `modifies xxx` e risulta `proved`:
la firma non dice che cambia anche l'oggetto, e `elaborate` non puo' scriverlo (segnalato dal proprietario su `c.cpl`, 2026-12-27).

## What Changes

- Nella firma di un metodo le liste accettano gli attributi della sua istanza, `this.zzz`, e `this` da solo per "qualunque attributo":
  `func int! add1(int! i) reads xxx, yyy modifies xxx, this.zzz`.
- Il compilatore rifiuta `this` fuori dai metodi e, in una classe senza basi, un attributo che non c'e'.
- `verify` conta gli attributi di `this` letti e scritti, li stampa con `--effects` e li pretende nelle liste.
- `elaborate` li scrive al posto di `?`.
- Un metodo che ha gia' una clausola e usa attributi non nominati passa da `proved` a `refuted`: si aggiunge `this.x`, o si rimette `?`.

## Capabilities

### New Capabilities

### Modified Capabilities
- `function-effects`: `this.x` e `this` nelle liste
- `contract-verifier`: gli attributi negli obblighi `reads of f` e `modifies of f` e in `--effects`
- `elaborate-tool`: gli attributi nelle liste riempite

## Impact

`cpl2.gram`, `parser.c`, `verify.cpp`, prove, manuali. `elaborate.cpp` prende la lista da `verify`: da controllare soltanto. Nessun pcode nuovo: cambia il
testo dentro `EFFECTS`, che l'interprete ignora. L'esecuzione dei programmi, vecchi `.pcd` compresi, non cambia.
