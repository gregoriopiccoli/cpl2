# Proposta: verify legge i moduli importati

## Why

`verify` verifica un `.pcd` alla volta e non apre i moduli che importa: `import q` toglie i nomi dalla
pila e basta, `q.f(x)`, `q.x`, `q.C()` sono `LOADX` opachi (gli effetti di una chiamata, un valore
qualunque), e un nome preso con `from q import f` è un valore sconosciuto. È il limite che sta dietro a
molte voci di `verify.cpl`:

- 5.3: le chiamate a funzioni di altri moduli non danno `pre of q.f`, e i loro `post` non si usano;
- 2.3, 2.4, 2.5: alias, enum e classi di altri moduli in `type of x` sono sconosciuti;
- 6.3, 6.4, 6.6: `q.x` su un nome `local` o costante, `import failed: q`, `from q: name 'x' not found`;
- 1.11: una classe con una base di un altro modulo dà `class C not proved`.

Un programma diviso in moduli è verificato peggio dello stesso programma in un file solo.

## What Changes

- **Lettura dei moduli importati.** `verify` trova il `.pcd` di ogni modulo importato come
  l'interprete (relativo alla directory del programma, `.` -> `/`, i moduli nativi esclusi), anche
  transitivamente, ognuno una volta, e ne legge le dichiarazioni (unità, classi, variabili e tipi del
  modulo, costanti portabili, alias, enum, leggi). I moduli importati **non si verificano**: ognuno si
  verifica con il proprio `verify`; servono come **interfaccia**.
- **Chiamate risolte** a funzioni e metodi di altri moduli (`q.f(x)`, una funzione presa con `from`,
  `q.C()`, i metodi su un'istanza esatta di `q.C`): come per le funzioni del modulo, `pre of q.f` alla
  chiamata, i `post` come ipotesi, `type of` sugli argomenti.
- **Nomi:** `q.x` letto ha il tipo dichiarato in `q` (una costante portabile il suo valore); `q.x := v`
  dà `type of` e l'obbligo `name x of q` (il nome esiste, non è `local`, non è costante, non è un nome
  dichiarato); `from q import x` dà `name x of q`; `import q` dà l'obbligo `import q`.
- **Tipi:** alias, enum e classi di altri moduli (anche come basi e interfacce) sono modellati come
  quelli del modulo.

**Fuori:** verificare i moduli importati (si fa lanciando `verify` su ciascuno); i moduli nativi
(restano come oggi: `math`, `file`, `time` sono nella tabella dei built-in); le variabili di un altro
modulo come valori stabili (sono un valore qualunque del loro tipo, che le funzioni di quel modulo
possono cambiare); le leggi di un altro modulo come ipotesi (prima passo: solo le chiamate).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: la lettura dei moduli importati e i nuovi obblighi `import q` e `name x of q`.

## Impact

- `verify.cpp`: le tabelle globali del programma (`prg`, `posLabel`, `saltiVerso`, `fineDi`, `unita`,
  `classiLette`, le tabelle del modulo) diventano campi di una `struct Modulo`, con un modulo corrente;
  la lettura del `.pcd` diventa una funzione; `IMPORT`/`FROM`/`LOADX` sui simboli di modulo; la
  risoluzione delle chiamate con un `Unita` di un altro modulo.
- Fixture nuove in `test/verifica/` (un modulo importato e un programma che lo usa), casi in
  `controesempi.cpl`; cambiano i `.ver` delle fixture che importano moduli (`controesempi` stesso non è
  verificato).
- `docs/verify in cpl2.md` (sezioni 1, 3, 5.4, 8), `docs/moduli in cpl2.md`, `verify.cpl`, `AGENTS.md`.
