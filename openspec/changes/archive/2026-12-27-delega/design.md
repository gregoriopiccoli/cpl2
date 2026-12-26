# Design

## Decisioni
Confermate dal proprietario (2026-12-26): D1, D2. Discussa con lui: D5. Le altre sono proposte da rivedere.

- **D1. Si inoltrano metodi e attributi.** Senza gli attributi un decoratore di una classe con `x`, `y`, `width`, `height` chiederebbe un'interfaccia di accessori pensata in anticipo: e' il problema della "fragile base class" che la delega deve evitare.
- **D2. La classe scrive `<I>`.** L'interfaccia dice che cosa la classe deve avere, il delegato chi lo fa. Si inoltrano solo i membri di `I`: un membro del delegato che non e' in `I` si raggiunge con `s.f.nome`. Un delegato in una classe senza `<I>` non serve a niente ed e' un errore.
- **D3. Si decide a `ENDCLASS`, sui tipi dichiarati**, non sull'oggetto contenuto. Per ogni membro di `I`: quello della classe, proprio o ereditato; se no quello dell'unico delegato la cui classe lo ha, con le regole di oggi su firme e tipi; in due delegati e' un errore; in nessuno l'errore di oggi. Non vince il primo: riordinare due righe cambierebbe il programma in silenzio. Il tipo del delegato e' una classe, con o senza `!`; non serve che dichiari `<I>`, cosi' un'interfaccia si puo' coprire meta' per uno.
- **D4. L'attributo non si copia.** `s.width` legge e scrive l'attributo di `f` in quel momento: `f` si puo' riassegnare. `Clone` e `Save` vedono `f` come ogni attributo, e gli attributi inoltrati no.
- **D5. `this`.** Nei metodi scritti nella classe e' il decoratore; in un metodo inoltrato e' il delegato, perche' la chiamata e' `f.m(...)`. Se `Finestra.ridisegna` chiama `disegna()` parte quello di `Finestra`. Tenere `this` sul decoratore lo farebbe dipendere da quali metodi `Finestra` chiama al suo interno. Va scritto in evidenza nel manuale.
- **D6. Gli accessori sostituiscono un attributo.** Con `get_width` nella classe, `s.width` chiama quello; la meta' che manca (`set_width`) va al delegato.
- **D7. Il nome nudo non cambia.** Nei metodi del decoratore si scrive `f.x` o `this.x`. Se `x` da solo arrivasse al delegato, un attributo nuovo di `Finestra` nasconderebbe un nome del modulo usato dal decoratore.
- **D8. Si inoltra cio' che `<I>` chiede**, cioe' i membri esposti di `I`: la regola e' della change `interfaccia-esposta`, che va fatta prima. I `local` e `Init` non si chiedono a nessuno, quindi qui non serve un'eccezione.
- **D9. Metodi speciali.** `Clone` e `Print` sono quelli del decoratore, scritti o di default; `Done` pure. Gli altri (`Eq`, `Slice`, `Storeslice`, `Multislice`, `Multistoreslice`, `Call`) si inoltrano come ogni metodo.
- **D10. Enum e stati.** Un enum di `I` e' quello di `I`. Uno stato con nome vale per il decoratore quando vale per il delegato, come predicato (`s.Visibile`) e come tipo (`s is Finestra.Visibile`); una classe puo' scriverne uno suo.
- **D11. Contratti.** Un metodo inoltrato controlla `pre` e `post` sul delegato. Se la classe scrive accessori o metodi che cambiano cio' che si vede, i `post` di `I` si controllano anche sul decoratore, come per ogni metodo di `<I>`: li' un nome di `I` che il decoratore non ha come attributo (`width`) si legge come `s.width`. Senza questo `verify` userebbe un `post` che non vale.
- **D12. Invarianti.** Un metodo inoltrato o una scrittura `s.width := v` da fuori controlla quelli del delegato e, alla fine, quelli del decoratore, che possono nominare `f`.
- **D13. Il p-code** e' `DELEGATE "f"` dopo la dichiarazione dell'attributo, nel numero 4, libero. Il vecchio `DIV` (4) non aveva operando: `loadPcd` tiene il messaggio di oggi per un 4 senza operando. `delegate` e' un nome contestuale, come `liskov`.
- **D14. Il costo.** L'inoltro sta nel ramo di `instanceObj::load`/`store` che oggi da' l'errore, dopo gli accessori e fuori linea. Un membro inoltrato costa le due ricerche.
- **D15. Un ciclo di delegati** (`s.f := s`) e' un errore, non una ricorsione senza fine in C++.
- **D16. `verify`.** Oggi una scrittura precisa su `n` lascia gli attributi di ogni oggetto diverso. Con la delega un `Finestra! p` puo' essere un decoratore di `n`, anche di un modulo che `verify` non vede. Quindi dopo una scrittura su un altro oggetto gli attributi di `p` si conoscono solo se `p` e' certamente una casella vera: un oggetto costruito nell'unita', di una classe senza delegati, o `this`. La regola vale sempre, non solo con una delega nel programma.

- **D17. Nessun limite a `get_x`; un avviso di `verify`.** (Deciso dal proprietario, 2026-12-27: "ho mille esempi dove un getter fa operazioni complesse".) Chi legge `w.width` suppone che la lettura non cambi niente di visibile. Sul decoratore, un `get_x` che sostituisce un attributo dell'interfaccia da' l'obbligo `get_x changes nothing visible`: `not proved` se scrive un attributo non `local` o una variabile del modulo, o se non si sa; mai `refuted`, perche' il programma non si ferma. Un attributo `local` (un risultato salvato) si puo' scrivere. Le altre `get_x` restano come sono.

## Misura di D16
Una copia di `verify` con la regola, su tutti i `test/verifica/*.ver`: nessun `proved` perso su circa 1500, due `refuted` diventano `not proved`. Una seconda copia, in cui ogni scrittura di un altro oggetto fa dimenticare tutti gli attributi di `p` (con D6 `get_x` puo' leggere altro), da' lo stesso risultato: si usa questa. Il controesempio che la richiede:

```
proc f(Conto! p, any collega)
  var Conto n := Conto()
  collega(p, n)
  var int! prima := p.saldo
  n.saldo := 1000
  assert p.saldo = prima        -- oggi proved; falso se p delega a n
end
```

## Misura di D17 (2026-12-27)
Quattro `verify` su tutti i sorgenti di `test/` e `test/verifica/` (tranne `serializzazione`), `docs/esempi di leggi.cpl` e un programma scritto per la prova, con finestre e conti passati come parametri: 3044 obblighi `proved` in tutto, 94 nel programma.

| un `get_x` che sostituisce un attributo | `proved` persi | di cui nel programma | `refuted` persi |
|---|---|---|---|
| non modifica niente | 0 | 0 | 3 |
| puo' modificare altri oggetti (il `pure` di oggi) | 12 | 7 | 8 |
| puo' fare qualunque cosa | 13 | 8 | 8 |

I persi sono il modo normale di scrivere: `if w.width < 5000`, poi `w.width := w.width + n`. Se la lettura puo' cambiare l'oggetto, la seconda non vale quanto la prima. Il guadagno viene tutto dal "non modifica niente", che quindi si suppone (D17); `pure` non servirebbe, perche' permette di modificare un altro oggetto.

## Rischi
- **Leggere un attributo puo' eseguire codice** (D6): misurato, si veda sotto; la proposta e' D17.
- **Gli stati come tipo** (D10) si valutano oggi sull'istanza: vanno portati sul delegato in ogni punto che chiama `statoVale`.
- **`native auto`** legge gli attributi con una cache e, se non trova la casella, passa da `load`: va controllato, non riscritto.
- **Un membro nuovo di `Finestra` con il nome di uno del decoratore** ma firma o tipo diversi e' un errore a `ENDCLASS`; con la stessa firma diventa una ridefinizione in silenzio, come con l'ereditarieta'.

## Risposte del proprietario (2026-12-27)
- `delegate local` e' ammesso; `Print` non si inoltra; D17 come sopra.

## Risolte scrivendo il codice (2026-12-27)
- Un'interfaccia generica (`<Cella[int]>`) funziona: il parametro di tipo `T` si inoltra come valore.
- D16 vale anche per le scritture di contenitori e di variabili di modulo e per le chiamate, perche' un `get_x` puo' leggerle: nessun `proved` perso in tutte le prove, tre `refuted` diventano `not proved`. La casella e' vera quando la classe con cui l'oggetto e' costruito (o quella di `this`) ha l'attributo nel suo layout.
- Per `set_x` c'e' lo stesso avviso, limitato alle variabili di modulo: `modifies` e le chiamate risolte suppongono che `p.x := v` non ne cambi. Gli attributi si dimenticano gia'. Confermato dal proprietario (2026-12-27).
- I programmi casuali hanno trovato due crash dell'interprete: `LOAD` aumentava `sp` prima di leggere il nome (un nome nudo in un contratto puo' eseguire un `get_x`); un metodo inoltrato con dei post perdeva un livello di contesto per ogni delegato attraversato.

## Limiti che restano
- Per una `C <I>` che non delega, `c is I.Stato` si ferma con `name not found` se la condizione nomina un `local` di `I`.
- `verify`: interfacce e delegati di altri moduli, corpo dei metodi inoltrati, invarianti del decoratore dopo una chiamata inoltrata.
