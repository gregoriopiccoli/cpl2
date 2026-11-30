# Proposal

## Why

Oggi un nome di modulo coperto da un locale, da un parametro o da un campo d'istanza non si
puo' piu' raggiungere: dentro un metodo `limite` e' il campo dell'istanza, in una func con un
parametro `x` la `x` del modulo e' persa. Gli altri moduli si raggiungono gia' per nome
(`q1.x`, `LOADX`/`STOREX`), il proprio no, perche' un modulo non ha un nome con cui
nominarsi. `purelexical.cpl` (11.1) lascia aperta proprio la "qualificazione esplicita per il
modulo"; `thismodule` la chiude per il modulo corrente.

## What Changes

- Nuova parola chiave `thismodule`: un'espressione (come `result` e `inherited`) che vale il
  contesto del modulo **in cui e' scritta**. Si usa ovunque si usa un riferimento:
  `thismodule.x`, `thismodule.x := 5`, `thismodule.f(1)`, `var any m := thismodule`,
  `? thismodule`, passato come argomento.
- La risoluzione e' **lessicale**: in un metodo ereditato da `m1.B` ed eseguito su
  un'istanza di una derivata in `m2`, `thismodule` e' `m1`. Al livello del modulo, in una
  func/proc, in un metodo e nel corpo di una classe e' sempre il modulo del sorgente.
- L'accesso `thismodule.nome` ha esattamente le regole di `LOADX`/`STOREX` sul modulo
  (promozione int -> float, `--typecheck`, builtin raggiungibili, stessi errori per un nome
  assente) e ne usa l'inline cache.
- Un nome raggiunto con `thismodule.nome` dentro un metodo **non** viene bloccato nella
  classe (`CLASSUSE`, `purelexical.cpl` 17): e' un accesso qualificato, non ambiguo.
- Nuovo pcode `THISMODULE` (123), senza operando. Un `.pcd` nuovo che lo usa su un
  interprete vecchio si ferma con `pcode not implemented`; i `.pcd` vecchi non cambiano.
- **BREAKING**: `thismodule` diventa una parola riservata; un sorgente che lo usa come
  identificatore non compila piu' (nessuna fixture in `test/` lo usa).

Fuori perimetro: qualificazione esplicita del membro (`self.x`/`this.x`), `from ... import`,
riflessione sul modulo (elenco dei nomi, nome del modulo come stringa), un `thismodule`
"dinamico" che segua l'istanza invece del sorgente.

## Capabilities

### New Capabilities
- `this-module`: la parola chiave `thismodule`, il valore che produce (il modulo lessicale
  del codice), il suo uso come qualificatore in lettura, scrittura e chiamata, e il rapporto
  con i nomi bloccati delle classi.

### Modified Capabilities
<!-- nessuna: LOADX/STOREX (qualified-access) e CLASSUSE (class-blocked-names) restano
     invariati; thismodule si limita a produrre il contenitore su cui agiscono. -->

## Impact

- `parser.c`: parola chiave `thismodule` -> `TOK_THISMODULE` nel lexer.
- `cpl2.gram`: `ref ::= THISMODULE.` che emette `THISMODULE`; rigenerare e committare
  `cpl2.c`/`cpl2.h`.
- `pcodes.h`/`pcodes.c`: `P_THISMODULE 123`, `MAX_PCODE 123`, testo `THISMODULE`
  (`touch asm.c && make`).
- `interpreter.cpp`/`pcodeinterp.h`: `pcodeProgram` ricorda il contesto del modulo che
  esegue; classe `pcodeThisModule` e `case` in `makePCode`.
- Test: nuova fixture completa in `test/`, scenari su modulo importato e metodo ereditato.
- `AGENTS.md`: conteggio dei pcode e paragrafo su `thismodule`.
