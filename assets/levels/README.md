# Definizioni dei livelli

I livelli platform vengono descritti da file JSON in questa cartella. Il primo file migrato e' `mulino.json`.

## Formato

- `formatVersion`: versione dello schema.
- `id`: identificatore stabile del livello.
- `width`, `height`: dimensioni della griglia in tile.
- `tileMeters`: dimensione di un tile in metri Box2D.
- `spawn`, `checkpoint`, `egg`: coordinate di gameplay.
- `layers`: sei griglie numeriche, ciascuna lunga `width * height`.

I layer sono `background`, `decor`, `scene`, `front`, `terrain` e `collision`. Le celle sono memorizzate in ordine riga-per-riga, dall'alto verso il basso. `-1` indica una cella vuota. I codici di tile e collisione mantengono la semantica del precedente editor.

## Responsabilita'

Il JSON contiene geometria e dati posizionali. La logica di movimento, Box2D, interazioni, enigmi e animazioni resta in C++. In questo modo la conversione dei dati non cambia le regole del gameplay.

Il loader attuale valida dimensioni e lunghezza dei layer. Non e' ancora una migrazione completa di tutte le scene: il porcile e le sue interazioni specifiche verranno portati nella stessa architettura in uno step successivo.

## Porcile

Il livello porcile usa `porcile.json` per lunghezza, punto di ingresso, profilo del terreno, piattaforme e punti di interazione. Movimento, animazioni, personaggi, dialoghi e regole dell'enigma del recinto restano nella scena C++.
