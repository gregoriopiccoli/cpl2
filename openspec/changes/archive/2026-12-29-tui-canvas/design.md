# Decisioni

- **D1 Le linee ci sono anche se non erano chieste**: un diagramma di casi d'uso senza collegamenti non dice chi fa cosa. Sono forme anche loro, cosi' scegliere, aprire e cancellare e' la stessa cosa.
- **D2 `opened` parte al rilascio**: quando si preme su una forma scelta non si sa ancora se la si vuole aprire o trascinare. Il primo click sceglie e basta.
- **D3 Annullare con copie intere** delle forme, 200 al massimo: chi deriva una forma non deve scrivere niente. Si mette da parte la copia e restano vive le forme di prima, perche' una finestra di proprieta' o un trascinamento le ha in mano.
- **D4 La libreria non apre finestre di proprieta'**: emette `opened`, e il programma sa quali proprieta' ha la sua forma. `Checkpoint` rende annullabile la modifica.
- **D5 `connected` non aggiunge la linea**: decide il programma quale, o nessuna.
- **D6 Tre strati**: i contenitori, le linee, le altre forme. Un contenitore si prende solo dal bordo, se no coprirebbe quello che contiene.
- **D7 Linee con due angoli al massimo**, che possono passare sotto una forma. Un percorso che gira intorno e' un'altra change.
- **D8 Il file dell'editor e' un array di dict**, non le istanze: rinominare una classe non rende illeggibili i file.
