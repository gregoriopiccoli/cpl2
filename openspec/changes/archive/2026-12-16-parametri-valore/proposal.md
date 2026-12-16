# Proposal

## Why

Oggi i parametri di un generico sono solo tipi. `deptypes.cpl` vuole anche **valori**:
`class [T, int dim] vector`, in cui `vector[int,10]` e `vector[int,20]` sono classi diverse e i
metodi leggono `dim`, e `func [T, int n] f()`, con il controllo che due argomenti
`vector[T,n]` abbiano lo stesso `n`. In cpl2 i tipi sono già valori a runtime e `GENERIC_INST`
riceve oggetti dalla pila, quindi quasi tutto c'è già: mancano la sintassi del parametro, i
controlli all'istanziazione e il legame dei valori nell'inferenza. È il significato **A** delle
note di progetto: il valore sta nel tipo e vale per tutte le istanze di `vector[int,10]`.

## What Changes

- **Parametri valore** nella lista dei parametri di classi, func, proc e metodi generici:
  `[T, int dim]`, `[int n]`, `[T<ord>, str nome]`. Un parametro valore è un tipo seguito da un nome.
  Parametri di tipo e parametri valore si mescolano in qualunque ordine. Un parametro valore non ha
  vincoli `<...>`.
- **Tipi ammessi**: `int`, `str`, `bool`, `date`, `datetime`, `clocktime`, enum, loro `T!`, unioni
  di questi e tipi `with` su questi (attraverso un alias: `type int with this>0 positivo`, poi
  `[T, positivo dim]`). Un altro tipo (`float`, contenitori, classi, `any`, firme) è un errore
  alla dichiarazione del template.
- **Istanziazione**: l'argomento di un parametro valore è un **valore** del tipo dichiarato,
  controllato con le regole di `is` (quindi niente `nil`, e il predicato `with` gira sempre). Si
  scrive come nome (`vector[int, n]`, già oggi un `LOAD n`) o come letterale (`vector[int, 10]`,
  `-1`, `"a"`, `true`, `false`, una data `#...#`). Un'espressione calcolata (`vector[int, n+1]`)
  non è ammessa: si passa con una `const`.
- **Cache e nome**: due istanziazioni sono la stessa classe/func se i tipi coincidono (come oggi) e
  i valori sono uguali (stesso tipo e `=`). L'istanziazione si stampa con il valore:
  `<class m.vector[int, 10]>`, una stringa fra virgolette.
- **Il parametro nel corpo**: come un parametro di tipo, è una costante; nella classe istanziata è
  un membro costante (`vector[int,10].dim` vale `10`), nei metodi è lessicale, nel corpo di una
  func generica si legge per nome. Assegnarlo o ridichiararlo è un errore di compilazione.
- **Inferenza e uniformità**: chiamando `proc [T, int n] p(vector[T,n] a, vector[T,n] b)` senza
  argomenti, `n` si deduce dalle istanze passate, ed è un errore se `a` e `b` danno valori diversi
  (`cannot infer n of proc m.p: 10 and 20`). Per i valori niente allargamenti (a differenza di
  `int`/`float` per i tipi). Il controllo c'è sempre, anche senza `-c`.
- **Metodi generici ridefiniti**: un parametro valore e un parametro di tipo nella stessa
  posizione, o due parametri valore di tipi diversi, sono un errore a `ENDCLASS`.
- **P-code**: l'operando di `GENERIC_CLASS`/`GENERIC_FUNC` ha una forma nuova per il parametro
  valore (`dim=1`, preceduta dal p-code del suo tipo, come i vincoli). Il p-code vecchio non la
  contiene mai: **nessun cambio di `PCODE_VERSIONE`**. I sorgenti senza parametri valore producono
  lo stesso p-code byte per byte.
- **Invariato**: le chiamate di func e metodi normali non costano di più; `verify` tratta il
  parametro valore come un valore qualsiasi del suo tipo (le chiamate a queste generiche restano
  non risolte).

Fuori da questa change: argomenti calcolati negli argomenti di un tipo (`n+m`), la forma implicita
(`proc p(vector[int,n] a)` senza dichiarare `n`), l'inferenza per i costruttori (`vector(1,2,3)`),
il significato B (un attributo costante fissato da `Init`), l'inferenza stretta per i tipi dentro
un modello (`vector[int,10]` e `vector[float,10]` deducono ancora `T=float`).

## Capabilities

### New Capabilities
- `generic-value-parameters`: parametri valore dei generici: dichiarazione, tipi ammessi,
  istanziazione e controllo del valore, cache e nome delle istanziazioni, il parametro nel corpo e
  nei metodi, inferenza con il controllo di uniformità, ridefinizioni, errori.

### Modified Capabilities
- `generic-syntax`: un parametro della lista può essere anche `tipo nome`; gli argomenti di un
  generico istanziato possono essere anche letterali (interi, anche negativi, stringhe, `true`,
  `false`, date).
- `pcode-format`: la forma nuova dell'operando di `GENERIC_CLASS`/`GENERIC_FUNC` non cambia la
  versione del p-code.

## Impact

- `cpl2.gram`: `generic_par ::= type ID`, i letterali in `targ_list`; rigenerare `cpl2.c`/`cpl2.h`
  (nessun conflitto lemon).
- `parser.c`: `parTipoAggiungi` per il parametro valore (`dim=1`), operando di `GENERIC_CLASS`/
  `GENERIC_FUNC`, il messaggio `'n' is a value parameter and cannot be declared`, i letterali degli
  argomenti (`letteraleIntero`, `emitDateConst`).
- `interpreter.cpp`: `pcodeGenericClass`/`pcodeGenericFunc` (lettura dell'operando, tipo del
  parametro), `templateObj` (tipi dei parametri valore, controllo alla dichiarazione, `istanzia`,
  cache, nome, `print`), `istanziaClasse`/`istanziaFunzione` (membro con tipo dichiarato),
  inferenza (`variabileTipo` di un valore, `legamiTipo::lega`, `deduciTipo`), `expandBaseClasses`.
- `verify.cpp`: conteggio dei valori sulla pila (`vincoliGenerico`) e nomi dei parametri con `=`;
  le generiche con parametri valore non entrano in `funcGeneriche`.
- Fixture nuove in `test/`, `test/verifica/`; `AGENTS.md`, `deptypes.cpl` (le note diventano
  "fatto"/"non fatto").
