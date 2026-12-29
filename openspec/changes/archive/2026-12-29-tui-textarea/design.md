# Decisioni

- **D1 Il testo e' un array di righe**, non una stringa: un tasto costa quanto la sua riga, anche in un file di 200.000. `text` le unisce solo quando lo si legge, percio' `changed()` non passa il testo.
- **D2 Una modifica sola**, `tui_cambia`: mette delle righe al posto di quello che c'e' fra due punti. Scrivere, cancellare, incollare e sostituire passano di li', e annullare e' la stessa cosa al contrario.
- **D3 `modified` confronta versioni**, non e' un segno acceso dalle modifiche: annullando fino al testo salvato torna `false`. Una modifica non si unisce mai a quella prima di un salvataggio.
- **D4 `ctrl-u` annulla**, perche' `ctrl-z` sospende il programma (lo tratta il terminale). `ctrl-z` vale lo stesso, se mai arriva.
- **D5 `tab` passa al controllo dopo**, come negli altri; con `tabText` scrive. `shift-tab` esce sempre, cosi' dalla tastiera non si resta chiusi dentro.
- **D6 Gli appunti sono del programma.** Quelli del sistema non si raggiungono con `term`.
- **D7 La rotella scorre senza spostare il cursore**, che puo' restare fuori; il primo tasto riporta la vista su di lui.
- **D8 Tasti in attesa**: si salta il disegno, non la disposizione, perche' i programmi aggiornano i loro controlli in `Measure`. Si disegna comunque ogni 50 millisecondi.
- **D9 L'editor non perde testo**: tiene i fine riga del file, rifiuta quello che non e' UTF-8 o non e' un file normale, rilegge quello che ha scritto, chiede prima di sostituire un file cambiato sul disco.
