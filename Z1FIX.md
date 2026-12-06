# Z1FIX — spécification du correctif

## Périmètre et état

Fork indépendant de [FreedomNX/OpenFrisquetVisio](https://github.com/FreedomNX/OpenFrisquetVisio), sous GPL v3. Base initiale : tag officiel `26.12.02.2007`, commit `6d6e98c49c45298719428c4cd38d6a96da22d9fe`.

La version expérimentale `26.12.02.2007-Z1FIX.2` cible le firmware chaudière **19.02.0109** sur Heltec WiFi LoRa 32 V3, avec identifiant radio chaudière confirmé `0x80`, Connect virtuel actif, satellite virtuel Z1 et sonde extérieure associés.

## Objectifs

- Obtenir une température de départ Z1 renouvelée potentiellement toutes les cinq minutes, en exploitant les registres 0x79E2 et 0x79FE.
- Reprendre le traitement officiel du corps de chauffe (CDC) sur le Connect et le satellite.
- Conserver les entités MQTT, les réglages, les associations radio et les commandes de chauffage du projet original.
- Compiler uniquement l'application OTA pour Heltec V3. Préserver la possibilité de revenir à une version officielle compatible.

## Constat

Le Connect actif lit actuellement 0x79F2 sur 28 mots aux minutes :x3, :x6 et :x8 (voir Connect.cpp). Les informations thermiques du second bloc incluent 0x79FD (CDC) et 0x79FE (départ Z1) pour la chaudière ID 0x80. Les lectures et publications intermédiaires ne garantissent pas des mesures nouvelles.

Les lectures individuelles ont confirmé que 0x79FE évolue aux minutes :x8 et 0x79E2 aux minutes :x3. Voir [REGISTRES-FRISQUET.md](REGISTRES-FRISQUET.md). Les mesures sont compatibles avec deux blocs décalés de cinq minutes, mais l'identité exacte des mesures physiques et l'instant de capture dans la chaudière restent à confirmer par comparaison à l'affichage local pendant la chauffe.

Le premier essai sur chaudière avec Z1FIX.1 a accepté `0x79FE` à 18:18:30 (39,7 °C), écarté la même mesure issue du bloc à 18:23:00, puis accepté `0x79E2` à 18:23:30 (48,3 °C).

Une différence entre versions du firmware chaudière est une hypothèse, non une règle établie. Ne pas généraliser à un seuil de version inconnu.

## Fonctionnement de Z1FIX.2

1. La lecture BCD existante de `0x7541` confirme la version exacte sur le réseau et l'association actifs. Le journal de démarrage indique la décision et sa raison. Si la version reste inconnue, Z1FIX retente la lecture dans un créneau libre, avec au moins dix minutes entre les tentatives. La vérification facultative s'arrête dès qu'une version valide est reçue. Le comportement officiel s'applique tant que le contexte Z1FIX reste non confirmé.
2. Les lectures officielles du Connect conservent leurs créneaux et leurs traitements. Les lectures Z1FIX utilisent l'heure chaudière et passent après les échanges officiels. Elles peuvent démarrer entre les secondes 30 et 52 incluses et doivent s'achever avant la seconde 55. Ce choix expérimental réserve les premières secondes aux collectes existantes et laisse une marge après le début de la minute. Les secondes de renouvellement des registres restent à mesurer sur l'installation.
3. Le départ Z1 provient de `0x79E2` à `:x3` et de `0x79FE` à `:x8`. Un bloc officiel `0x79F2` demandé et reçu dans la fenêtre tardive de `:x8` fournit déjà `0x79FE`. Sinon, le Connect peut effectuer une lecture courte de `0x79FE` dans cette fenêtre. `:x6` ne renouvelle pas la mesure Z1FIX.
4. Chaque lecture complémentaire dispose d'une seule tentative. Une commande prioritaire, une trame prête à traiter, une annulation radio ou la fin de la fenêtre peuvent l'interrompre. Un créneau manqué est perdu.
5. Le bloc officiel alimente le départ Z1 jusqu'au premier relevé Z1FIX valide. Ensuite, le dernier relevé Z1FIX est conservé en cas de panne. Après un recul d'au moins une minute, Z1FIX abandonne la lecture en cours, ignore la minute corrigée et reprend avec de nouvelles requêtes dans les prochains créneaux admissibles. L'âge de la mesure et l'intervalle minimal entre relevés suivent le temps écoulé depuis le démarrage. Un changement de chaudière, de réseau ou d'association réinitialise le contexte. Après 15 minutes sans nouveau relevé Z1FIX, le journal signale l'ancienneté. Le message peut se répéter toutes les 15 minutes.
6. Le CDC est actualisé à chaque bloc d'informations officiel valide du Connect, avec le mot `0x79FD` dans le bloc `0x79F2` en mode actif. Le Connect passif et la lecture CDC du satellite virtuel Z1 en l'absence de Connect suivent le projet officiel.
7. Le mode développeur ajoute l'adresse, le créneau, le mot brut, la température décodée et la raison de l'acceptation ou du rejet. Pour une annulation ou une réponse invalide, le journal indique le motif. La fréquence effective et la charge radio restent à mesurer en chauffe et en maintien avec Z1FIX.2.

## Critères d'acceptation

- Tests de décodage, des fenêtres temporelles, des erreurs radio et de non-écrasement par une mesure ancienne.
- Tests du retour au comportement d'origine pour une version inconnue ou différente et pour un contexte non validé.
- Exécution des tests existants et compilation Heltec V3 réussies ; vérification de la taille et de la compatibilité des partitions.
- Sur la chaudière cible : vérifier au moins plusieurs cycles de dix minutes, en chauffe et en maintien, avec comparaison aux registres bruts, à l'affichage chaudière et à l'historique HA. Vérifier la réactivité des consignes, le fonctionnement du satellite, de la sonde extérieure et l'absence de dégradation radio.
- Vérifier le suffixe dans le portail et les métadonnées ; sauvegarder la configuration et garder le binaire officiel précédent pour retour arrière.

Les objectifs de fréquence ne constituent pas une garantie avant validation sur matériel.
