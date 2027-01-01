# Prova: SQL, HTML e la cucitura fra i due

Accompagna `architetture.cpl`, capitolo «Le cuciture». Tre strati veri: un database SQLite, un Dao, una pagina web e una API.
È un esperimento per discutere, non una libreria.

| file | che cos'è |
|---|---|
| `html.cpl` | HTML come albero: `El("p", {}, "testo")`, `Testo()`, `Trova("input")` |
| `http.cpl` | un server HTTP minimo sul modulo `socket` |
| `clienti.cpl` | Dao, maschera, elenco, API, e gli adattatori dei due lati |
| `prova.cpl` | la cucitura, senza rete |
| `server.cpl` | il programma |
| `manuali.cpl` | i documenti di `docs/` nel browser (sotto); `manuali.css` e `manuali.js` sono la sua pagina |
| `prova_sqlite.cpl` | un giro della libreria `sqlite` (`docs/sqlite in cpl2.md`) |

Dalla cartella principale:

```sh
./cpl2 -c --jit --path docs/cuciture docs/web/prova                       # ragione.lunghezza: 30 / 20;
./cpl2 -c --jit --path docs/cuciture docs/web/server 8080 clienti.db      # poi http://127.0.0.1:8080/
```

La maschera ammette 30 caratteri per la ragione sociale e la tabella 20: l'errore è lì apposta.

Il server serve una richiesta alla volta, ascolta solo su questa macchina e non ha accessi né protezioni: è per provare.

## I manuali nel browser

```sh
./cpl2 --jit docs/web/manuali                       # poi http://127.0.0.1:8080/
./cpl2 --jit docs/web/manuali 8090 /altra/cartella  # un'altra porta, altri documenti
```

A sinistra c'è l'albero dei file con le sottocartelle, a destra quello scelto. Si ferma con Ctrl-C.

- Un `.md` arriva come pagina HTML: la prima riga carica [Markdeep](https://casual-effects.com/markdeep/), il resto è il documento. Si usa la copia
  in questa cartella, `markdeep.min.js` (versione 1.20, di Morgan McGuire, licenza BSD), quindi non serve la rete. Senza quel file la si prende dal sito.
- I sorgenti (`.cpl`, `.arch`, `.cpp`...) si vedono come testo. I file compilati e quelli nascosti nell'albero non ci sono.
- Il documento scelto sta nell'indirizzo (`#tui in cpl2.md`): si può ricaricare, o tenere fra i segnalibri.
- I file si leggono a ogni richiesta: dopo una modifica basta ricaricare.
- Markdeep non legge proprio tutto quello che legge GitHub. `perMarkdeep` sistema al volo le differenze trovate in questi manuali (due blocchi di codice attaccati,
  `](<nome con spazi.md>)`, i collegamenti a un titolo); i file non cambiano.
- Com'è fatto lo dice `manuali.arch`, e si controlla sul codice: `./cpl2 -c --jit docs/architettura/verifica docs/web/manuali.arch docs/web`.
- Ogni richiesta ha il suo thread. Si risponde solo a questa macchina, e solo con i file della cartella: né `..`, né collegamenti simbolici.
