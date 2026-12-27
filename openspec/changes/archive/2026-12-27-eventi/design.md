## Context

```
class Finestra
  var bool! aperta := true
  event chiusura(bool!@ annulla := false) modifies nil aperta >> until annulla
  proc chiudi()
    pre aperta
    var bool! no := false
    chiusura(@no)
    if not no
      aperta := false
    end
  end
end

class Editor
  var Finestra! w
  var bool! daSalvare := false
  proc Init(Finestra! x)
    w := x
  end
  proc controlla(bool!@ annulla) observer w.chiusura
    if daSalvare
      annulla := true
    end
  end
end
```

Chi emette e chi osserva non si conoscono; conoscono tutti e due l'evento. Per questo le regole stanno sull'evento, e ogni parte si controlla da sola.

## Decisions

Decise dal proprietario (2026-12-27): l'evento e' una proc senza corpo; emettere e' chiamarla; `until` sta sull'evento (D5). Le altre sono proposte.

- **D1. L'osservatore si dichiara nella firma, con la variabile.** `observer w.chiusura`, dove la grammatica ha gia' `observer`. Con una registrazione a
  runtime (`x.Add(f)`) `verify` dovrebbe conoscere `f`, spesso un `any`. Si decide a `ENDCLASS` sul tipo dichiarato di `w`, come per `delegate`: una classe,
  con o senza `!`, che ha quell'evento.
- **D2. Il collegamento segue la variabile.** Assegnare `w` scollega il vecchio oggetto e collega il nuovo; `nil` scollega. Vale per ogni istanza. In un
  metodo la variabile e' un attributo proprio o ereditato; una proc del modulo osserva una variabile del modulo (`observer t.cambiato`) o un modulo
  importato (`observer q.pronto`). Un metodo non osserva variabili del modulo: ogni istanza resterebbe collegata per sempre.
- **D3. Emette solo chi dichiara l'evento**: il codice eseguito sulla stessa istanza (metodi ereditati e derivate compresi), o il modulo. Si controlla alla
  chiamata, cosi' vale anche per `var any f := cambiato`. Altrimenti l'invariante e il `pre` andrebbero dimostrati ovunque.
- **D4. `modifies` di un evento parla solo del mondo di chi emette**: `this.x` e le variabili del suo modulo. `modifies nil` non impedisce a un osservatore di
  cambiare se stesso o il suo modulo. Senza la clausola gli osservatori possono fare qualunque cosa. `reads` non ha senso su un evento: errore.
- **D5. `until cond`** in fondo alla firma, come nella testa di un `for each`: si valuta dopo ogni osservatore, e se e' vera gli altri non girano. Vede i
  parametri e i nomi di chi emette. Un'istruzione `stop` nell'osservatore nasconderebbe a chi legge l'evento che non tutti girano.
- **D6. La risposta e' un parametro `@`**, con le regole di sempre. Senza osservatori resta il valore di chi emette.
- **D7. `pre` solo con la freccia** (`A >>`), perche' non c'e' un corpo. Lo garantisce chi emette, ogni osservatore lo trova vero e lo lascia vero: il secondo
  gira dopo il primo. Un `post` non c'e': senza osservatori nessuno lo garantirebbe.
- **D8. La firma dell'osservatore**: una proc con gli stessi parametri per posizione, tipi uguali o piu' larghi, `@` dove c'e' `@`. Gli ultimi si possono
  tralasciare (`proc registra() observer w.chiusura`); quelli in piu' hanno un default. Nell'evento niente variadici ne' parametri di tipo.
- **D9. L'ordine** e' quello di collegamento. Si gira sull'elenco com'era all'inizio dell'emissione, saltando chi nel frattempo si e' scollegato.
- **D10. Un errore** in un osservatore arriva a chi emette e ferma gli altri, come in una chiamata.
- **D11. L'osservato tiene vivi gli osservatori.** Con un riferimento debole smetterebbero di girare quando passa il GC, cioe' in un momento qualunque.
  `Done` di un osservatore gira quindi dopo che si e' scollegato, o quando si rilascia anche l'osservato.
- **D12. Le derivate** ereditano eventi e osservatori. Un metodo osservatore si puo' ridefinire: resta collegato, senza ripetere `observer`, e gira la
  ridefinizione. Un evento non si ridefinisce.
- **D13. Delega.** Un evento di `I` e' un membro esposto: `C <I>` deve dichiararlo, non si inoltra. Un decoratore osserva il suo delegato ed emette un
  evento suo: e' anche il modo di far salire un evento al contenitore ("bubble").
- **D14. `Clone`, `Save`** non copiano l'elenco degli osservatori. La copia di un osservatore si collega da sola, perche' le si assegna `w`.
- **D15. P-code.** L'evento e' una proc con un corpo scritto dal compilatore: `EVENT`, parametri, `ENDPARM`, `EMITEVENT "- e"` (mette sullo stack gli
  osservatori collegati adesso), un ciclo con il `pre`, `EMITEVENT <fine>` (esegue il prossimo o salta alla fine) e la condizione di `until`. Il `pre` sta nel
  ciclo: si controlla anche dopo ogni osservatore. Un osservatore comincia con `OBSERVER "<variabile> <evento>"`, che controlla il `pre` dell'evento. `OBSERVER "<proc> <variabile> <evento>"` dopo la proc.
- **D16. Il costo per chi non usa eventi e' zero.** Per gli attributi osservati basta un altro bit nel flag dello slot, che `STOREX` e `storeDirect` guardano
  gia'. Una variabile di modulo si scrive per posizione, senza guardare i flag: a fine caricamento `loadPcd` trova gli `OBSERVER` e sostituisce solo le
  scritture di quei nomi con una forma che collega. Una variabile osservata non si passa con `@` e non si usa in un `for`, come una costante.

### `verify`

- **D17. L'osservatore contro l'evento**, una volta sola, nel suo metodo: firma; non modifica cio' che `modifies` vieta (gli effetti ci sono gia', gli attributi
  per nome su qualunque oggetto, quindi anche `t.imposta(1)` che scrive `gradi`); il `pre` dell'evento e' un'ipotesi all'inizio, su `this.t`, e un obbligo alla
  fine. Un suo `pre` che non segue da quello dell'evento e' un errore.
- **D18. Chi emette**: `pre of T.cambiato` e `invariant of T` prima di emettere, come per `yield`: un osservatore puo' chiamare l'oggetto.
- **D19. Dopo l'emissione** restano gli attributi e le variabili del modulo che `modifies` non nomina. Il resto e' sconosciuto; per le variabili di altri moduli
  si puo' usare la somma degli effetti degli osservatori letti, se si conoscono tutti. I parametri `@` hanno un valore qualunque.
- **D20. Se un osservatore letto non mantiene l'evento**, i fatti di D19 sono `proved assuming observers`, non `proved`. Quelli di moduli che `verify` non legge
  non si vedono, come le classi derivate.
  Stato di `verify`: versione di tipo 10, che tiene solo gli attributi di chi emette; l'ipotesi e' un bool per emissione (`Ctx::ipotesiOsservatori`).
- **D21. `until`**: all'inizio di un osservatore la condizione e' falsa solo se `verify` sa che era falsa all'emissione. Non lo puo' sapere: nessuna ipotesi in
  questa change.

## Risks / Trade-offs

- **L'ordine** dipende da quando si assegnano le variabili. Con `until` conta chi arriva prima: va usato dove basta una risposta qualunque, non per la
  precedenza. Senza `until` un osservatore puo' cancellare la risposta di uno precedente. Va scritto nel manuale.
- **Un osservatore puo' girare durante il suo `Init`**, se l'osservato emette dopo l'assegnazione di `w`. Come per ogni metodo chiamato da dentro, `verify`
  segnala l'invariante come ipotesi. Assegnare `w` per ultima.
- **Rientranza**: un osservatore puo' far emettere di nuovo lo stesso evento, senza fine. Nessun controllo, come per ogni ricorsione.

## Da confermare con il proprietario

1. D3: emette solo chi dichiara l'evento.
2. D8: un osservatore puo' tralasciare gli ultimi parametri.
3. D10: un errore ferma gli altri osservatori.
4. D11: l'osservato tiene vivi gli osservatori.
5. Rimandata: `observer Voce.premuta`, con la classe al posto della variabile e il collegamento a mano (`v.premuta.Add(scelta)`), per molti oggetti creati a
   runtime. Si aggiunge senza cambiare il resto.
