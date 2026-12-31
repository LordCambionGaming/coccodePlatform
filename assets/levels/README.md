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

## Oggetti di scena JSON (porcile, prima migrazione)

Il porcile introduce l'array `objects`: ogni istanza ha un `id` stabile, un `type`, un `asset`, coordinate mondo `x/y`, profondita' `depth` e proprieta' opzionali. Il loader crea `LevelObjectData`; il renderer usa il tipo per disegnare l'istanza. Per spostare o rimuovere un elemento si modifica il JSON.

Proprieta' comuni:
- `id`, `type`, `asset`: identificazione, renderer e risorsa.
- `x`, `y`: posizione nel mondo; per gli oggetti `art`, `y` e' il punto d'appoggio.
- `width`, `height`, `scale`, `rotation`, `flipX`: dimensioni e trasformazione.
- `depth`, `visible`: ordinamento e visibilita'.
- `animation`, `direction`, `behavior`, `range`, `phase`: configurazione delle entita' animate.
- `interaction`, `interactionX`, `interactionY`: identificatore e coordinate del punto d'interazione; gli hotspot possono essere oggetti `interaction` senza asset.

Tipi attualmente renderizzati:
- `art`: sprite dal catalogo `assets/art`.
- `image`: immagine con dimensioni esplicite.
- `animal`: entita' animata tramite il sistema degli attori.
- `fence`: segmento di staccionata.
- `tile-strip`: fascia ripetuta di tile.
- `platform`: piattaforma visiva e superficie fisica; il loader ricava la geometria di collisione dalla sua posizione e dimensione.
- `parallax-layer`, `bird`, `rect`: sfondi ripetuti, elementi ambientali animati e rettangoli colorati.

La migrazione del porcile e' ancora in corso: cielo, parallasse, nuvole, uccelli, argine, alberi distanti, decorazioni principali, piattaforme, animali e hotspot sono nel catalogo JSON. Il terreno a tile e gli elementi dell'enigma/UI restano ancora parzialmente generati da codice e devono essere trasferiti prima di dichiarare il livello interamente configurabile.
