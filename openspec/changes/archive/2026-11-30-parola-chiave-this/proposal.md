# Proposal

## Why

Dentro un metodo non c'e' modo di nominare l'istanza su cui il metodo sta lavorando: non si
puo' passarla a una func, restituirla, ne' raggiungere esplicitamente un suo membro. Con
`thismodule` (change `operatore-thismodule`) il modulo ha ora un nome; manca l'equivalente per
l'istanza, cioe' la meta' "membro" della qualificazione esplicita lasciata aperta in
`purelexical.cpl` 11.1.

## What Changes

- Nuova parola chiave `this`, un riferimento come `result` e `thismodule`:
  - **in un metodo** (func/proc dichiarata in una classe) vale **l'istanza** su cui il metodo
    e' stato chiamato: `this.x`, `this.x := 5`, `this.p(1)`, `f(this)`, `result := this`,
    `? this`;
  - **fuori dalle classi** (livello del modulo, func/proc del modulo) vale **il modulo**,
    esattamente come `thismodule`;
  - **nel corpo di una classe fuori dai metodi** e' un errore di compilazione (non c'e'
    un'istanza; il modulo si raggiunge con `thismodule`).
- Nei predicati dei tipi dipendenti (`type int with this>0 positive`, `var int with this<0
  jj`) `this` continua a indicare il valore da controllare: li' il p-code resta quello di oggi
  (`LOAD this`), riservato a quando i tipi dipendenti verranno implementati.
- `this.nome` in un metodo e' un accesso al membro dell'istanza con le regole di `LOADX`/
  `STOREX` (materializzazione, metodi legati, promozione, `--typecheck`, inline cache). Non
  blocca il nome nella classe (`CLASSUSE`): e' un accesso qualificato.
- Nuovo pcode `THIS` (124), senza operando, per il caso del metodo; fuori dalle classi il
  compilatore emette il `THISMODULE` gia' esistente.
- **BREAKING**: `this` diventa una parola riservata fuori dai predicati `with` dei tipi; un
  sorgente che lo dichiara come nome non compila piu' (nessuna fixture in `test/` lo usa).

Fuori perimetro: rendere `this` facoltativo o obbligatorio per i membri (la ricerca dei nomi
nudi non cambia), `this` nelle future closure/funzioni al volo, l'implementazione dei tipi
dipendenti, `inherited` qualificato.

## Capabilities

### New Capabilities
- `this-keyword`: la parola chiave `this`, il suo valore secondo dove e' scritta (istanza nel
  metodo, modulo fuori dalle classi, errore nel corpo di classe), l'eccezione dei predicati
  `with` dei tipi, il rapporto con i nomi bloccati.

### Modified Capabilities
<!-- nessuna: this-module (thismodule), qualified-access (LOADX/STOREX) e
     class-blocked-names restano invariati. -->

## Impact

- `parser.c`: `"this"` -> `TOK_THIS` nel lexer; scelta del p-code in base alla pila degli
  scope e a un contatore "dentro un predicato `with` di tipo"; diagnostica per il corpo di
  classe.
- `cpl2.gram`: `ref ::= THIS.`; `with_type` con un nonterminale d'apertura per il contatore;
  rigenerare e committare `cpl2.c`/`cpl2.h`.
- `pcodes.h`/`pcodes.c`: `P_THIS 124`, `MAX_PCODE 124`.
- `interpreter.cpp`: i frame dei metodi espongono la loro istanza; `pcodeThis` e `case` in
  `makePCode`.
- Test: nuova fixture completa in `test/`; errori di compilazione verificati a mano.
- `AGENTS.md`, `purelexical.cpl` 11.1.
