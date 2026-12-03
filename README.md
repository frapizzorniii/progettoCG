# progettoCG

## Organizzazione

```
progettoCG\
├── OpenGLApp.sln                       
├── .gitignore
├── README.md
└── OpenGLApp\                          // codice, shader e immagini
    ├── Main.cpp                        // finestra, render loop, input, camera, map mode
    ├── player.h                        // dati e stati del personaggio
    ├── collisionsBlock.h               // ostacoli e controllo delle collisioni
    ├── texture.h                       // caricamento texture (con cache)
    ├── shader_s.h                      // classe Shader
    ├── shader.vs, shader.fs            // vertex e fragment shader
    ├── glad.c                          // loader delle funzioni OpenGL
    ├── stb_image.h, stb_image.cpp      // caricamento immagini
    ├── OpenGLApp.vcxproj
    ├── OpenGLApp.vcxproj.filters
    └── resources\
        └── textures\
            ├── sfondo_itTakesThree.png // mappa di gioco
            ├── player\                 // sprite del personaggio 
            └── arrows\                 // frecce della map mode
```

## Setup Iniziale

- **Mappa:** lo sfondo è disegnato come texture e visto con zoom 2x.
- **Movimento:** il personaggio si muove con le frecce e ha l'animazione di camminata per ogni direzione.
- **Collisioni:** gli ostacoli sono rettangoli definiti in `collisionsBlock.h`. Il controllo usa una hitbox sui piedi del personaggio, separata su X e su Y, così il personaggio scivola lungo i bordi invece di fermarsi del tutto.
- **Camera:** segue il personaggio e si ferma ai bordi della mappa, così non si vede mai fuori dallo sfondo. Anche il personaggio non può uscire dalla mappa.
- **Map mode:** il tasto `M` attiva e disattiva l'esplorazione libera della mappa. Compaiono quattro frecce ai bordi della finestra: tenendo premuto il tasto sinistro del mouse su una freccia la visuale scorre in quella direzione. Intanto il personaggio resta fermo.
- **Finestra ridimensionabile:** le coordinate del mouse sono convertite da finestra a framebuffer, quindi le frecce funzionano anche con il ridimensionamento della finestra o con lo scaling dello schermo.

### Comandi

| Tasto | Azione |
|---|---|
| Frecce | Muovi il personaggio |
| `M` | Attiva/disattiva la map mode |
| Tasto sinistro del mouse (in map mode) | Scorri la mappa tenendo premuto su una freccia |
| `Esc` | Chiudi |

## Gruppo

- **Fra:** sfondo, prima impostazione delle zone bloccate, classi degli item, movimento con le frecce.
- **Davide:** gestione delle collisioni.
- **Bea:** zoom della mappa, blocco del personaggio e della camera ai bordi, map mode per esplorare la mappa con il mouse.