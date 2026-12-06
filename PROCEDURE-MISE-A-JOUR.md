# Maintenance de la variante Z1FIX

## Organisation

- Dépôt amont : FreedomNX/OpenFrisquetVisio (upstream).
- Fork : olivr2s/OpenFrisquetVisio (origin).
- main : miroir de l'amont, hors du périmètre des travaux Z1FIX.
- z1fix : branche de développement et de validation de la variante.
- Base initiale : tag officiel 26.12.02.2007, commit 6d6e98c49c45298719428c4cd38d6a96da22d9fe.

## À chaque nouvelle version officielle

1. Identifier le tag officiel publié et son commit exact. Consulter le changelog et comparer les changements depuis la base précédente.
2. Examiner en priorité `ConnectZ1Fix.cpp`, `Z1Fix.h`, `Connect.cpp`, `BoilerFirmware.h`, `RadioSchedule.h` et les tests. Vérifier si l'amont résout déjà le problème du départ Z1. Comparer les chemins officiels du CDC dans le Connect et le satellite lors de l'intégration.
3. Intégrer le tag officiel dans une branche de travail issue de z1fix, adapter les corrections et revoir le diff par rapport au tag officiel. Laisser `main` et le dépôt FreedomNX en lecture seule. Éviter les réécritures d'historique et les publications automatiques non validées.
4. Exécuter les tests du projet et ceux de la variante. Vérifier la gestion des fenêtres radio, les lectures et la non-régression des commandes.
5. Compiler uniquement `pio run -e heltec_wifi_lora_32_V3`. Vérifier la taille de l'application et la compatibilité OTA.
6. Renseigner une version dérivée du tag officiel dans `custom_ofv_firmware_version`, par exemple `26.12.02.2007-Z1FIX.2`. Incrémenter N pour les corrections sur une même base. Vérifier le script de version, le portail, les métadonnées et le tag.
7. Documenter les changements, les résultats et les limitations dans CHANGELOG-Z1FIX.md. Publier uniquement après contrôle du code et compilation réussie ; identifier comme expérimentale toute version non validée sur chaudière.
8. Conserver le fichier OTA officiel connu fonctionnel et sauvegarder les réglages avant essai. Valider les relevés en chauffe et en maintien, les communications radio et les entités MQTT ; revenir au firmware officiel si anomalie.

## Outillage de compilation Heltec V3

La compilation de référence Z1FIX utilise **PlatformIO Core 6.2.0** et **Espressif32 8.0.0**. Le Core et la plateforme sont deux dépendances distinctes. La section `heltec_wifi_lora_32_V3` de `platformio.ini` fixe `platform = espressif32@8.0.0`, comme dans la compilation de référence Cloud.

GitHub Actions utilise le même environnement. Vérifier sur un cache vierge que PlatformIO résout bien Espressif32 8.0.0 et relever les versions du framework Arduino et de la chaîne de compilation résolus. Ce verrouillage fixe la plateforme de référence. Une vérification supplémentaire à commit et version de firmware identiques est nécessaire pour établir une reproductibilité binaire.

## Livrable OTA

Le binaire attendu est `.pio/build/heltec_wifi_lora_32_V3/firmware.bin`, renommé pour publication `firmware-heltec_wifi_lora_32_V3.bin`. Il s'agit du binaire applicatif, pas d'une image fusionnée de flash USB. Ne pas modifier la table de partitions de la carte. Associer à chaque publication le code source correspondant, le commit et les notes de version, conformément à la GPL v3.

Le workflow `.github/workflows/z1fix.yml` construit un artefact sur les PR et les pushes vers `z1fix`. Après validation, un mainteneur peut pousser un tag Z1FIX correspondant à la version configurée sur un commit de `z1fix`. Le workflow vérifie l'ascendance du commit, les tests, les partitions, la taille et la version intégrée. Seule cette exécution de tag peut publier une préversion GitHub, avec le binaire Heltec V3 et son SHA-256. Le tag donne accès au code source correspondant.
