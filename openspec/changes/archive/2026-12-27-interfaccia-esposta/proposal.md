## Why
`class C <I>` pretende da `C` tutti i membri di `I`, anche quelli `local` e `Init`. Un membro `local` non si raggiunge con il punto, quindi chi usa un `I` non lo vede mai; `Init` serve a costruire un `I`, non a usarlo. Cosi' una classe scritta senza pensare a un'interfaccia non si puo' implementare senza copiarne i dettagli interni. (Deciso dal proprietario, 2026-12-26, discutendo la change `delega`.)

## What Changes
- `<I>` chiede solo i membri **esposti** di `I`: metodi e attributi non `local`, e non `Init` e `Done`. `Clone` e `Print` non sono mai mancanti: ogni istanza li ha.
- **BREAKING**: un membro esposto di `I` dev'essere esposto anche in `C`. Oggi un `x` `local` in `C` e' accettato, e poi `p.x` su un `I! p` si ferma con `x is local to class m.C`.
- Un `post` di `I` che nomina un membro `local` di `I` non si chiede a chi implementa `I`, che quel membro non ce l'ha. Chi **deriva** da `I` lo mantiene come oggi.
- `verify` segue le stesse regole, e tratta come una casella sola l'attributo di `I` e quello di chi lo implementa (erano due: dava anche un `proved` falso).

## Capabilities

### New Capabilities
- `interface-members`: quali membri chiede `<I>`.

### Modified Capabilities
- `contract-verifier`: l'obbligo `class C` e i `post` di un'interfaccia.

## Impact
- `interpreter.cpp` (`checkImplementClasses`, `calcolaPromesse`), `verify.cpp` (`tabellaClasse`, i post attesi). Compilatore e p-code non cambiano.
- Manuali `classi` 6, `contratti` 8.1, `verify` 3.2, `cpl2 per LLM`; `AGENTS.md`.
- La change `delega` si appoggia a questa.
