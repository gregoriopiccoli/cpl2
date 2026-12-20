# Proposta: verify controlla i nomi nei metodi e i membri con il punto

## Why

L'obbligo `name x` (un nome che nessuno dichiara) oggi salta i metodi: un nome nudo in un metodo
puo' essere un membro della classe, e `verify` non ne conosceva i membri. Da change
verifica-dichiarazioni-classi `verify` ha la **tabella dei membri** di ogni classe del modulo
(`tabellaClasse`: propri ed ereditati, metodi, attributi, enum, stati), quindi puo' decidere. Anche
`o.x`, `o.x := v` e `C.x` su un'istanza o una classe del modulo sono oggi opachi, mentre l'interprete
si ferma con:

- `nonCe name not found` (un nome nudo in un metodo, letto o scritto);
- `name 'q' not found in istance of class m.C` (`o.q`, `o.q := v`), `name 'q' not found in class m.C`
  (`C.q`);
- `x is local to class m.C` (un membro `local` raggiunto con il punto);
- `class m.C: z is read-only` / `is write-only` (un accessore senza la meta' usata);
- `m: a constant cannot be assigned` (`o.m := v` su un metodo, una costante, un enum, uno stato).

Sono le voci 6.1-6.4 di `verify.cpl`, quarte nella priorita' del file.

## What Changes

- **`name x` nei metodi**: in un metodo (e nelle funzioni nascoste della classe: inizializzatori,
  condizioni `with`, invarianti) un `LOAD`/`STORE`/`LOADREF` di un nome che non e' della funzione,
  non e' un membro della classe (proprio o ereditato, `tabellaClasse`), non e' del modulo e non e'
  un built-in da' l'obbligo `name x`, certo come fuori dai metodi. Una classe con la tabella
  `incerto` (una base di un altro modulo) o generica: nessun obbligo, come oggi.
- **`member x of C`**: un `LOADX x`/`STOREX x` su un valore di una classe `C` del modulo (`Val::di`) o
  sulla classe stessa (`Val::classe`) da' l'obbligo `member x of C`: `x` e' un membro della tabella
  (o, su un'istanza, un accessore `get_x`/`set_x` della meta' usata), non e' `local`, e per una
  scrittura non e' costante (metodo, `const`, enum, stato, nome dichiarato). Su un valore di classe
  **esatta** (costruito con `C()`) e' deciso (`refuted` o vero, non elencato); su un valore che puo'
  essere di una classe derivata, un `x` che `C` non ha e' `not proved` (una derivata potrebbe
  averlo), un `x` che `C` ha e' vero.
- Quando il membro c'e', `LOADX`/`STOREX` restano opachi come oggi (il valore del campo non e'
  modellato): cambia solo l'obbligo.
- Fuori: i moduli (`q.x` su un modulo importato, 6.3 per i moduli), gli attributi guardati da uno
  stato (6.5), i membri di istanze di altri moduli e di classi generiche.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: `name x` nei metodi, l'obbligo `member x of C`.

## Impact

- `verify.cpp`: `leggiClassi` ricorda per membro `local`, costante e il genere (per gli accessori
  gia' letti); `maiDichiarato` nei metodi chiede la tabella della classe dell'unita'; `LOADX`/`STOREX`
  l'obbligo prima del ramo opaco.
- Test: `test/verifica/nomi_membri.cpl` + `.ver`, le confutazioni in `controesempi.cpl`; i `.ver` con
  classi possono guadagnare righe `member` (con `--all` solo quelle non ovvie).
- Interprete, compilatore e p-code invariati.
- Manuale `docs/verify in cpl2.md`; `verify.cpl` (6.1-6.4); `AGENTS.md`.
