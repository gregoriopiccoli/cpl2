# Disegno

Come si usa:

    import sqlite
    class Cliente
      var str! codice := ""
      var str ragione
      var float sconto
    end
    var sqlite.DB! db := sqlite.DB("clienti.db")
    var sqlite.Connection! c := db.Connect()
    for each Cliente! k in c.Query[Cliente]("select codice, ragione, sconto from clienti where sconto > ?", 4.0).Rows()
      ? k.codice, " ", k.ragione
    end

- **D1. Provato.** Un prototipo con le tre classi gira con il linguaggio di oggi. Un milione di righe da tre colonne: 2,0 s e 22 MB senza opzioni, 3,0 s con `-c`; il modulo di prima 4,6 s e 952 MB.
- **D2. Il tipo si scrive.** `Query[T]` e' un metodo generico: `T` non si deduce dagli argomenti, quindi `c.Query(sql)` e' `cannot infer T ...: give its type arguments`.
- **D3. Ogni riga e' un oggetto nuovo.** Resta buona quando si passa alla successiva e si puo' tenere in un array. `T()` si chiama senza argomenti: una classe il cui `Init` ne vuole non va bene, e il manuale lo dice.
- **D4. Nomi.** La colonna `x` va nell'attributo `x` (o in `set_x`) con `StoreAttr`; se i nomi sono diversi si scrive `select RAG_SOC as ragione`. Maiuscole e minuscole contano. Un attributo senza colonna
  tiene il suo valore iniziale: una classe puo' avere altro. Una colonna senza attributo e' un errore di `Query`, che confronta i nomi della frase preparata con un'istanza di `T` (`AttrType`), prima di leggere.
- **D5. Tipi.** Un valore che sta gia' nel tipo dell'attributo resta com'e'. SQLite non ha `bool` ne' date: un intero in un `bool` e' `<> 0`; un testo in un `date`, `datetime` o `clocktime` si legge nella forma che
  `Str` scrive, la stessa con cui i parametri si legano. Tutto il resto lo decide `StoreAttr`: `NULL` in un `T!`, o un testo in un `float`, e' un errore. I tipi si guardano una volta sola, non a ogni riga.
  Un blob e' un errore che nomina la colonna.
- **D6. `for each`.** Un'istanza non e' una collezione: `Rows()` e' un generatore. Va avanti da dove il `ResultSet` e' arrivato, quindi si puo' mescolare con `Next()`.
- **D7. Chiusura.** La frase si chiude da sola letta l'ultima riga: `Next` va subito alla riga dopo. Senza, `Query(...).Next()` per un valore solo lasciava la frase aperta, e un'altra connessione trovava
  `database is locked` (l'ha mostrato una prova). Un errore trovato andando avanti lo dice la chiamata dopo. Lasciata a meta' si chiude con `Close()`, o quando l'oggetto e' rilasciato (`Done`): 30.000 frasi abbandonate restano in 22 MB. Una frase aperta puo' bloccare
  una scrittura (`database is locked`), quindi il manuale consiglia `Close()` in un `finally` a chi esce prima.
- **D8. Chiudere la connessione** chiude anche i suoi `ResultSet`: `Next` dopo e' un errore, `Eof` anche, non "finito". Un `ResultSet` tiene viva la sua connessione.
- **D9. `DB`** tiene solo una descrizione: `file` (`":memory:"` se manca), `readonly`, `timeout` in millisecondi, `foreign_keys` (acceso, a differenza di SQLite). Ogni `Connect()` apre una connessione nuova; con `":memory:"`
  quindi un database vuoto diverso. Un file che manca si crea, tranne con `readonly`.
- **D10. Il C++.** Le func native sono `local`; a cpl2 va un numero, mai un puntatore. Per riga ci sono molte chiamate piccole (genere e valore per colonna): il prototipo basta, si misura prima di unirle.
  Con `sqlite3.h` ora disponibile le dichiarazioni scritte a mano si tolgono.
- **D11. `make`.** Se `sqlite3.h` non c'e', `make` stampa una nota e riesce lo stesso: cpl2 non deve dipendere da SQLite. `import sqlite` allora e' `native library not found: .../lib/sqlite.so`.
  `.so` e file generati non vanno in git.
- **D12. `verify`.** Nel corpo del `for each` la riga ha il tipo dichiarato, quindi `k.codice` e' controllato. Le chiamate alla libreria no: `verify` non segue le classi generiche di altri moduli, e `for each` resta `not proved`. Nemmeno le
  colonne di una frase: si conoscono solo aprendo il database.
- **D13. Dove si vede un errore.** Un valore che non va bene e' segnalato con la riga di `sqlite.cpl`, non del programma: in cpl2 non c'e' la traccia delle chiamate. Il messaggio nomina quindi sempre la colonna e la frase.

## Rispetto alla proposta in `architetture.cpl` (2026-12-27)

La' il ResultSet era un generatore di record con una `Da(riga)` scritta a mano. I tre problemi rimasti si chiudono: a) la frase aperta: `Close()` e `Done`; b) la colonna che manca: alla `Query`; c) i nomi ripetuti: `StoreAttr`.

## Deciso dal proprietario del progetto (2026-12-29)

Le tre proposte qui sotto sono state accettate. Il `for each` direttamente su un'istanza sara' una change a parte.

1. **Colonna senza attributo**: errore (proposto) o ignorata? L'errore trova i nomi sbagliati, ma `select *` si ferma quando alla tabella si aggiunge una colonna.
2. **Gli esempi**: spostarli tutti sulla libreria e togliere `docs/web/sqlite.*` (proposto), o lasciarli come sono?
3. **Le chiavi esterne** accese per tutti (proposto), o come le lascia SQLite?

Fuori: transazioni come oggetto (`Exec("begin")` funziona), frasi preparate da riusare, blob, altri database, generare le classi dalle tabelle, un nome di tabella o colonna come parametro.
