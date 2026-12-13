# Design

## Context

Oggi l'operando di `CALL` è un intero: `flags*1000000 + n`. Chi lo produce e chi lo legge:

- **Compilatore** (`cpl2.gram`): `par_expr` restituisce `1` (valore), `1000002` (nome con
  valore), `1000001` (`@v`), `3000001` (`x!`); `par_list` combina i flag in OR e somma i conteggi;
  `ref ::= ref LPAR par_list RPAR` fa `emit_i(P_CALL,N)`. I costruttori tipizzati emettono
  `CALL N`/`CALL 2N` senza flag.
- **Interprete**: `makePCode` fa `atoi` e sceglie la classe con due soglie
  (`CALL_CON_RIBALTA`=2000000, poi `CALL_CON_NOMI`=1000000). `pcodeCall::exec` usa `value` come
  numero degli argomenti; `pcodeCallNamed` e `pcodeCallRibalta` tengono l'operando in `value` (per
  la stampa) e il numero in `n`.
- **`verify`**: `Ins::n` è `atoll(op)`; `effetto()` usa `n%1000000`, `chiamata()` usa
  `n%1000000` e risolve solo se `n<1000000`.
- **Intestazione**: `emit_ver("0.0.1")` in `parse()` (`parser.c`), la stringa `"#cpl20.0.1"` in
  `pcodeProgram::loadPcd` e in `verify.cpp`. `asm` copia la riga così com'è.
- **`--jit`**: `jitPrepara` in `jit.cpp` decide solo con l'esistenza dei file e le date; non apre il
  `.pcd`. `jit.cpp` non sa nulla dell'interprete.

## Goals / Non-Goals

**Goals:**
- Operando di `CALL` leggibile, `<n>[ <flag>]`, analizzato solo al caricamento.
- Una sola definizione della versione del p-code, usata da compilatore, interprete e `verify`.
- Un p-code di un'altra versione dà un messaggio chiaro, e con `--jit` si ricompila da solo.
- La regola "l'interprete esegue anche le versioni precedenti" scritta in `AGENTS.md`.

**Non-Goals:**
- Eseguire p-code `0.0.1`: per questa volta no (cpl2 non è pubblicato).
- La semantica del flag `V` (l'ingresso non controllato): qui solo il posto nel formato.
- Cambiare `asm`, `CALL` dei costruttori tipizzati, il percorso di esecuzione delle chiamate.

## Decisions

**D1. I flag nella grammatica restano bit, la stringa si fa all'emissione.** `par_expr`/`par_list`
continuano a calcolare un intero, ma con i flag in bit alti espliciti (per esempio
`FLAG_CALL_NOMI = 1<<24`, `FLAG_CALL_RIBALTA = 1<<25`, conteggio nei bit bassi) invece della
moltiplicazione per 1000000. L'azione di `ref ::= ref LPAR par_list RPAR` chiama una funzione
di `parser.c`, `emitCall(int)`, che scrive `CALL <n>` con `emit_i` quando non ci sono flag e
`CALL <n> N`/`S`/`NS` con `emit_s` altrimenti. Così l'OR dei flag in `par_list` resta una riga, e
le chiamate senza flag producono byte per byte lo stesso p-code di oggi. Alternativa scartata:
far diventare `par_list` una stringa: più allocazioni nella grammatica e niente di guadagnato.

**D2. L'interprete analizza l'operando in `makePCode` e passa il numero già pronto.** Una
funzione `leggiOperandoCall(const char* s, int& n, unsigned& flag)` (in `interpreter.cpp`, vicino
a `intConstValida`) legge l'intero, poi lettere `N`/`S`/`V` dopo un solo spazio, e rifiuta
ripetizioni, lettere sconosciute e testo in più. `makePCode` sceglie: `S` → `pcodeCallRibalta`,
altrimenti `N` → `pcodeCallNamed`, altrimenti `pcodeCall` (anche con `V`, per ora). Tutte e tre
ricevono `n` e i flag; `value` diventa `n` per tutte, e `print()` ricostruisce le lettere dai flag
per la traccia. `pcodeCall::exec` non cambia (usa `value` come oggi), quindi il percorso caldo è
identico. Le costanti `CALL_CON_NOMI`/`CALL_CON_RIBALTA` spariscono.

Un operando malformato: `makePCode` non può segnalare errori, quindi `loadPcd` lo controlla
come fa con `INT_CONST` (`if (code==P_CALL && !operandoCallValido(line+1)) malformato=true;`)
e il file è `<file> has errors!`. La stessa funzione serve a entrambi.

**D3. La versione è una macro in `pcodes.h`.** `#define PCODE_VERSIONE "0.0.2"`: `pcodes.h` è
già incluso da compilatore (via `pcodes.c`), interprete e `verify`. `parse()` fa
`emit_ver(PCODE_VERSIONE)`; `loadPcd` e `verify` confrontano con `"#cpl2" PCODE_VERSIONE`.
Una prima riga che inizia con `#cpl2` ma è diversa è "un'altra versione"
(`<file>: p-code version <v>, expected 0.0.2`, dove `<v>` è il resto della riga dopo `#cpl2`);
una che non inizia con `#cpl2` resta "not a compiled cpl2 file" / "is not cpl2 p-code".

**D4. `--jit` legge l'intestazione senza conoscere la versione.** `jitPrepara` riceve un terzo
parametro, l'intestazione attesa (`const std::string&`), così `jit.cpp` resta indipendente
dall'interprete. Quando il sorgente esiste e il `.pcd` esiste ed è aggiornato per data, legge la
prima riga del `.pcd` (`std::ifstream`, binario, portabile a Windows); se è diversa
dall'intestazione attesa, ricompila come per un `.pcd` più vecchio. Senza sorgente non ricompila
nulla: il caricamento dà poi il messaggio di versione di D3. `jitControlla` passa
`"#cpl2" PCODE_VERSIONE`. Leggere una riga costa poco ed avviene una volta per percorso per
processo (`theJitVerificati`).

**D5. La regola sulle versioni precedenti va in `AGENTS.md`, non nel codice.** Una nuova
sezione accanto all'intestazione del formato: chi cambia il formato del p-code alza
`PCODE_VERSIONE` e, da `0.0.2` in poi, `loadPcd` deve continuare a eseguire le versioni
precedenti (per esempio tenendo una tabella delle versioni accettate e traducendo i pcode
cambiati al caricamento). `0.0.1` è l'unica eccezione.

**D6. `verify` legge numero e flag dall'operando.** `Ins::n` resta `atoll(op)`, che per
`"3 N"` dà `3`; si aggiunge `Ins::flagCall` letto dalla parte dopo lo spazio. `effetto()` usa
`n+1`, `chiamata()` risolve solo se `flagCall==0` (`V` compreso: è la chiamata che `verify` stesso
scriverà, va trattata come senza flag, ma oggi non compare mai). Un `.pcd` riscritto con `V` deve
restare verificabile.

## Risks / Trade-offs

- [Inlining di `procObj::call` e `run()`] → `pcodeCall::exec` e i percorsi di chiamata non
  cambiano; callgrind su `fib(22)` e sul ciclo di metodi prima e dopo, stesso `Ir` per chiamata.
- [P-code `0.0.1` in giro (`*.pcd` nella radice, `test/*.pcd`)] → sono file non tracciati; senza
  `--jit` danno il messaggio di versione, con `--jit` si ricompilano. `runtest` ricompila sempre.
- [Fixture con blocchi di p-code atteso nei commenti] → si cercano le `CALL` con flag nei commenti
  (`grep -n "CALL [0-9]\{7\}" test/*.cpl`); oggi non ce ne sono, solo `CALL 0`/`CALL 1`.
- [`verifica_ottimizzazioni.cpl` parla di `CALL 4000000+n`] → si aggiorna la sezione 2 al nuovo
  formato (`CALL <n> V`).
- [Un `.pcd` scritto a mano con un operando numerico vecchio, `CALL 1000003`] → con la versione
  alzata non arriva mai a `makePCode`; se avesse l'intestazione nuova, si leggerebbe come un
  milione di argomenti: accettato, perché un p-code a mano con l'intestazione nuova è nuovo.
