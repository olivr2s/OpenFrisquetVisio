# Z1FIX — spécification du correctif

## Périmètre et état

Fork indépendant de [FreedomNX/OpenFrisquetVisio](https://github.com/FreedomNX/OpenFrisquetVisio), sous GPL v3. Base initiale : tag officiel `26.12.02.2007`, commit `6d6e98c49c45298719428c4cd38d6a96da22d9fe`.

Cible : chaudières Frisquet équipées du firmware **19.02.0109**, avec Connect virtuel actif. Matériel de validation : Heltec WiFi LoRa 32 V3, identifiant chaudière radio 0x80, satellite virtuel Z1 et sonde extérieure. Les autres firmwares, identifiants chaudière, zones et matériels ne sont pas validés. Ce correctif n'est pas officiel. À ce stade, le développement et la validation du firmware restent à faire.

## Objectifs

- Obtenir une température de départ Z1 renouvelée potentiellement toutes les cinq minutes, en exploitant les registres 0x79E2 et 0x79FE.
- Étudier la lecture directe de la température du corps de chauffe (CDC) via 0xA05E, qui a montré des changements à une ou deux minutes d'intervalle lors des relevés.
- Conserver les entités MQTT, les réglages, les associations radio et les commandes de chauffage du projet original.
- Compiler uniquement l'application OTA pour Heltec V3. Préserver la possibilité de revenir à une version officielle compatible.

## Constat

Le Connect actif lit actuellement 0x79F2 sur 28 mots aux minutes :x3, :x6 et :x8 (voir Connect.cpp). Les informations thermiques du second bloc incluent 0x79FD (CDC) et 0x79FE (départ Z1) pour la chaudière ID 0x80. Les lectures et publications intermédiaires ne garantissent pas des mesures nouvelles.

Les lectures individuelles ont confirmé que 0x79FE évolue aux minutes :x8 et 0x79E2 aux minutes :x3. Voir [REGISTRES-FRISQUET.md](REGISTRES-FRISQUET.md). Les mesures sont compatibles avec deux blocs décalés de cinq minutes, mais l'identité exacte des mesures physiques et l'instant de capture dans la chaudière restent à confirmer par comparaison à l'affichage local pendant la chauffe.

Une différence entre versions du firmware chaudière est une hypothèse, non une règle établie. Ne pas généraliser à un seuil de version inconnu.

## Conception proposée (non implémentée)

1. Utiliser la détection BCD du firmware déjà présente dans BoilerFirmware.h (registre 0x7541). Activer le comportement spécifique uniquement lorsque la version connue est exactement 19.02.0109 et que le contexte radio correspond à celui validé. Version inconnue, autre firmware ou contexte non validé : comportement officiel.
2. Préserver les créneaux, la machine d'état asynchrone de lecture, la gestion des erreurs et les priorités radio existantes. Étudier une lecture complémentaire courte de 0x79E2 au créneau :x3, ou un remplacement d'une lecture existante uniquement si les autres données utiles ne sont pas dégradées.
3. Aux créneaux :x3 et :x8, utiliser respectivement le premier et le second registre pour la mesure de départ Z1. Ne pas laisser les lectures intermédiaires, répétitions ou retours tardifs d'un bloc plus ancien écraser une mesure plus récente. Tenir compte de l'heure chaudière, du démarrage, d'un échec radio, d'une reconnexion et d'un changement d'association. Ne pas inférer la fraîcheur d'une mesure uniquement parce que sa valeur change.
4. CDC : traiter séparément la lecture directe 0xA05E et empêcher qu'une ancienne mesure issue du bloc Connect ne l'écrase. Valider les créneaux disponibles et le coût radio ; ne pas promettre une fréquence de publication d'une minute avant essais.
5. Conserver les autres mesures et les consignes telles que traitées par le projet officiel tant qu'aucune validation indépendante n'a été effectuée. Ne pas modifier le Connect passif, les écritures mémoire ni le protocole de commande.
6. Identifier chaque binaire dérivé par le suffixe -Z1FIX.N. Prévoir un workflow GitHub Actions propre à la branche, limité à Heltec V3, avec tests et validation avant toute publication.

## Critères d'acceptation

- Tests de décodage, des fenêtres temporelles, des erreurs radio et de non-écrasement par une mesure ancienne.
- Tests du retour au comportement d'origine pour une version inconnue ou différente et pour un contexte non validé.
- Exécution des tests existants et compilation Heltec V3 réussies ; vérification de la taille et de la compatibilité des partitions.
- Sur la chaudière cible : vérifier au moins plusieurs cycles de dix minutes, en chauffe et en maintien, avec comparaison aux registres bruts, à l'affichage chaudière et à l'historique HA. Vérifier la réactivité des consignes, le fonctionnement du satellite, de la sonde extérieure et l'absence de dégradation radio.
- Vérifier le suffixe dans le portail et les métadonnées ; sauvegarder la configuration et garder le binaire officiel précédent pour retour arrière.

Les objectifs de fréquence ne constituent pas une garantie avant validation sur matériel.
