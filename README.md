# Kuzko Fake Tune (VST3)

Rend plus naturelle une voix déjà passée dans un autotune. Il ne refait pas l'autotune.

## Comment ça marche
La voix passe dans un retard de 8 ms qui varie très lentement. Quand le retard varie, la hauteur bouge très légèrement
(quelques cents, comme le « wow » d'un magnétophone). Pas de détection de note, donc pas d'effet robot.
Latence : 8 ms, annoncés à la DAW. Tous les réglages sont lissés : pas de clics.

## Les contrôles
| Contrôle | Ce qu'il fait vraiment |
|---|---|
| Natural | Dose générale : multiplie les trois effets suivants (0 % = aucun effet) |
| Pitch Humanize | Dérives lentes et irrégulières de hauteur, jusqu'à ~20 cents |
| Timing Humanize | Petites irrégularités de timing, jusqu'à ~2,5 ms |
| Vibrato Recovery | Ajoute un vibrato léger (~5,4 Hz, jusqu'à ~35 cents), seulement sur les notes tenues |
| Mix | Mélange traité / original (100 % = traité) |
| Bypass | Coupe l'effet, signal aligné, sans clic |
| Écoute A/B | Bascule entre signal traité et signal original, alignés |

Réglages par défaut : Natural 42 %, Pitch 60 %, Timing 50 %, Vibrato 50 %, Mix 68 % (effet subtil).

## Limites (version 1)
- Il ne retrouve pas le vibrato ni les micro-variations effacés par l'autotune : il en ajoute de nouveaux, discrets.
- Timing Humanize ne lisse pas les « marches » de l'autotune. Pour cela il faudrait suivre la hauteur de la voix (prévu en version 2).
- Pensé pour une voix seule par instance.

## Compiler (GitHub Actions)
1. Crée un dépôt GitHub, envoie-y tous ces fichiers (y compris `.github/workflows/build.yml`).
2. Onglet Actions : attends la coche verte, puis télécharge l'artefact `Kuzko-Fake-Tune-VST3`.
3. Copie le dossier `Kuzko Fake Tune.vst3` dans `C:\Program Files\Common Files\VST3`, puis relance le scan de ta DAW.
