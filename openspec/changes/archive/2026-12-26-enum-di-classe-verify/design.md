# Design
- **D1. Il nome e' `C:e`** in `enumModulo` e nel genere (`#e:C:e`, `#e:q.C:e`): i due punti non stanno in un nome, quindi non si confonde con un enum del modulo, e la qualifica fra moduli resta quella delle classi. `C` e' la classe che lo dichiara: un enum ereditato e' lo stesso oggetto, quindi lo stesso tipo.
- **D2. Nei metodi e con il punto si guarda la tabella dei membri** (`enumDiClasse`): un enum e' costante e una derivata non lo puo' ridichiarare, quindi vale anche su un'istanza di classe non esatta.
- **D3. Nei tipi scritti nel corpo della classe si guarda la posizione** (`enumQui`): l'interprete li valuta mentre la classe si costruisce, quando vede solo gli enum gia' dichiarati li' (non gli ereditati), e poi i nomi del modulo.
- **D4. Le classi generiche restano fuori**: ogni istanziazione ha il suo enum. Il tipo e' sconosciuto, anche se il modulo ha un enum con lo stesso nome.
- **D5. I messaggi dell'interprete** nominano solo l'enum (`type sesso has no default value`); le righe di `verify` usano `C.e`, che distingue due enum omonimi.
- **Non fatto:** quale valore di un enum contiene una variabile (nemmeno per gli enum del modulo).
