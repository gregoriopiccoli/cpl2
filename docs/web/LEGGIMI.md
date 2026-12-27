# Prova: SQL, HTML e la cucitura fra i due

Accompagna `architetture.cpl`, capitolo «Le cuciture». Tre strati veri: un database SQLite, un Dao, una pagina web e una API.
È un esperimento per discutere, non una libreria.

| file | che cos'è |
|---|---|
| `sqlite.cpl`, `sqlite.cpp` | SQLite come libreria nativa: `Query`, `Exec`, `Uses`, `Close` |
| `html.cpl` | HTML come albero: `El("p", {}, "testo")`, `Testo()`, `Trova("input")` |
| `http.cpl` | un server HTTP minimo sul modulo `socket` |
| `clienti.cpl` | Dao, maschera, elenco, API, e gli adattatori dei due lati |
| `prova.cpl` | la cucitura, senza rete |
| `server.cpl` | il programma |
| `prova_sqlite.cpl` | le prove di `sqlite` |

Dalla cartella principale:

```sh
docs/web/crea.sh                                                          # una volta: compila la libreria
./cpl2 -c --jit --path docs/cuciture docs/web/prova                       # ragione.lunghezza: 30 / 20;
./cpl2 -c --jit --path docs/cuciture docs/web/server 8080 clienti.db      # poi http://127.0.0.1:8080/
```

La maschera ammette 30 caratteri per la ragione sociale e la tabella 20: l'errore è lì apposta.

Il server serve una richiesta alla volta, ascolta solo su questa macchina e non ha accessi né protezioni: è per provare.
