# Decisioni

- **D1 Il tipo, non il valore.** Dopo `nome.text := "a"` non si sa che vale `"a"`: chi altro puo' scriverlo sta in un altro modulo. A ogni versione dello stato l'attributo vale un valore qualunque del suo tipo, lo stesso finche' la versione non cambia (`Ctx::lettiEsterni`): `if c.n <> nil` serve a quello che segue.
- **D2 Un `T!` con un valore iniziale non e' nil per ipotesi**, come per gli attributi del modulo: `proved assuming attributes`. Senza valore iniziale puo' essere nil.
- **D3 Una lettura non ha effetti, una scrittura ha quelli di prima** (codice sconosciuto): si aggiunge solo l'obbligo sul tipo.
- **D4 Un valore letto e' sempre approssimato**: non produce mai un `refuted` da solo.
- **D5 Il tipo si valuta nel modulo che lo scrive** (`MembroClasse::mod`) e si porta in quello corrente (`portaTipo`). Generici e `with` di un altro modulo restano sconosciuti.
- **D6 Attributi di tipo unione**: gli assiomi sull'etichetta stanno sul valore di base (`baseAttr`), mai su quello letto, che puo' venire da una scrittura controllata solo sul suo cammino.
