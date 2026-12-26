# Design

## Decisioni
- **D1. Esposto** vuol dire raggiungibile con il punto su un `I`: non `local`. `Init` e' escluso anche se si puo' chiamare con il punto. (Deciso dal proprietario.)
- **D2. Vale per ogni `<I>`**, con o senza un delegato: una regola sola.
- **D3. Esposto da tutte e due le parti.** Il nome in `C` c'e', ma se e' `local` chi ha un `I` non lo puo' usare: `class m.C: x is local, but m.I exposes it`.
- **D4. Un membro `local` di `I` puo' esistere in `C` con lo stesso nome** e un altro tipo: sono due cose diverse, e non si confrontano.
- **D5. I `post` che nominano un `local` di `I`** non sono promesse per chi implementa: il nome in `C` non c'e', o e' un'altra cosa. Oggi il `post` si valuta su `C` (`k.C.p does not keep the post of k.I.p`). Lo stesso se a nominarlo e' un `pre` o uno stato di quel metodo, che decide se il `post` vale. Per `C(I)` niente cambia: `C` eredita anche i `local`.
- **D6. `verify` non deve credere a un `post` che nessuno controlla.** Su un ricevente di tipo `I`, che puo' essere di una classe che lo implementa, quei `post` non sono ipotesi; su un'istanza certamente di `I` si'.
- **D7. I costruttori** non fanno parte di `<I>`, come non fanno parte della regola di Liskov (`Init` ne e' gia' fuori).

## Risposte del proprietario (2026-12-26)
- **D8. `Done`** e' escluso come `Init`.
- **D9. `Clone` e `Print`** non sono mai "mancanti": ogni istanza li ha.
- **D10. La regola vale per tutti**, anche per un `.pcd` gia' compilato: nessuna compatibilita' da tenere.

## Trovato scrivendo il codice
- **D11. La testa.** Se un `pre`, un `old.x` o lo stato del metodo nomina un `local`, a chi implementa non si chiede nessun `post` di quel metodo: la testa si valuta tutta insieme. `verify` lo dice, quando il metodo ha un suo `pre`: `pre wider than I.r not proved`, `the contract names a local member`.
- **D12. Un `I` ricevuto da fuori puo' non avere `Init` e `Done`**: `member Init of I` e' `not proved`. `Clone` e `Print` possono essere quelli di default: i loro `post` non sono ipotesi, e il tipo dichiarato del risultato vale solo se il default ci sta. `this` nel corpo di un metodo e' sempre di una derivata (`Esec::forseConforme`).
- **D13. Un errore di `verify` che c'era gia'.** L'attributo `x` di `C <I>` e quello di `I` erano due caselle diverse anche sullo stesso oggetto: `post of I.p refuted` su un `p` giusto, e in un metodo di `C` `assert altro.s = prima` `proved` dopo `s := 5`, falso con `altro` uguale a `this`. Ora sono la stessa (`attributoUnito`); con tipi diversi (solo sotto un'interfaccia `not liskov`) l'attributo non e' modellato.

## Limiti
- `c is I.Pronta`, con la condizione dello stato di `I` che nomina un `local`, si ferma con `aperta name not found` se `C` implementa `I`. Gli stati di un'interfaccia sono materia della change `delega` (D10).
- Il parametro di tipo di una classe generica e' un membro esposto: `class C <cella[int]>` deve avere un `T`, come prima.
