## Context

Idea del proprietario del progetto (2026-12-27), nata dall'esempio documenti/fatture/DDT (`architetture.cpl`, «Non ancora: esplorare e decidere»; `docs/documenti/`).

Provato il 2026-12-27:
- il significato esiste gia'. Mettendo `Numera` in una base normale e il resto in `class Documento(Promessa) not liskov`, dentro `proc usa(Documento! d)` l'`assert d.numero = 7` dopo `d.Numera(7)` e' `proved`; con tutto nella classe aperta e' `not proved`. Una derivata che cambia la firma di `Numera` e' rifiutata; `d.Aggiungi(Riga())` resta `not proved` in tutti e due i casi;
- l'interprete (`classObj::vincolati`, `calcolaVincolati`) e `verify` (`TabClasse::vincolati`) tengono gia' il conto membro per membro;
- `liskov` come nome qualunque fra i modificatori di una firma da' 2 conflitti in lemon: dopo la firma puo' cominciare la condizione della freccia (`proc Close() Opened >> Closed`). Con un token suo i conflitti sono 0.

## Goals / Non-Goals

**Goals:** promettere un membro alla volta dentro una classe aperta, con le regole che ci sono gia'.
**Non-Goals:** aprire un membro di una classe normale; un significato nuovo di "promessa".

## Decisions

- **D1. Solo in una direzione.** `liskov` su un membro, mai `not liskov`. L'alternativa (una classe normale con un metodo aperto) e' stata scartata: `class A` non sarebbe piu' una promessa intera.
- **D2. Forma.** Fra i modificatori, in qualsiasi ordine, una volta sola (`'liskov' is repeated`): di func e proc accanto a `local`, `pure`, `generator`, `reads`, `modifies`; di attributi dopo la lista, accanto a `local`, `const`, `delegate`, e vale per tutti i nomi della lista. Vale con `abstract`, `native`, corpo separato (si scrive nella firma, non in `... proc C.m`) e metodi generici.
- **D3. Il token.** `passaToken` da' `TOK_LISKOV` solo fra la `)` che chiude i parametri di una func o proc in una classe e la freccia, `observer` o la fine della firma, e non subito dopo `reads`, `modifies` o una virgola (li' e' il nome di una variabile). Per gli attributi la parola arriva come nome dopo la lista, dalla regola che c'e' gia' per `delegate`. Una riga in `testiToken[]`.
  Conseguenza: una freccia la cui condizione comincia con una variabile `liskov` vuole le parentesi, `proc p() (liskov) >> ...`. Fuori da quel punto `liskov` resta un nome qualunque.
- **D4. Dove no.** `Init` (non segue la regola nemmeno nelle classi normali): `Init cannot be 'liskov'`. Fuori da una classe: `'liskov' is allowed only on a member of a class`.
- **D5. P-code.** `PROMISED "Numera Salva"` (75), subito dopo la dichiarazione, come `LOCAL`. Si emette se la classe e' `not liskov` (o se c'e' un motivo, D7b): altrimenti in una classe normale il p-code e' identico a quello senza la parola. Un pcode aggiunto non chiede una versione nuova. Un 75 senza operando e' ancora il vecchio pcode tolto, e resta `unknown pcode 75: recompile the source` (come per il 4).
- **D6. Interprete.** `pcodePromised` riempie `classObj::promessi`; `calcolaVincolati` vincola un nome se `liskov==1` **o** se e' in `promessi`; `calcolaPromesse` raccoglie i `post` con la stessa condizione. Tutto succede a `ENDCLASS`: le chiamate e gli accessi non cambiano.
- **D7. Messaggi.** Oggi finiscono con `(allowed only if m.A is 'not liskov')`, che qui sarebbe falso perche' `m.A` lo e' gia'. Se il membro e' vincolato perche' promesso: `(p is 'liskov' in m.A)`. Per `redef`: `class m.B: redef x: x is 'liskov' in m.A`.
- **D7b. Il motivo.** `liskov : "testo"` e `not liskov : "testo"`, nei quattro posti in cui si scrive la parola (classe aperta, classe normale, metodo, attributi). Come il messaggio di `assert` e' facoltativo e finisce nell'errore; provato in lemon: zero conflitti.
  - promessa non mantenuta: `(Numera is 'liskov' in m.Documento: il numero e' fiscale)`, o per una classe normale `(allowed only if m.A is 'not liskov'; m.A is 'liskov': testo)`. Se ci sono tutti e due vale quello del membro, il piu' vicino;
  - classe aperta: nella riga `reason:` di `verify`, `Fattura.Aggiungi takes RigaPrezzo! r ('not liskov': testo)`. L'interprete non lo mostra mai, perche' in quel caso non rifiuta niente.
  - **Differenza da `assert`**: e' una costante stringa, non un'espressione. L'errore nasce alla dichiarazione della classe, dove non ci sono valori da mostrare, e `verify` deve poterlo leggere senza eseguire.
  - P-code: il motivo e' in coda all'operando, `LISKOV "0 testo"`, `PROMISED "a b: testo"`. Senza motivo l'operando e' quello di prima. In una classe normale `PROMISED` si emette solo se il membro ha un motivo.
- **D8. Interfacce.** Con `class C <I>` e `I` `not liskov`, dei membri promessi si controllano firma e tipo, degli altri basta il nome, come oggi.
- **D9. `verify`.** `ClasseLetta` legge `PROMISED`; `tabellaClasse` ripete D6 e D7. Le regole delle chiamate su un ricevente non esatto non cambiano: guardano gia' il membro. Un metodo promesso che ne chiama uno aperto resta verificato come adesso: dentro il suo corpo la chiamata aperta e' codice ignoto.
- **D10. Impronte.** `domande.c` e `misto.c` contano `PROMISED` di una classe aperta, come `LISKOV 0`. Il motivo conta nell'impronta di una domanda `=?`, perche' dice l'intenzione a chi deve giudicare; non in quella di una libreria nativa, dove non cambia niente. Le classi che non lo usano tengono impronte e librerie di prima.

## Risks / Trade-offs

- [Un `post` promesso che dipende da un pezzo ancora aperto si rompe in una derivata] -> e' il significato della promessa: si vede nel metodo (`not proved`) e a runtime con `does not keep the post of`.
- [Si pensa che `liskov` su un metodo di una classe normale serva] -> innocuo, e il manuale lo dice.
- [Interprete e `verify` divergono] -> i programmi a caso di `liskov_casuali.py` e `contratti_casuali.py` generano anche membri promessi.

## Compatibilita'

I `.pcd` di prima non contengono `PROMISED` e non incontrano nessuna regola nuova: non serve ne' una versione ne' un ramo di compatibilita'.
