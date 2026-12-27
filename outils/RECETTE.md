# Recette : un TikTok narré en 3D par jour

Compte : TikTok "Mon Village officiel" (Windsor.ai, connecteur tiktok_organic).
Une histoire NOUVELLE et indépendante chaque jour, en français, 1 min 10 minimum (viser 72-80 s).

## Contenu
- Fiction originale, ou faits réels bien établis (histoire ancienne, science, nature) vérifiés par recherche web sur 2 sources.
- Pas d'actualité, de politique, de religion, de santé, de personne réelle vivante, de violence crue, ni d'oeuvre ou personnage protégé.
- Lire JOURNAL.md et ne jamais répéter un sujet.

## Fabrication (exemple complet = épisode 1 dans ce dossier)
1. Copier outils/ dans un dossier de travail hors du dépôt. `pip install --break-system-packages piper-tts`.
2. Voix : https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-fr_FR-tom-medium.tar.bz2 (~67 Mo, téléchargement approuvé par Oualid), à extraire dans /tmp/voice_dl/.
3. voice.py : remplacer la liste L (scène, phrase, pause). Il écrit voice.npy et shots.json.
4. r2.c : réutiliser les fonctions (boxR, person, chain, clouds, sky) et écrire de NOUVEAUX décors/scènes adaptés à l'histoire. `gcc -O3 -march=native -ffast-math -o r2 r2.c -lm`
5. post2.py : adapter KEY (mots en jaune). audio2.py : adapter MOOD et les bruitages (numéros de scènes).
6. `python3 go2.py stills` et regarder les images ; `python3 audio2.py` ; `python3 go2.py all`.

## Contrôles avant publication
Durée >= 70 s, taille < 100 Mo, images vérifiées (décors, sous-titres lisibles). En cas de doute ou d'échec : NE PAS publier, expliquer pourquoi.

## Publication
1. Déposer la vidéo dans episodes/AAAA-MM-JJ.mp4, ajouter une ligne à JOURNAL.md, commit et push sur main.
2. Vérifier que https://raw.githubusercontent.com/tawakulprojet-hash/ville-volante/main/episodes/AAAA-MM-JJ.mp4 répond 200.
3. Une seule publication par jour (vérifier JOURNAL.md), avec is_ai_generated=true, légende courte et 3 hashtags.
   Ne jamais relancer une publication dont le résultat est incertain.
