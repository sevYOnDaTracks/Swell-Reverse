# SWELL — Reverse Reverb (VST3 / AU)  ·  v2.2

*by @sevyondatracks*

Effet de reverb inversée : la reverb **monte avant** le son et se termine **pile sur le transient**
(snare, vocal, perc…), sans avoir à bouncer/inverser/recaler à la main dans FL Studio.

<p align="center">
  <img src="docs/images/interface.png" alt="Interface de SWELL" width="600">
</p>

| Settings | Aide intégrée |
|---|---|
| <img src="docs/images/settings.png" alt="Settings" width="400"> | <img src="docs/images/aide.png" alt="Aide" width="400"> |

## Comment ça marche

Le plugin convolue le signal avec une réponse impulsionnelle de reverb **inversée dans le temps**.
Il déclare sa latence à FL Studio (= durée de la montée), et FL la compense automatiquement :
la montée arrive donc *avant* la note, en temps réel, sur n'importe quelle piste.

## Caractère (barre du haut)

| Caractère | Son |
|---|---|
| **ROOM** | Petite pièce : montée serrée, réflexions précoces qui "flamment" sur le coup (snare, perc) |
| **HALL** | Grande salle dense et profonde (par défaut) |
| **PLATE** | Plaque brillante et soyeuse, très diffuse (voix, snare) |
| **CLOUD** | Nappe énorme et floue qui inspire juste avant le transient (pads, ghosts) |
| **CLASSIC** | Le son d'origine v2 (bruit filtré). Les projets et presets v2 s'ouvrent en CLASSIC |

Les caractères ROOM → CLOUD utilisent un vrai moteur de salle (FDN 16 lignes + diffusion) :
les aigus meurent plus vite que les basses, la stéréo est décorrélée et les retards
sont légèrement modulés (pas de résonance métallique).

## Réglages

| Bouton | Rôle |
|---|---|
| **Length** | Durée de la montée. SYNC coupé : en secondes (0,1 → 4 s). SYNC allumé : le même bouton choisit une valeur de note calée sur le tempo (1/16 → 2 mesures, 1/2 par défaut) |
| **SHAPE** | 0 % = montée longue et progressive, 100 % = montée tardive qui "aspire" d'un coup |
| **TONE** | Sombre ↔ brillant |
| **LOW CUT** | Coupe le bas de la reverb (garde les basses propres) |
| **WIDTH** | Mono ↔ stéréo large |
| **DUCK** | La reverb s'efface pendant que le son joue et ne fleurit que dans les silences (la montée avant le transient n'est jamais atténuée). Temps réel seulement |
| **Mix** | 0 % = dry, 50 % = dry + reverb à fond, 100 % = reverb seule |
| **OUTPUT** | Volume de sortie |

## More : Gap, gate, low cut, output

Le bouton **More** (en bas à gauche) remplace la rangée de boutons par :
**Low cut**, **Gap** (silence avant le transient, 0–500 ms), **Gate** (Off, 1/4 … 1/32, hache la montée
en rythme), **Depth** et **Smooth** (intensité et douceur du gate), **Output**.
Quand le gate est actif, le bouton l'indique même fermé (« More · gate on »).

## Mode Render → Playlist

1. **CAPTURE** : arme la capture, lance la lecture dans FL ; la capture démarre au premier son
   et s'arrête quand tu stoppes la lecture (ou re-clic sur STOP).
   **ou** glisse un sample (WAV, AIFF, MP3, FLAC…) sur le plugin / bouton **LOAD**.
2. Swell détecte le transient et calcule le clip de reverse reverb (avec tes réglages, gate compris).
3. **Glisse la tuile orange dans la playlist** de FL : la fin du clip = le transient.
   Place le clip juste avant ton son (en mode Sync, sa durée tombe pile sur la grille).

**PLAY** pré-écoute le clip ; avec **+ ORIGINAL SOUND**, tu entends la montée suivie du son.

Le clip se **met à jour tout seul** quand tu tournes un bouton (gate, length, tone…) :
règle à l'oreille, puis glisse la tuile quand le son te plaît.

Les clips sont aussi enregistrés dans *Musique/Swell Reverse* (bouton **FOLDER**).

## Presets

Menu en haut à droite : presets d'usine (Vocal Swell, Snare Suck, Afro Perc Wou, Stutter 1/16…)
et **SAVE** pour tes propres presets, rangés dans *Musique/Swell Reverse/Presets*.

## Interface (v2.2, épurée)

- En haut : salles (Room, Hall, Plate, Cloud, Classic) et **Sync**.
- Au centre : le clip. Glisse un sample dessus (ou clique pour en charger un).
- Trois actions : **Capture**, **Preview**, **Drag to playlist**.
- Six boutons : Length, Shape, Tone, Width, Duck, Mix (et **More** pour le reste).
- Menu **•••** : sauvegarder un preset, dossiers, aide, réglages (couleur, taille, infobulles).
- Double-clic sur un bouton = valeur par défaut · Cmd + glisser = réglage fin.
- Le bypass passe par celui de ton DAW (la latence reste la même).

## Installer sur Mac

### Option A — compilation automatique sur GitHub (sans rien installer)
1. Crée un dépôt GitHub (privé si tu veux) et pousse ce dossier dedans.
2. Onglet **Actions** → le workflow *Build macOS* se lance tout seul (~10 min).
3. Télécharge l'artifact **SwellReverse-mac** : il contient
   - `SwellReverse-2.0.0.pkg` : installateur (double-clic ; plugin non signé Apple, donc
     clic droit → Ouvrir la première fois), installe pour tous les utilisateurs ;
   - `SwellReverse-2.0.0-mac.zip` : installation manuelle avec `bash install_mac.sh`.
   N'utilise qu'une des deux méthodes pour éviter d'avoir le plugin en double.

### Option B — compiler sur ton Mac
```bash
xcode-select --install      # une seule fois
brew install cmake          # une seule fois
bash scripts/build_mac.sh   # compile + installe
```

### Dans FL Studio
*Options → Manage plugins → Find installed plugins*, puis cherche **Swell Reverse** (fabricant *Swell-audio*).

## Conseils d'utilisation
- **Sur une piste** (vocal, snare, perc) : MIX à 50 %.
- **Sur un send/bus** : MIX à 100 %, et dose avec le niveau d'envoi.
- Si tu changes la durée (ou le tempo en mode SYNC), la latence change : FL peut demander
  de relancer la lecture pour se recaler.
- Pour automatiser l'effet sur un seul mot ou un seul coup : mets-le sur un send et automatise l'envoi.

## Notes
- Formats : VST3 + AU, binaire universel (Apple Silicon + Intel), macOS 10.13+.
- Basé sur JUCE 8 (licence AGPLv3 ou commerciale) : libre pour ton usage perso ;
  pour vendre/distribuer le plugin, il faudra une licence JUCE adaptée.
- `Tests/RenderTest.cpp` : banc de test hors-ligne qui vérifie que la montée culmine sur le transient.

## Historique
- **2.2** : nouveau moteur de reverb (Room, Hall, Plate, Cloud + Classic), réglage Duck,
  coupe-bas 24 dB/oct, 5 nouveaux presets d'usine, interface épurée.
- **2.0** : pré-écoute, settings (couleur, taille, infobulles), aide intégrée, bypass, vumètre,
  presets < >, fenêtre redimensionnable, installateur .pkg.
- **1.2** : re-rendu automatique du clip quand un réglage change.
- **1.1** : mode Render → Playlist, gate rythmique, presets, logo.
- **1.0** : reverse reverb temps réel.
