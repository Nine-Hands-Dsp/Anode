# Changelog Anode

## 2.5.1 (25 déc. 2026)
- Une taille de fenêtre changée à la main (menu Plugin Size ou coin tiré à la souris) vaut tant que la session est ouverte, même si la fenêtre est fermée puis rouverte. Elle n'est plus enregistrée : à la réouverture du projet, la fenêtre est à la taille par défaut.

## 2.5.0 (25 déc. 2026)
- La fenêtre s'ouvre tout de suite à la bonne taille : la taille par défaut choisie, jamais une autre avant.
- Une taille changée dans une fenêtre (menu Plugin Size ou coin tiré à la souris) est gardée, à la taille exacte, et enregistrée avec le projet.
- Default Size : une taille par défaut pour ce plugin (This Plugin) ou pour tous les plugins NINE HANDS | DSP (All My Plugins). Le dernier choix gagne : il s'applique à toutes les fenêtres, dans tous les projets.
- Un preset rappelé ou une annulation ne change jamais la taille d'une fenêtre.

## 2.4.0 (25 déc. 2026)
- Presets dans un dossier : Load User Preset, Save User Preset et Preset Folder (clic sur la barre de presets ou clic droit) enregistrent et chargent autant de presets que voulu dans le dossier choisi, sous-dossiers compris. Un dossier par pédale, ou un seul pour toutes les pédales.
- Les anciens presets User 1 à 9 sont repris automatiquement dans ce dossier.
- Barre de presets : les flèches ◀ ▶ restent toujours affichées, même pendant un réglage, et parcourent les presets d'usine puis ceux du dossier.
- Le menu des presets s'ouvre centré sur la barre.
- L'écran des presets n'est plus jamais vide : le nom du preset reste affiché, suivi de « * » dès qu'un réglage a changé.
- Taille par défaut de la fenêtre : elle est gardée dans tous les cas (projet rouvert, chaîne ou preset rappelé), et les fenêtres déjà ouvertes la suivent.
- Deux presets d'usine portent un nouveau nom : « 7-String Tight » et « SE 6L6 Small Combo Breakup ».
- Menus communs avec une majuscule à chaque mot.

## 2.3.1 (20 déc. 2026)
- Nom de fabricant « Nine Hands DSP » au lieu de « NINE HANDS | DSP » : REAPER range désormais le plugin dans le dossier « Nine Hands DSP » (il coupait l'ancien nom au « | » et affichait « NINE HANDS »). Les projets existants retrouvent le plugin normalement.

## 2.3.0 (18 déc. 2026)
- Fusion des versions GitHub 2.2.0 et NAS 2.0.8.
- Repris du NAS (2.0.6 à 2.0.8) : lampes nettes pendant le redimensionnement, barre de presets / ligne d'état à la taille de référence, traits des potards et du sélecteur TUBE raccourcis, menus du tronc commun, Glow.
- Repris de GitHub (menu final) : footswitch Power en MIDI à verrouillage fixe (127 = on / 0 = off), plus d'option momentary ; un Program Change ne recharge plus de preset d'usine.
- Version 2.3.0 : au-dessus des deux branches (GitHub 2.2.0 et NAS 2.0.8).

## 2.0.8 (7 déc. 2026)
- Cause : pendant le redimensionnement, les calques des lampes (lampes chaudes, halo, plaques rouges) étaient dessinés depuis leur cache de l'ancienne taille, à l'ancienne position. Ils sont maintenant dessinés depuis les images d'origine dans la zone de la taille actuelle tant que les caches ne sont pas refaits (quelques images après le dernier mouvement). Vérifié en dessinant la fenêtre juste après chaque changement de taille.

## 2.0.7 (7 déc. 2026)
- Trait du sélecteur TUBE raccourci : il reste sur le chapeau du bouton, comme celui des potards.
- Menu clic droit au tronc commun NINE HANDS | DSP : en-tête « Anode | Tube power amp v2.0.7 », presets, Output level, MIDI (Learn de chaque commande, Cancel, Clear all, Power en MIDI latching / momentary, rappel Program Change), Plugin size (60 / 75 / 100 %, Default size), Glow intensity (25 / 50 / 75 / 100 %) ; plus de ligne de version. Menu d'une commande : en-tête + MIDI Learn / Clear MIDI / Cancel MIDI learn. Menu de la barre de presets avec en-tête.
- Glow intensity : dose le halo des lampes (la lampe elle-même reste allumée), commun à toutes les fenêtres d'Anode.
- Fichiers communs à jour (NineHandsMenu, NineHandsWindow, NineHandsGlow, NineHandsFolder, WigaWindowSize, WindowMinSize) : taille choisie gardée par fenêtre, taille par défaut pour les nouvelles fenêtres, fenêtre du DAW jamais sous 60 %.

## 2.0.6 (7 déc. 2026)
- Trait blanc des potards Depth, Contour et Volume raccourci : il s'arrête sur le chapeau du potard (bout arrondi compris) au lieu de déborder sur la jupe et la façade.
- Barre de presets / ligne d'état au-dessus des VU-mètres : toujours visible (nom du preset au repos), à la taille de référence NINE HANDS (400 x 38 unités, Poppins Medium 23, flèches sur 34 unités), toujours centrée sur les deux VU et à égale distance du haut du châssis et des cadrans.
- Anti-scintillement : la ligne d'état remplace le nom du preset tout de suite (plus de fondu croisé des deux textes), se redessine à chaque valeur, laisse revenir le nom 2,5 s après le dernier réglage ; un changement de preset affiche tout de suite son nom ; un clic sur la ligne d'état fait revenir les presets. Images des VU dessinées toujours à 100 % d'opacité.
- Compilation en local uniquement : workflows GitHub retirés, version du plugin reprise de `project()`.
- Notice 2.0.6 (barre de presets toujours visible).

## 2.0.5 (11 nov. 2026)
- Barre de presets / ligne d'état au-dessus des deux VU-mètres, 25 % plus petite ; leviers des inverseurs jamais coupés.

## 2.0.4 (10 nov. 2026)
- Barre chromée du pied de cage et alu brossé du châssis redessinés parfaitement droits ; calques des lampes calés au pixel sur le fond.

## 2.0.3 (10 nov. 2026)
- Niveau aligné entre les lampes (EL84 +7 dB en clair auparavant) ; preset 7 (7 / 8 cordes devant une capture NAM high-gain).

## 2.0.2 (10 nov. 2026)
- Sélecteur TUBE cranté : saut direct d'une lampe à l'autre, cran dur au glisser.

## 2.0.1 (10 nov. 2026)
- Lampes allumées au repos et qui s'intensifient avec le jeu ; barre de presets agrandie, masquée au repos.

## 2.0.0 (9 nov. 2026)
- Nouvelle façade (photo d'ampli), VU-mètres animés, bouton Power (bypass), logo NINE HANDS | DSP.
