# Audit de la version 2.1.0 (phase 1 de la 2.2.0)

Base : commit `e2eb11c` (« Release 2.1.0 »). Aucune ligne de code n'a été
modifiée pour cet audit. Les numéros de ligne correspondent à ce commit.

## Ce qui a été exécuté

| Vérification | Résultat |
| --- | --- |
| Build Release, clang, Linux x64, `-DOVRAS_BUILD_TESTS=ON`, avec PipeWire puis PulseAudio | Réussi, 0 avertissement |
| `ctest` (`tst_v2logic`, `tst_vrchat_performance`) | 2 sur 2 passent |
| Les mêmes tests avec AddressSanitizer et UBSan (GCC, Debug) | 36 et 26 réussis, 1 ignoré, aucune erreur mémoire |
| Application entière avec AddressSanitizer et UBSan, clics sur les pages | Aucune erreur signalée (voir la réserve ci-dessous) |
| clang-tidy (`bugprone`, `clang-analyzer`, `concurrency`), cppcheck | Rien de grave, voir [Outils](#outils-danalyse) |
| `all_qmllint` | 2 444 avertissements, dont 3 utiles |
| Code Windows | Relu seulement. Il est compilé et testé par la CI, pas ici |

Pour lancer l'application sans casque, j'ai écrit un faux SteamVR (une
bibliothèque qui remplace `libopenvr_api.so`, hors du dépôt). Il compte les
appels OpenVR et enregistre ce que l'application écrit. Il ne remplace pas un
vrai casque.

Réserve sur les sanitizers : `overlaycontroller.cpp` et
`DiagnosticsTabController.cpp` n'ont que AddressSanitizer, car GCC ne finissait
pas de les compiler avec UBSan. La recherche de fuites était désactivée pour
l'application entière. Aucune manette n'était simulée.

**Preuve** indique comment le bug est établi :

* **exécuté** : reproduit avec le programme ou un petit test ;
* **lu** : le code ne laisse pas d'autre issue, mais je ne l'ai pas exécuté.

## Résumé

| Gravité | Confirmés | Numéros |
| --- | --- | --- |
| Haute | 6 | A1 à A6 |
| Moyenne | 13 | B1 à B13 |
| Basse | 18 | C1 à C18 |

Il y a aussi 12 soupçons (S1 à S12), non comptés comme bugs.

## Suivi de la phase 2

Les 37 bugs confirmés et S1 sont corrigés sur `dev/2.2.0`. Les numéros de ligne
de ce rapport sont ceux de la 2.1.0. S2 à S12 restent ouverts.

| Contrôle | Bugs |
| --- | --- |
| Test automatique de la règle corrigée (`tst_regressions`) | A1, A4, A5 (choix du périphérique), B1 (script de CI), B3, B6, B8 (table des touches), B10, C4, C15 |
| Vérifié en lançant l'application ou un petit programme (Linux, faux SteamVR) | A1, A2, A6, B2, B3, B4, B5, B13, C13 |
| Compilé et relu seulement | A3, B7, B9, B11, B12, C1 à C3, C5 à C12, C14, C16 à C18 |

Pour A3, A5, B8, B12 et C12, le code propre à Windows n'a été exécuté sur aucun
vrai PC.

## Bugs confirmés

### Gravité haute

#### A1. Réenregistrer un profil de chaperon sous le même nom détruit la configuration de la pièce

* **Où** : `src/tabcontrollers/ChaperoneTabController.cpp:1266`, et la
  relecture dans `ChaperoneTabController.h` (`saveSettings`, ligne 94).
* **Preuve (exécuté)** : deux enregistrements de « Room » avec la géométrie,
  depuis l'interface, sur une pièce de 4 murs.
  * Dans la même session, appliquer le profil envoie 8 murs à SteamVR, dont 4 à
    la position (0, 0).
  * Après un redémarrage, le fichier est lu en décalé. Appliquer le profil
    envoie une pose debout **entièrement à zéro** et une aire de jeu de 0 × 0,
    puis les enregistre dans la configuration active de SteamVR.
* **Cause** : les murs sont ajoutés à la liste existante, qui n'est jamais vidée.
* **Correction** : remplacer la liste (`assign`), enregistrer le nombre réel de
  murs, et refuser d'appliquer un profil dont la pose ou les murs sont invalides.
  Cela protège aussi les profils déjà abîmés. Test unitaire possible.

#### A2. Plantage au démarrage si OpenVR ne s'initialise pas, y compris à l'installation

* **Où** : `src/overlaycontroller.cpp:119` (`m_actions()`), puis
  `src/openvr/ivrinput_manifest.h:30`. Même problème dans
  `src/utils/setup.cpp:196` à `:298`.
* **Preuve (exécuté)** : sans SteamVR, l'application s'arrête en erreur de
  segmentation (code 139), en lancement normal comme avec
  `--force-remove-manifest`.
* **Effet** : le message « Is OpenVR running? » (`overlaycontroller.cpp:170`)
  n'est jamais affiché. L'installateur Windows utilise
  `--force-install-manifest` et `--force-remove-manifest`
  (`installer/windows/AdvancedSettings.iss:59` et `:63`) : sur un PC sans
  SteamVR, ces deux étapes suivent le même chemin (testé sous Linux seulement).
* **Correction** : faire renvoyer un résultat à `initializeOpenVR`, afficher le
  message et quitter proprement avant de créer `OverlayController`. Pour les
  options de manifeste, écrire l'erreur et renvoyer un code d'échec.

#### A3. Le bouton « Restart SteamVR » ne fait rien

* **Où** : `src/tabcontrollers/SteamVRTabController.cpp:564`, bouton dans
  `src/res/qml/steamvr_page/SteamVRPage.qml:60`.
* **Preuve (exécuté)** : avec Qt 6, `QProcess::startDetached( "programme
  arguments" )` prend toute la chaîne pour le nom du programme. Le même appel,
  isolé, renvoie `false` et ne lance rien. Le code ignore ce résultat.
* **Autre défaut** : la commande utilise `cmd.exe`, donc elle ne peut pas marcher
  sous Linux.
* **Correction** : séparer le programme et ses arguments, vérifier le résultat et
  prévenir en cas d'échec. Masquer le bouton sous Linux.

#### A4. Un fichier de réglages abîmé est remplacé sans copie ni message s'il n'y a pas de sauvegarde

* **Où** : `src/settings/settings_maintenance.cpp:144` et `:213`.
* **Preuve (exécuté)** : fichier rempli d'octets nuls (cas classique après une
  coupure de courant), et fichier tronqué. L'application démarre avec les valeurs
  par défaut, réécrit le fichier et n'indique pas qu'il était abîmé. Le journal
  dit seulement « Settings not written, backup skipped ». Avec une sauvegarde
  présente, la récupération fonctionne.
* **Correction** : copier le fichier abîmé en `.broken` avant toute écriture,
  comme le fait déjà `ProfilesTabController::load`, et prévenir dans Diagnostics.
  Test unitaire possible.

#### A5. Course entre threads sur le micro et la sortie miroir (Windows)

* **Où** : `src/tabcontrollers/audiomanager/AudioManagerWindows.cpp:223`, `:342`,
  `:356`, `:384` et les fonctions voisines (volume, muet, validité).
* **Preuve (lu)** : ces fonctions utilisent `micAudioEndpointVolume` et
  `mirrorAudioEndpointVolume` sans prendre `_mutex`. Or
  `OnDefaultDeviceChanged` (`:657`), appelée par Windows sur un autre thread,
  libère le pointeur du micro.
* **Effet** : plantage possible si le micro par défaut change pendant un
  push-to-talk, par exemple quand un casque sans fil se connecte.
* **Correction** : prendre le verrou dans toutes ces fonctions.

#### A6. Les couleurs de l'affichage sont remises à 1 à chaque démarrage en mode overlay

* **Où** : `src/tabcontrollers/VideoTabController.cpp:18` et `:297`.
* **Preuve (exécuté)** : avec `isOverlayMethodActive=true`, rouge à 0,5 et vert
  à 0,7, les deux valent 1 après un démarrage et un arrêt.
* **Cause** : en mode overlay, le gain de SteamVR est forcé à 1. Au démarrage
  suivant, ce 1 est recopié dans les réglages.
* **Correction** : ne relire le gain de SteamVR que si le mode overlay est
  désactivé.

### Gravité moyenne

#### B1. `ver/versioncheck.json` annonce 2.0.0

* **Où** : `ver/versioncheck.json:1`.
* **Preuve (exécuté)** : l'application 2.1.0 reçoit `major 2, minor 0, patch 0`
  et conclut qu'elle est à jour. Une version 2.0.0 conclut la même chose, donc ses
  utilisateurs ne sont jamais prévenus de la 2.1.0.
* **Correction** : passer le fichier en 2.1.0 et ajouter le contrôle CI demandé
  en phase 2.

#### B2. Alarme, audio et autres tâches périodiques s'arrêtent quand l'image du casque n'avance plus

* **Où** : `src/overlaycontroller.cpp:1462`.
* **Preuve (exécuté)** : deux lancements avec une alarme réglée 5 secondes plus
  tard. Elle sonne en temps normal. Elle ne sonne jamais si le compteur d'images
  de SteamVR est figé.
* **Cause** : cette branche appelle `mainEventLoop()` sans
  `updateRate.incrementCounter()`. Toutes les tâches à cadence réduite dépendent
  de ce compteur.
* **Correction** : incrémenter dans cette branche aussi. L'effet réel, casque en
  veille, est à vérifier avec ton matériel.

#### B3. Une alarme réglée à 00:00:00 ne sonne jamais

* **Où** : `src/alarm_clock/vr_alarm.cpp:115`.
* **Preuve (exécuté)** : entre 23:59:59 et 00:00:00, `QTime::secsTo` renvoie
  −86399, alors que le code attend exactement 1.
* **Autre effet** : l'alarme est aussi perdue si la boucle s'arrête plus d'une
  seconde au mauvais moment.
* **Correction** : comparer l'heure du contrôle précédent à l'heure actuelle, avec
  passage de minuit. Test unitaire possible.

#### B4. Aucun journal au tout premier lancement

* **Où** : `src/utils/setup.cpp:393` et `:398`.
* **Preuve (exécuté)** : sur un profil neuf, `AdvancedSettings.log` n'est pas
  créé, car le dossier n'existe pas encore. Les plantages de A2 ne laissent donc
  aucune trace.
* **Correction** : créer le dossier avant d'ouvrir le journal.

#### B5. Fermer la fenêtre de bureau quitte sans sauvegarder

* **Où** : `src/main.cpp:184`.
* **Preuve (exécuté)** : après fermeture de la fenêtre, le programme s'arrête avec
  le code 0, mais `previousShutdownSafe` reste à `false`. Le lancement suivant
  affiche « The previous session did not shut down cleanly ».
* **Effet** : `exitApp()` n'est pas appelé. Les réglages en attente ne sont pas
  écrits, le micro n'est pas réactivé, le style du chaperon n'est pas restauré.
* **Correction** : faire passer la fermeture par `exitApp()`.

#### B6. Un seul mur de longueur nulle désactive toutes les alertes de proximité

* **Où** : `src/utils/ChaperoneUtils.h:90`.
* **Preuve (exécuté)** : distance 0,10 m avec 4 murs normaux, `nan` si des murs
  vides s'ajoutent. Le comparateur choisit la valeur invalide au lieu de l'ignorer.
* **Correction** : ignorer les distances invalides. Test unitaire possible.

#### B7. Le jeu en cours est deviné au hasard quand SteamVR ne le connaît pas

* **Où** : `src/openvr/ovr_application_wrapper.cpp:29`.
* **Preuve (exécuté)** : sans jeu lancé, la fonction renvoie le premier jeu Steam
  installé.
* **Effet** : trois avertissements à chaque appel, soit environ six par seconde
  quand le panneau est ouvert, ce qui chasse les vrais messages de Diagnostics.
  Les bindings par jeu peuvent être enregistrés, exportés ou appliqués pour le
  mauvais jeu. L'interface, elle, affiche correctement « No VR application
  running ». Le message « Could not Get App ID by PID: 102 » montre en fait le
  code d'erreur, pas le PID.
* **Correction** : supprimer l'énumération et renvoyer une chaîne vide.

#### B8. Les chiffres des raccourcis clavier ne marchent pas en AZERTY (Windows)

* **Où** : `src/keyboard_input/input_sender_win.cpp:13`.
* **Preuve (lu)** : `VkKeyScan` renvoie la touche dans l'octet bas et l'état de
  Maj dans l'octet haut. Le code envoie les deux comme numéro de touche. En
  AZERTY, « 1 » demande Maj, donc la valeur dépasse 254 et `SendInput` la refuse.
* **Correction** : garder l'octet bas, appuyer sur Maj si nécessaire, et traiter
  le cas −1. À vérifier sur ton clavier.

#### B9. « Log matrices » lit hors du tableau si une manette est éteinte

* **Où** : `src/tabcontrollers/MoveCenterTabController.cpp:326` et `:328`.
* **Preuve (lu)** : manette absente, l'indice vaut 0xFFFFFFFF dans un tableau de
  64 éléments. Le plantage est presque certain.
* **Correction** : vérifier l'indice.

#### B10. « Disable chaperone below height » écrase la distance de fondu

* **Où** : `src/tabcontrollers/ChaperoneTabController.cpp:270` et `:320`.
* **Preuve (lu)** : en se relevant, la distance est fixée à 0,4 m, quelle que soit
  la valeur choisie avant. Si l'application se ferme pendant que le chaperon est
  masqué, il reste masqué.
* **Correction** : mémoriser la valeur, puis la restaurer, aussi à la fermeture.

#### B11. Une erreur de suivi pendant un déplacement projette quand même le joueur

* **Où** : `src/tabcontrollers/MoveCenterTabController.cpp:2669`.
* **Preuve (lu)** : un saut de plus de 100 m appelle `reset()`, puis le même saut
  est ajouté aux offsets juste après.
* **Correction** : quitter la fonction après `reset()`.

#### B12. Une sortie audio débranchée reste sélectionnée

* **Où** : `src/tabcontrollers/AudioTabController.cpp`, `onDeviceStateChanged`,
  `findPlaybackDeviceIndex`, `findMirrorDeviceIndex`, `findMicDeviceIndex`.
* **Preuve (lu)** : la liste est rechargée, mais l'ancien indice est gardé si le
  périphérique n'existe plus. Il peut alors désigner un autre périphérique, que
  l'on enregistre ensuite dans un profil audio.
* **Correction** : remettre l'indice à −1 et prévenir l'interface.

#### B13. L'application reste bloquée au démarrage sans serveur PulseAudio (Linux)

* **Où** : `src/tabcontrollers/audiomanager/AudioManagerPulse_internal.h:63` et
  `:290`.
* **Preuve (exécuté)** : sans serveur, `customPulseLoop()` attend indéfiniment,
  car `PA_CONTEXT_FAILED` ne sort pas de la boucle.
* **Portée** : seulement les compilations qui utilisent PulseAudio. Les paquets
  publiés utilisent PipeWire, qui démarre bien sans serveur (exécuté).
* **Correction** : arrêter la boucle sur échec et continuer sans audio.

### Gravité basse

| N° | Où | Problème (preuve) | Correction |
| --- | --- | --- | --- |
| C1 | `src/overlaycontroller.cpp:755` | « Profile Not Found for Auto Apply Chaperone! » est écrit même quand le profil a été appliqué (lu) | Mettre le message dans un `else` |
| C2 | `src/main.cpp:129`, `src/overlaycontroller.cpp:662` | Une erreur QML au chargement donne un pointeur nul, donc un plantage au lieu d'un message (lu) | Tester l'objet et quitter avec l'erreur |
| C3 | `src/tabcontrollers/ProfilesTabController.cpp:55` | Si le fichier des profils existe mais ne s'ouvre pas, la liste est vide et la prochaine sauvegarde écrase tout (lu) | Refuser d'écrire tant que la lecture a échoué |
| C4 | `src/tabcontrollers/ProfilesTabController.cpp:583` | Deux noms non latins exportent vers le même fichier et s'écrasent (lu) | Ajouter l'identifiant au nom |
| C5 | `src/tabcontrollers/SteamVRTabController.cpp:611` | Chaque appairage rebranche les signaux : messages en double, puis en triple (lu) | Connecter une seule fois |
| C6 | `src/tabcontrollers/SteamVRTabController.cpp:942`, `:962` | `customBindExists` et `defBindExists` cherchent un chemin qui n'existe jamais. Rien ne les appelle (lu) | Supprimer |
| C7 | `src/openvr/lh_console_util.cpp:47`, `:100`, `:119`, `:131`, `:143` | Modifications faites sur des copies, résultat ignoré. La classe n'est pas utilisée (lu) | Supprimer |
| C8 | `src/tabcontrollers/SettingsTabController.cpp:79` | Le signal envoie la valeur inverse. L'interface relit la propriété, donc pas d'effet visible (lu) | Envoyer `value` |
| C9 | `src/tabcontrollers/MoveCenterTabController.cpp:1847` | `FP_NAN` est un code entier, pas la valeur NaN : 2 sous Windows, 0 sous Linux. Une hauteur sous 2 m est calculée à 2 m sous Windows (lu) | `std::numeric_limits<float>::quiet_NaN()` |
| C10 | `src/tabcontrollers/PerformanceTabController.cpp:258` | Le préréglage Automatic active le lissage de mouvement, alors que `docs/v2.md:97` dit « unchanged » (lu) | Choisir l'un des deux, voir la question en bas |
| C11 | `src/overlaycontroller.cpp:138` | Le chemin du runtime est lu même si l'appel a échoué, donc non initialisé (lu) | Quitter ou initialiser |
| C12 | `src/tabcontrollers/audiomanager/AudioManagerWindows.cpp:76`, `:160` | Message « recording device » pour la sortie audio, et notification miroir envoyée deux fois (lu) | Corriger |
| C13 | `src/media_keys/media_keys_dbus.cpp:36` | Un lecteur multimédia bloqué fige l'overlay jusqu'au délai de D-Bus (lu) | Appel asynchrone. À faire avec la phase 5 |
| C14 | `src/openvr/ovr_system_wrapper.cpp`, `ovr_settings_wrapper.cpp` | Erreur de lecture d'une propriété jamais transmise. Certaines erreurs de réglages sont journalisées deux fois (lu) | Transmettre l'erreur, un seul message |
| C15 | `src/settings/settings_maintenance.cpp` | Les copies « before-… » ne sont jamais nettoyées (lu) | Limiter leur nombre |
| C16 | `src/keyboard_input/input_sender_X11.cpp:3` | Inclut `X11/Intrinsic.h` sans l'utiliser. Sans `libxt-dev`, la compilation échoue tard, sans que CMake le signale (exécuté) | Supprimer l'inclusion |
| C17 | `RootPage.qml:313`, `MyDialogOkPopup.qml:56`, `MyDialogOkCancelPopup.qml:71` | `height` fixé dans un layout, comportement non défini selon Qt (qmllint) | `Layout.preferredHeight` |
| C18 | `docs/developer_docs.md`, `docs/v2.md:82` | Étapes de release obsolètes, et « No system tweaks » contredit la page VRChat PCVR (lu) | Mettre à jour |

## Soupçons à vérifier

Ces points n'ont pas été reproduits. Je propose de ne corriger que ceux qui se
confirment.

| N° | Où | Soupçon | Comment trancher |
| --- | --- | --- | --- |
| S1 | `ChaperoneTabController.h:377` | `m_chaperoneHapticFeedbackActive` est partagé entre deux threads sans être atomique | Corriger d'office : une ligne, sans risque |
| S2 | `ChaperoneTabController.cpp`, `eventLoopTick` | Si le suivi se perd près d'un mur, la vibration et l'alarme peuvent continuer | Casque : couvrir les caméras près d'un mur |
| S3 | `AudioManagerWindows.cpp:36` | Blocage possible à la fermeture si Windows notifie un changement audio au même moment | Lecture de la doc Microsoft et test Windows |
| S4 | `overlaycontroller.cpp:1446` | Appel à `VRSystem()` sans vérification pendant l'arrêt de SteamVR | Fermer SteamVR plusieurs fois |
| S5 | `overlaycontroller.cpp`, `exitApp` | `exit()` est appelé dans la boucle, sans `VR_Shutdown`, alors que des threads peuvent encore tourner | Observer les fermetures sous Windows |
| S6 | `setup.cpp:211` | Une version portable déplacée garde l'ancien chemin dans SteamVR, qui relance l'ancienne copie. Important pour la phase 6 | Déplacer le dossier et relancer SteamVR |
| S7 | `setup.cpp`, journal | Taille limitée seulement au démarrage. Une erreur répétée d'IVRInput remplirait le disque | Simuler l'erreur |
| S8 | `UtilitiesTabController.cpp:338` | Overlays de batterie recréés en boucle après un échec, et gardés quand un tracker disparaît | Casque : éteindre un tracker |
| S9 | `VRChatTabController.cpp`, `takeSnapshot` | Le thread de lecture copie `m_options` pendant que l'interface peut le modifier | ThreadSanitizer |
| S10 | `ChaperoneTabController.cpp`, `createNewAutosaveProfile` | Si SteamVR renvoie 0 mur au démarrage, l'autosauvegarde remplace une bonne copie par une vide | Démarrer SteamVR casque éteint |
| S11 | `overlaycontroller.cpp:594` | Aucune version de Vulkan déclarée. Le chargeur écrit une erreur, sans effet constaté (Linux) | Tester sur une vraie carte |
| S12 | `AudioManagerPipewire_internal.h` | Pas de reconnexion si PipeWire redémarre | Redémarrer PipeWire pendant l'exécution |

## Traductions

**Allemand.** `translations/AdvancedSettings_de.ts` est absent de
`I18N_TRANSLATED_LANGUAGES` (`CMakeLists.txt:21`) et de `languageModel`
(`mainwidget.qml:31`). C'est cohérent : le fichier est un modèle vide venu du
projet d'origine. Il contient 380 textes, **aucun traduit**. L'activer
afficherait une interface en anglais sous le nom « Deutsch ». Proposition :
supprimer le fichier, ou écrire une vraie traduction.

**Autres langues**, sur 1 201 textes :

| Langue | Traduits | Part |
| --- | --- | --- |
| Français | 1 201 | 100 % |
| Espagnol | 369 | 31 % |
| Russe | 359 | 30 % |
| Japonais | 353 | 29 % |
| Chinois traditionnel | 352 | 29 % |
| Chinois simplifié | 345 | 29 % |

Avec la langue automatique, un PC japonais ou russe affiche donc surtout de
l'anglais. Les messages de « Fix Floor » (`FixFloorTabController.cpp`) ne sont
pas traduisibles.

## TODO et FIXME

| Groupe | Emplacements | Avis |
| --- | --- | --- |
| Relocalisation et `CommitWorkingCopy` | `overlaycontroller.cpp:752, 1801, 1818, 1833, 1895, 1936`, `ChaperoneTabController.cpp:1220, 1367, 1372`, `MoveCenterTabController.cpp:1448, 1502, 1527, 1764, 1809, 1815, 3416` | Travail d'origine sur le Steam Frame. Sans ce casque, ne pas toucher |
| Appairage des dongles | `SteamVRTabController.cpp:421, 437, 470` | Cas incomplets, matériel spécial requis |
| Requêtes de bindings | `SteamVRTabController.cpp:711, 780, 817, 1067` | Délai maximal absent, facile à ajouter en phase 2 |
| Compatibilité Linux des bindings | `SteamVRTabController.cpp:986, 1002` | Chemins construits avec `/`, corrects sous Linux. Commentaires à retirer |
| Réglages rangés dans la mauvaise catégorie | `settings_controller.h:280, 515, 521, 527, 533` | Ne pas corriger : cela perdrait les réglages existants |
| Undo du sol | `SpaceFixGroupBox.qml:75, 167` | Bouton masqué exprès |
| Code inutilisé | `lh_console_util.cpp:94, 112` | Disparaît avec C7 |
| Notes sans effet | `CMakeLists.txt:92`, `main.cpp:41`, `setup.h:44`, `ovr_system_wrapper.cpp:35, 211`, `overlaycontroller.cpp:1625`, `quaternion.h:47`, `Matrix.h:8`, `RotationTabController.cpp:16`, `AudioTabController.cpp:930`, `ChaperoneTabController.cpp:1657`, `MoveCenterTabController.cpp:1593`, `VideoTabController.h:33, 56` | À nettoyer au fil des modifications |

Il n'y a aucun FIXME.

## Outils d'analyse

* **clang-tidy** : 32 remarques. La seule « utilisation après libération » est
  dans un en-tête de Qt, pas dans le projet. Le reste est du style.
* **cppcheck** : copies de paramètres évitables, plus un dépassement annoncé dans
  `nvidia_profile_win.cpp:182`, qui est faux (la chaîne s'arrête à son zéro final).
* **qmllint** : les types du projet sont enregistrés à l'exécution, donc qmllint
  ne les connaît pas (2 217 accès « unqualified », 134 « import »). J'ai comparé
  à part chaque appel QML vers un contrôleur avec les fichiers `.h` : aucun
  membre manquant.
* **CI** : `tst_v2logic` n'est pas lancé sous Windows.

## Relevés utiles pour la phase 3

Panneau fermé, casque simulé à 90 Hz :

* environ 1 000 réveils par seconde du minuteur principal ;
* 42 appels `GetDigitalActionData` par image, soit environ 3 800 par seconde ;
* 6 appels `GetTrackedDeviceIndexForControllerRole` par image.

## À vérifier avec le casque

1. Casque en veille : l'alarme sonne-t-elle (B2) ?
2. Changement de micro par défaut pendant un push-to-talk (A5).
3. Raccourcis avec chiffres sur ton clavier AZERTY (B8).
4. S'accroupir puis se relever avec « Disable chaperone below height » (B10).
5. Perte du suivi près d'un mur avec vibration et alarme (S2).
6. Tracker éteint pendant une session (S8).

**Ne réenregistre pas un profil de chaperon sous un nom existant avant la
correction de A1.** Si tu l'as déjà fait, supprime ce profil et recrée-le.

## Ordre proposé pour la phase 2

1. A1 et B6, avec tests.
2. A2, B4 et C2 : démarrage et journal.
3. A4 et C3 : protection des fichiers de réglages, avec tests.
4. A3, A5, A6.
5. B1 et le contrôle CI de version.
6. B2, B3, B5, B7 à B13.
7. Gravité basse, puis S1.

Deux choix à faire, avec ma proposition :

* **Allemand** : supprimer le fichier vide.
* **Préréglage Automatic** (C10) : garder le comportement actuel et corriger la
  documentation.
