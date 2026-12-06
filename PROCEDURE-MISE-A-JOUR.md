# Maintenance de la variante Z1FIX

## Organisation

- Dépôt amont : FreedomNX/OpenFrisquetVisio (upstream).
- Fork : olivr2s/OpenFrisquetVisio (origin).
- main : miroir de l'amont, hors du périmètre des travaux Z1FIX.
- z1fix : branche de développement et de validation de la variante.
- Base initiale : tag officiel 26.12.02.2007, commit 6d6e98c49c45298719428c4cd38d6a96da22d9fe.

## À chaque nouvelle version officielle

1. Identifier le tag officiel publié et son commit exact. Consulter le changelog et comparer les changements depuis la base précédente.
2. Examiner en priorité Connect.cpp, Connect.h, BoilerFirmware.h, RadioSchedule.h, Satellite.cpp, les entités MQTT, la configuration, les scripts de version, les tests et la CI. Vérifier si l'amont résout déjà le problème.
3. Intégrer le tag officiel dans une branche de travail issue de z1fix, adapter les corrections et revoir le diff par rapport au tag officiel. Laisser `main` et le dépôt FreedomNX en lecture seule. Éviter les réécritures d'historique et les publications automatiques non validées.
4. Exécuter les tests du projet et ceux de la variante. Vérifier la gestion des fenêtres radio, les lectures et la non-régression des commandes.
5. Compiler uniquement `pio run -e heltec_wifi_lora_32_V3`. Vérifier la taille de l'application et la compatibilité OTA.
6. Utiliser une version dérivée du tag officiel, par exemple `26.12.02.2007-Z1FIX.1`, en incrémentant N pour les corrections sur une même base. Vérifier tous les consommateurs de la version (script, portail, CI, comparaison de version). Le script officiel n'accepte actuellement pas le suffixe : adaptation à réaliser.
7. Documenter les changements, les résultats et les limitations dans CHANGELOG-Z1FIX.md. Publier uniquement après contrôle du code et compilation réussie ; identifier comme expérimentale toute version non validée sur chaudière.
8. Conserver le fichier OTA officiel connu fonctionnel et sauvegarder les réglages avant essai. Valider les relevés en chauffe et en maintien, les communications radio et les entités MQTT ; revenir au firmware officiel si anomalie.

## Outillage de compilation Heltec V3

La compilation de référence Z1FIX utilise **PlatformIO Core 6.2.0** et **Espressif32 8.0.0**. Le Core et la plateforme sont deux dépendances distinctes. Dans le dépôt actuel, `platform = espressif32` laisse la version de plateforme à la résolution de PlatformIO. La compilation de référence Cloud utilise une configuration locale avec `platform = espressif32@8.0.0`.

Versionner cette contrainte pour l’environnement `heltec_wifi_lora_32_V3` lors de l’implémentation et utiliser le même environnement dans GitHub Actions. Vérifier sur un cache vierge que PlatformIO résout bien Espressif32 8.0.0 et relever les versions du framework Arduino et de la chaîne de compilation résolus. Ce verrouillage permet de reproduire l’environnement de référence. Une vérification supplémentaire à commit et version de firmware identiques est nécessaire pour établir une reproductibilité binaire.

## Livrable OTA

Le binaire attendu est `.pio/build/heltec_wifi_lora_32_V3/firmware.bin`, renommé pour publication `firmware-heltec_wifi_lora_32_V3.bin`. Il s'agit du binaire applicatif, pas d'une image fusionnée de flash USB. Ne pas modifier la table de partitions de la carte. Associer à chaque publication le code source correspondant, le commit et les notes de version, conformément à la GPL v3.

Le workflow de compilation spécifique n'est pas encore implémenté.
