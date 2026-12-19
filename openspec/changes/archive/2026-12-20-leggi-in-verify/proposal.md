# Proposal

## Why

Le leggi (change leggi-e-test) dicono cose che `verify` non sa ricavare da solo: "la distanza e'
simmetrica", "`somma` e' commutativa". Oggi `verify` le salta (le unita' `law.*` non sono
verificate), e una chiamata risolta da' un valore **nuovo** ogni volta: non sa nemmeno che due
chiamate di una func pura con gli stessi argomenti danno lo stesso risultato. Cosi' un `assert
d(p, q) = d(q, p)` in una func che riceve un'implementazione `d` di `distanza` resta `not proved`,
anche se la legge lo dice esattamente. `docs/leggi in cpl2.md` e `todo.md` (voce 44) tengono "le
leggi come ipotesi in verify" fra le cose da fare.

## What Changes

- **Coerenza funzionale delle func pure.** Una chiamata risolta di una func **pura** del modulo il cui
  risultato e' `int` o `bool` (anche `!`) vale un'applicazione di una funzione non interpretata del
  risolutore, `f(argomenti)`, invece di un valore nuovo: due chiamate con gli stessi argomenti danno
  lo stesso risultato. Se un parametro non e' `int`/`bool` (un oggetto, un contenitore) l'applicazione
  ha anche lo **stato** come argomento, che cambia a ogni effetto (scrittura di un attributo, chiamata
  non pura...). Lo stesso per la chiamata di un valore di tipo **astratto puro** (`d(p, q)` con `d` di
  tipo `distanza`): la funzione e' quella dell'astratta, con l'implementazione come argomento. E' un
  fatto vero (una func pura non ha effetti ne' legge variabili), non un'ipotesi: i risultati restano
  `proved`.
- **Le leggi come ipotesi.** Le leggi **a una riga** di una func pura o di un'astratta pura del modulo
  diventano ipotesi su quelle applicazioni: per ogni applicazione che compare nell'unita', ogni legge
  del soggetto si istanzia sugli argomenti (la legge vale per tutti i valori dei suoi tipi, quindi
  anche per quelli).
- **Ipotesi segnalate** (decisione del proprietario): le leggi sono solo testate, non dimostrate.
  Un obbligo si prova prima **senza** le leggi; solo se non basta si riprova **con** le leggi, e se
  cosi' si dimostra esce come `proved assuming laws`. Il riepilogo aggiunge `(<l> assuming laws)`
  quando ce n'e' almeno uno. Un `proved` senza nota resta vero senza condizioni.
- Le leggi con il corpo (`post`), quelle delle classi, di func non pure o con risultato non
  `int`/`bool` non si usano; restano dei test.
- Nessuna modifica a compilatore, p-code e interprete.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: coerenza funzionale delle func pure, leggi come ipotesi, l'esito `proved
  assuming laws`.
- `function-laws`: le leggi a una riga sono usate da `verify`.

## Impact

- `verify.cpp`: un registro delle applicazioni per unita', i simboli `declare-fun` delle funzioni pure
  e delle astratte, lo stato (contatore delle versioni in `effetti()`), l'istanziazione delle leggi
  (esecuzione simbolica dell'unita' `law.<s>.<n>` con i parametri legati), la seconda query, l'esito e
  il riepilogo.
- Test: `test/verifica/leggi_ipotesi.cpl` + `.ver`; i `.ver` esistenti invariati (nessun obbligo
  cambia esito, o se cambia si controlla e si documenta).
- Manuali: `docs/verify in cpl2.md` (esiti, leggi, "Cosa non c'è ancora"), `docs/leggi in cpl2.md`
  (togliere il limite); `AGENTS.md`, `todo.md` (voce 44).
