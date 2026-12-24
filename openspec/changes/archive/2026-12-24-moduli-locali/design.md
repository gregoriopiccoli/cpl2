# Design

## Context

Dopo `identita-moduli` ogni modulo ha un nome completo, e `import` puo' solo scendere nelle sottocartelle: `geo/base` lo possono
raggiungere solo i moduli di `geo/` (come `base`) e quelli delle cartelle che la contengono (come `geo.base`, `x.geo.base`).
Un modulo in `geo/sub/` **non** puo' importare `geo/base`, protetto o no.

## Decisioni

### D1. Decide il modulo interno, in testa

Chi legge `geo/base.cpl` vede subito che e' interno. Scartati: una cartella con un nome speciale (regola invisibile nel sorgente) e
l'elenco di chi puo' importare (`module for geo, geo.forme`: piu' preciso, ma il modulo interno deve conoscere chi lo usa; si puo'
aggiungere dopo).

### D2. La regola

Con cartella di un nome completo = la parte prima dell'ultimo punto (vuota nella cartella del programma), `Q` importa `P` interno se:

- cartella(Q) = cartella(P), oppure
- Q = cartella(P): la facciata.

| P | chi lo importa | |
|---|---|---|
| `geo.base` | `geo.api` | si', stessa cartella |
| `geo.base` | `geo` | si', facciata |
| `geo.base` | `main` | no |
| `geo.sub.x` | `geo.sub` | si', facciata di `geo/sub` |
| `geo.sub.x` | `geo.api`, `geo` | no: passano da `geo.sub` |

Conseguenze volute:

- la cartella e' relativa al programma: lanciando `geo/prova.pcd`, un programma dentro `geo/`, i moduli interni si importano. E' il
  posto naturale per le prove del gruppo;
- un modulo interno nella cartella del programma e' importabile da tutti i moduli di quella cartella;
- un modulo interno si puo' eseguire come programma.

### D3. Il simbolo e' local

Senza questo la protezione non regge: provato oggi, `geo.base.x` e `from geo import base` funzionano da qualunque programma.
`IMPORT` mette `FLAG_LOCALE` sul simbolo quando il modulo importato e' interno: messaggi, `Dict` e controlli sono quelli gia' esistenti
dei nomi `local`, e non serve una parola nuova nell'`import`.

I nomi copiati con `from geo.base import calcola` sono pubblici in `geo`: e' il modo di esporli.

**I valori escono comunque.** Un'istanza di una classe interna si puo' restituire, usare, passare a un parametro `any`: si protegge
il modulo, non i suoi oggetti. Per dichiarare una variabile di quel tipo serve che la facciata esponga la classe con `type`.

### D4. Quando si controlla

A ogni `import`/`from`, anche se il modulo e' in cache (lo ha caricato `geo`), e **prima** di eseguirlo. `MODULE_LOCAL` e' la
prima istruzione del p-code: il caricamento la riconosce e segna il programma, l'esecuzione non fa niente. Un import rifiutato non
esegue il modulo e non lo mette in cache. Chi importa e' il modulo del p-code (`prg->modulo`), anche nella sessione interattiva: da
`-i` si e' `stdin`, da `-i geo` si e' `geo`.

`Retrieve` non e' un import del programma: carica un modulo interno come gli altri, altrimenti non si rileggerebbe cio' che la
facciata ha salvato.

Il compilatore non controlla: compila un file alla volta e il modulo importato puo' non esserci ancora.

### D5. Sintassi

`module local`, `module native auto`, `module local native auto`. `native` resta in fondo, come nelle firme. `module local` ha le
regole di `module native auto`: prima istruzione, non nella sessione interattiva.

### D6. verify

L'obbligo `import geo.base` del modulo verificato diventa `refuted` con il messaggio dell'interprete. I moduli letti non si
verificano, come oggi: un import vietato al loro interno si vede verificando quel modulo. I nomi dei simboli interni vanno in
`Modulo::locali`, quindi `name base of geo` e' gia' `refuted`.

Attenzione: `verify geo/api` prende `geo/` come cartella del programma, quindi non puo' accorgersi di un import vietato da una cartella
piu' in alto; si vede verificando dal programma.

## Rischi

- Non e' una protezione di sicurezza: chi ha i sorgenti toglie la riga. Serve a rendere esplicita l'architettura.
- Aggiungere `module local` a un modulo esistente rompe chi lo importa da fuori: e' lo scopo, e l'errore dice quale modulo.

## Non incluso

L'elenco di chi puo' importare, `import x local` per nascondere il simbolo di un modulo pubblico, la verifica dei cicli fra gruppi.
