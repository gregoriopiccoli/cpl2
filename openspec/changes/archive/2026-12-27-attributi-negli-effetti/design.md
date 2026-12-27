## Context

`verify` registra gia' gli accessi agli attributi di `this`, ma in una voce sola (`voceThis`, "il contenuto del ricevente") che gli obblighi e `--effects`
saltano. Serve a chi chiama: `o.m()` con `o` variabile del modulo conta come modifica di `o`. Manca il nome dell'attributo.

## Decisions

D4 e D5 confermate dal proprietario (2026-12-27).

- **D1. Si scrive `this.zzz`, non `zzz`.** Un nome nudo resta una variabile del modulo: chi legge la firma vede subito se cambia l'oggetto o il modulo, e
  un attributo aggiunto a una base non cambia il significato di una lista gia' scritta.
- **D2. `this` da solo** copre tutti gli attributi, come il nome di un modulo copre le sue variabili. `elaborate` scrive sempre i nomi.
- **D3. Che cosa conta** e' la regola delle variabili: assegnare, passare con `@`, cambiare il contenuto attraverso il nome (`this.d["a"] := 1`,
  `f.width := 3` con `f` attributo e' una modifica di `this.f`). Valgono anche gli attributi ereditati e i `local`: la lista descrive il corpo.
- **D4. Un attributo mancante e' `refuted`**, come una variabile. L'alternativa e' tacere o dare un avviso, ma `modifies xxx` resterebbe `proved` su un
  metodo che cambia altro. Costa: le clausole gia' scritte sui metodi vanno completate.
- **D5. Gli altri oggetti restano fuori.** `p.x := 1`, con `p` parametro, non si conta, come oggi il contenuto dei parametri. Una forma `Conto.saldo`
  ("il saldo di un Conto qualunque") si potrebbe aggiungere dopo, senza cambiare queste. Resta il limite degli altri nomi: se `p` e' lo stesso oggetto di
  `this` la modifica non si vede.
- **D6. Il compilatore controlla quello che vede.** `this` fuori da un metodo e' un errore. Il nome si controlla solo se la classe non ha basi: una base
  puo' stare in un altro modulo. Negli altri casi lo controlla `verify`, con la tabella dei membri.
- **D8. Costanti, stati, invarianti.** Un attributo `const` non conta, come le costanti del modulo. Gli attributi letti dalla condizione di uno stato o da un
  invariante contano, come gia' le variabili del modulo.
- **D7. Chi chiama.** Una chiamata su un'altra istanza traduce ogni `this.x` del chiamato nella voce del ricevente, come oggi; su `this` lo tiene com'e'. Le prove dopo
  una chiamata usano gia' i nomi degli attributi (`Effetti::attributi`) e non cambiano. Una clausola non si usa mai come ipotesi.

## Risks / Trade-offs

- `this.m()` e `m()` dentro la classe restano codice sconosciuto, perche' una derivata puo' ridefinire `m`: molte liste di metodi restano `?` o `not proved`.
  E' il limite di oggi, ma sugli attributi si nota di piu'. Si risolverebbe obbligando le ridefinizioni a rispettare la lista della base: un'altra change.
- `voceThis` e' usata anche per gli accessori dei delegati (`get_x changes nothing visible`) e per i `Done`: la voce con il nome deve comportarsi li' come
  quella di oggi, altrimenti cambiano altri esiti.
