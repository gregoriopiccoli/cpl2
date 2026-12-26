## ADDED Requirements

### Requirement: Metodi tradotti con dei post da mantenere
Una chiamata da un corpo tradotto a un metodo che deve mantenere dei `post` della base SHALL passare dall'interprete, che li controlla. Il segno `POSTS` SHALL NOT contare nell'impronta di una libreria: quelle gia' costruite restano valide.

#### Scenario: classe native auto
- **WHEN** una classe `native auto` ridefinisce un metodo senza rispettare il `post` della base
- **THEN** l'errore e' lo stesso che senza la libreria
