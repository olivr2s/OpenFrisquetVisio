# Règles de développement et de maintenance Z1FIX

## Dépôt et périmètre

- Développer et valider sur `z1fix` dans `olivr2s/OpenFrisquetVisio`, ou sur une branche de travail issue de `z1fix` avec intégration vers `z1fix`. Vérifier le dépôt, la branche et le commit avant toute écriture. Ne jamais modifier `main` ni écrire dans `FreedomNX/OpenFrisquetVisio`. Consulter l’amont en lecture seule et intégrer ses tags depuis une branche de travail de la variante.
- Lire `README.md`, `Z1FIX.md`, `REGISTRES-FRISQUET.md`, `PROCEDURE-MISE-A-JOUR.md` et `CHANGELOG-Z1FIX.md` avant de modifier le comportement. La base initiale est le tag officiel `26.12.02.2007`, commit `6d6e98c49c45298719428c4cd38d6a96da22d9fe`. Conserver l’attribution et la licence GPL v3.
- Limiter les corrections à la Heltec WiFi LoRa 32 V3, au firmware chaudière BCD exactement `19.02.0109`, à l’identifiant chaudière confirmé `0x80` et au Connect virtuel actif associé (`0x7E`), dans la configuration validée avec satellite virtuel Z1 (`0x08`) et sonde extérieure (`0x20`). Une version ou un contexte inconnu, incomplet ou différent conserve le comportement officiel. Documenter les preuves matérielles avant toute extension du périmètre.

## Radio, mesures et compatibilité

- Réutiliser les lectures radio coopératives du Connect. Préserver les créneaux réservés, les priorités, les limites de réessai, la corrélation requête-réponse et la gestion des annulations. Garder le Connect passif sans émission Connect et conserver les associations, les identités radio et le protocole des commandes.
- Limiter Z1FIX au départ Z1. Exploiter `0x79E2` à `:x3` et `0x79FE` à `:x8` à partir de la seconde 30, avec une actualisation visée toutes les cinq minutes. Vérifier la fraîcheur par source, créneau ou ordre de requête et contexte de collecte. Conserver la dernière mesure valide lors d’un échec ou d’une réponse tardive, et invalider la décision d’activation et les références de fraîcheur lors d’un changement réel de chaudière, de réseau ou d’association. Une reconnexion MQTT à la même installation conserve ces références.
- Conserver le traitement officiel du CDC par le bloc `0x79F2` du Connect actif, par l'écoute du Connect passif et par le satellite virtuel Z1 en l'absence de Connect.
- Préserver les autres mesures, les commandes ECS et chauffage, les confirmations et réessais, la programmation, les associations, les réglages persistants et l’historique LittleFS. Conserver les topics, identifiants, unités, disponibilité et commandes MQTT ainsi que le schéma de découverte Home Assistant.

## Compilation et publication

- Utiliser **PlatformIO Core `6.2.0` et Espressif32 `8.0.0`** pour la compilation locale de référence et GitHub Actions. Figer `platform = espressif32@8.0.0` dans l’environnement Heltec V3 utilisé par la variante. Une plateforme flottante peut résoudre un autre framework Arduino, une autre chaîne de compilation ou une autre définition de carte. Revalider et documenter tout changement d’outillage.
- Compiler la variante avec `pio run -e heltec_wifi_lora_32_V3`. Utiliser une version dérivée du tag officiel, par exemple `26.12.02.2007-Z1FIX.2`, avec un indice incrémenté pour chaque nouvelle publication sur la même base. Propager la même version dans le binaire, le portail, les métadonnées et le tag.
- Publier via le workflow Z1FIX de GitHub Actions depuis un commit validé de `z1fix`. Publier comme seul binaire OTA `firmware-heltec_wifi_lora_32_V3.bin`, issu du `firmware.bin` applicatif. Vérifier sa taille contre les deux emplacements OTA, conserver la table de partitions et joindre le SHA-256, les notes et le code source correspondant. Préserver les releases déjà publiées et le canal officiel.

## Validation et maintenance

- Exécuter les suites Python et Node existantes ainsi que les scénarios ciblant l’activation, les fenêtres radio, les réponses invalides ou tardives, la fraîcheur et le comportement de repli. Contrôler les commandes, les configurations et associations existantes, la découverte MQTT et la mise à jour OTA.
- Sur l’installation cible, comparer les mots bruts, l’affichage chaudière et l’historique Home Assistant pendant plusieurs cycles en chauffe et en maintien. Mesurer la cadence et l’impact radio, puis vérifier satellite, sonde, réactivité des commandes et retour OTA vers le firmware officiel compatible. Sauvegarder la configuration et garder le binaire officiel connu fonctionnel avant l’essai.
- Consigner dans `CHANGELOG-Z1FIX.md` la base amont, les changements, les validations effectuées et les limites observées. Identifier comme expérimentale toute version publiée avant validation complète sur chaudière. Suivre `PROCEDURE-MISE-A-JOUR.md` pour intégrer une nouvelle base officielle.
