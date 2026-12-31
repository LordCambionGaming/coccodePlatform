# Definizioni dei livelli

I livelli platform vengono descritti da file JSON in questa cartella. Il motore C++ carica i dati geometrici e il catalogo comune di oggetti tramite `LevelData` e `LevelObjectData`.

## Dati del livello

- `formatVersion`, `id`: versione e identificatore stabile.
- `width`, `height`, `tileMeters`: dimensioni della griglia o del viewport per scene composte da soli oggetti.
- `objects`: include gli anchor `player_spawn` e `checkpoint`, oltre agli oggetti premio come l'uovo.
- `layers`: griglie numeriche `background`, `decor`, `scene`, `front`, `terrain` e `collision`.
- `ground`: profilo del terreno nei livelli che usano una superficie procedurale.
- `terrainStyle`: materiali, colori, dimensione tile e parametri visivi del terreno.
- `objects`: istanze di scena, interazioni, oggetti fisici e ambientali.

Nel recinto, `stateIndex` e' obbligatorio per paletti e animali e stabilisce il loro ordine logico nel puzzle; riordinare gli oggetti nel file non cambia i riferimenti usati dall'enigma. Gli indici aggiuntivi possono essere usati per nuovi elementi senza alterare quelli gia' referenziati.

Le celle dei layer sono memorizzate in ordine riga-per-riga, dall'alto verso il basso. `-1` indica una cella vuota.

## Catalogo comune degli oggetti

Ogni elemento dell'array `objects` possiede un `id` stabile e un `type`. Le proprieta' comuni comprendono:

- `asset`, `selectedAsset`, `x`, `y`, `offsetX`, `offsetY`, `selectedOffsetY`: risorse, posizione e offset di rendering configurabili.
- `width`, `height`, `scale`, `rotation`, `flipX`, `opacity`, `shadowSize`, `stateIndex`: dimensioni e trasformazioni.
- `depth`, `visible`, `scope`: ordine di disegno, visibilita' e scena di appartenenza.
- `animation`, `behavior`, `speed`, `range`, `phase`, `direction`: comportamento e animazione.
- `interaction`, `interactionX`, `interactionY`, `label`, `dialogueTitle`, `dialogueLine1`, `dialogueLine2`, `dialogueAltLine1`, `dialogueAltLine2`, `dialogueFoundLine1`, `dialogueFoundLine2`, `dialogueKeyLine2`, `dialogueOpenLine1`, `dialogueOpenLine2`, `dialogueNightLine1`, `dialogueNightAltLine1`, `dialogueHumanLine1`, `dialogueHumanLine2`, `promptLabel`, `dialogueFoundLine1`, `dialogueFoundLine2`, `dialogueAltLine1`, `dialogueAltLine2`, `solvedAnimation`, `clueLine1`, `clueLine2`: hotspot, dialoghi e indizi configurabili.
- `condition`: condizione di visualizzazione, ad esempio un premio non ancora raccolto.
- Gli elementi UI usano `scope` separati (`world_ui`, `puzzle_ui`); pulsanti, pannelli, testi, messaggi, coordinate e dimensioni sono istanze JSON come gli oggetti del mondo.
- `repeatX`, `spacing`, `requiredHints`, `interactionRange`, `interactionVerticalRange`, `targetX`, `targetY`, `rangeY`, `speedY`, `frameSize`, `frameHeight`, `frameCount`, `frameRate`, `feetOffset`, `thickness`, `promptHeight`, `exitOffsetX`, `exitWidth`, `exitY`, `exitNightY`, `patrolX`, `patrolY`, `pauseDuration`, `pauseInitial`, `barkRange`, `barkReleaseRange`, `followStartRange`, `followStopRange`, `stopDistance`, `directionDeadzone`, `dialogueExitLine`: istanze ripetute e visibilita' progressiva dei suggerimenti.

I tipi gia' supportati comprendono sprite e immagini (`pix`, `art`, `fx`, `image`), personaggi (`animal`), elementi ambientali (`bird`, `parallax-layer`, `parallax-fx`, `gradient`, `rect`), geometrie (`platform`, `collision-box`, `bridge`, `bridge-support`, `fence`, `tile-strip`, `tile-grid`, `post`, `viewport`), interazioni (`hotspot`, `interaction`, `anchor`, `pickup`, `npc`, `gate`, `match-slot`, `match-start`, `match-solution`, `exit`, `cloud`, `path-point`, `waypoint`, `camera`, `sky`, `parallax-image`, `cutscene-actor`, `fog-gradient`, `fog-layer`, `starfield`, `effect`) e interfaccia (`ui-button`, `ui-panel`, `ui-text`, `ui-message`, `ui-prompt`, `ui-sprite`, `ui-icon`, `ui-line`, `dialogue`) e oggetti interni (`repeat-pix`, `line`).

`LevelData::loadById("mulino")` risolve `assets/levels/mulino.json`; lo stesso loader carica livelli a griglia, a profilo terreno e scene composte da soli oggetti. Il loader passa ogni definizione a `LevelObjectFactory`, che crea un'istanza runtime `LevelObject` tipizzata; le istanze conservano i dati JSON e aggiungono stato runtime (attivazione, tempo e frame). Il loader comune valida gli oggetti e li rende disponibili sia a `PlatformLevelScene` sia a `PorcileScene`. Il JSON definisce istanze e parametri; il C++ mantiene i sistemi che le disegnano, simulano o fanno interagire.

## Stato della migrazione

- `mulino.json`: griglie, terreno, props principali, animali, hotspot, pickup, cancello, ponte, oggetti e luci dell'interno casa, prompt, toast, HUD e interfaccia dell'enigma; anche posizioni del tabellone, uovo, segmenti, disposizione iniziale e le due combinazioni valide dei fiammiferi sono definite in JSON.
- `porcile.json`: terreno, piattaforme, props, animali, hotspot, ambiente, parallasse, dialoghi, indizi, pulsanti e pannelli del puzzle sono stati trasferiti nel catalogo.
- `hub.json`: spawn, limiti, collisioni, cancelletto, props statici, NPC, animali mobili, prato, percorso, nuvole, uccelli, cielo, parallasse, sequenza del ladro, punti della cutscene, nebbia, dialoghi, HUD e pannelli sono nel catalogo; restano da migrare gli ultimi dettagli di rendering e le condizioni di gameplay.
- Il loader controlla anche gli ID duplicati e accetta oggetti di configurazione non spaziali (dialoghi, camera, cielo, nebbia ed effetti). La migrazione non va considerata completa finche' ogni elemento presente nelle scene non e' rappresentato dai dati JSON e ogni scena non e' stata verificata a runtime.

## Regola architetturale

Il JSON deve poter aggiungere, spostare, ridimensionare, nascondere, sostituire o rimuovere un'istanza senza modificare il sorgente. Il C++ deve implementare i tipi di oggetto e i comportamenti riutilizzabili, non contenere coordinate specifiche dei singoli livelli.
