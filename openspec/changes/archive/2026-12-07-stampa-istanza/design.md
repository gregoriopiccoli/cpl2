# Design

## Context

`instanceObj::print()` (`interpreter.cpp`) restituisce `"<instance of "+theClass->getName()+"> ("+
printNomi()+")"`. `printNomi()` (in `contextObj`) e' condiviso con il container generico
(`"container "+printNomi()`), che resta com'e'. `getName()` della classe e' gia' qualificato dal
modulo (`m.P`). La stampa di un valore passa sempre da `print()`: `?`, i messaggi del type check
(`checkTipoLento`), il `print()` di `raise(v)`, le chiavi dei dict.

Sei fixture contengono la vecchia forma negli `.out`; in tre (`istanza_print`, `istanza_layout`,
`attributi_init`) la stampa era il modo di verificare valori, ordine del layout e inizializzatori.

## Goals / Non-Goals

**Goals:** forma breve per ogni stampa di istanza; test che verificano gli stessi fatti senza
dipendere dalla stampa.

**Non-Goals:** un metodo speciale di stampa definibile dall'utente (es. `ToString`); cambiare la
stampa di classi, moduli, container generico; un identificatore dell'istanza nella stampa.

## Decisions

- **Forma `<instance of m.P>`**: si toglie solo la parte fra parentesi, il prefisso resta quello di
  oggi, cosi' i messaggi d'errore cambiano solo nella coda. Alternativa scartata: `<m.P>` o
  `<instance m.P>`, piu' corte ma cambiano anche la parte che non era di debug.
- **`printNomi()` resta**: lo usa ancora il container generico; nessuna altra funzione da toccare.
- **Test riscritti, non solo rigenerati**: dove la stampa portava l'informazione verificata si
  sostituisce con letture esplicite dei campi, cosi' il test continua a provare qualcosa:
  - `istanza_print`: diventa la verifica della forma breve (anche dopo aver letto e assegnato campi)
    piu' la lettura `p.x, p.nome, p.z`;
  - `istanza_layout`: le righe `? d`, `? c1`, `? c2` diventano letture dei campi (`d.y, d.x, d.s`,
    `c1.a, c1.b, c1.r`, ...); l'uguaglianza delle posizioni fra istanze resta coperta
    indirettamente (le letture devono dare il valore giusto anche con la cache inline di `LOADX`
    che salta fra istanze);
  - `attributi_init`: `? dd.d, " ", dd` e `? "diamante: ", contatore, " ", xx` stampano i campi
    inizializzati (`dd.b`, `xx.l, xx.id, xx.r`);
  - `metodi_speciali`, `this_kw`, `class_types`: solo `.out` (e il commento di `metodi_speciali`
    riga 61 e di `class_types_err.cpl`).

## Risks / Trade-offs

- [Le chiavi dei dict sono il `print()` della chiave: tutte le istanze di una classe finiscono
  sotto la stessa chiave] → gia' oggi due istanze con gli stessi campi materializzati collidevano;
  usare istanze come chiavi non e' supportato. Da annotare in `todo.md`, fuori da questa change.
- [Debug meno comodo: non si vedono piu' i campi] → si leggono esplicitamente; il report `--gc` e
  `PRINT_PCODE_EXECUTION` non cambiano.
