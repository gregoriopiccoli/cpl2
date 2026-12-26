# Design

## Decisioni
- **D1. Ogni valore di un enum ha un'identita' fissa** (`ev<k>`, nel solver il letterale `-k`), uguale in ogni unita' e in ogni modulo: la chiave e' il nome completo dell'enum. Le identita' degli oggetti non bastavano: ne nasce una nuova a ogni lettura.
- **D2. Un valore sconosciuto e' uno di quelli dell'enum** (`idDiEnum`): se non e' nessuno degli altri e' l'ultimo. Cosi' l'`else` di uno `switch` sa quale caso resta, e nessun controesempio inventa un valore.
- **D3. Alla fusione di due cammini l'identita' segue il ramo** (`unisciId`), solo per gli enum.
- **D4. Due enum diversi non hanno valori uguali**, anche con lo stesso nome in posti diversi. Per l'interprete l'uguaglianza e' l'identita' del valore.
- **D5. Il costruttore si esegue** (`costruisci`, `corri`) nello stato di chi chiama: attributi nil, inizializzatori delle basi e poi della classe, `Init`. Gli obblighi del corpo sono gia' della sua unita'; qui valgono come ipotesi, perche' se la costruzione finisce non c'e' stato un errore.
- **D6. Se il corpo non si segue** (un ciclo, un `try`, un pcode non modellato, un errore certo, tre livelli di chiamate) la costruzione ha gli effetti di una chiamata, come prima. L'istanza resta della classe esatta.
- **D7. L'invariante** di una classe che eredita `Init` si controlla alla costruzione: l'unita' di `Init` conosce solo gli invarianti della classe che lo dichiara. E' `refuted` solo se la costruzione e' stata eseguita.
- **D8. Gli attributi scritti si raccolgono per nome, su qualunque oggetto** (`Effetti::attributi`, un punto fisso sulle chiamate, versione 8 dello stato). Il nome basta: non serve sapere quale oggetto, quindi un alias non inganna. Contano anche le `@x`, gli invarianti e i `post` ereditati che la chiamata esegue.
- **D9. Codice sconosciuto = tutti gli attributi** (`attrIgnoti`): un `any` chiamato, un accessore, una scrittura su un oggetto che puo' essere di una derivata (`p.x := v` su un parametro puo' eseguire un invariante). Resta la regola di prima.
- **D10. Il contenuto dei contenitori non si conserva**: resta l'attributo, non la lunghezza ne' le chiavi.
- **D11. La lettura di un attributo si ricorda** (`Ctx::letti`): con la versione 8 le catene attraversano le chiamate, e risalire ogni ramo di ogni fusione costava un tempo esponenziale.

## Rischi
- Un `proved` sbagliato e' il rischio vero. `enum_casuali.py` esegue programmi casuali con enum, `Init`, derivate, invarianti e alias, e confronta con l'interprete; riconosce `verify` guastati apposta. I casi che non genera (contenitori, `Clone`, `Sort`, generatori, `Done`, altri moduli) sono stati provati a mano.

## Non fatto
- I costruttori delle classi di un altro modulo e delle generiche, quelli con lo spread.
- In un metodo, la chiamata di una proc del modulo o di un altro metodo con il nome nudo (`q()`) o su `this`: non e' risolta nemmeno prima di questa change, quindi cambia ogni attributo.
- `C(1)` di una classe senza `Init`: nessun obbligo.
- Il corpo di un metodo o di una func che non sia `Init`: dopo la chiamata si sanno i `post` e gli attributi non scritti, non i valori di quelli scritti.
