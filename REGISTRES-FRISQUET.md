# Relevés mémoire Frisquet — dossier de validation

## Installation étudiée

- Firmware chaudière : 19.02.0109 (registre 0x7541, réponse BCD 19 02 01 09).
- OpenFrisquetVisio officiel : 26.12.02.2007.
- Chaudière ID 0x80, Connect virtuel actif (0x7E), satellite virtuel Z1 (0x08), sonde extérieure (0x20).
- Les horaires ci-dessous sont les heures locales des relevés du 5 décembre 2026 ; précision approximative à la minute.
- Les mots de température sont interprétés en dixièmes de degré Celsius.

## Registres utiles

| Adresse | Interprétation | Observation |
|---|---|---|
| 0x79E2 | Départ Z1, premier bloc selon la cartographie communautaire | Changements observés à :x3 |
| 0x79FE | Départ Z1, second bloc utilisé par Connect.cpp | Changements observés à :x8 ; correspond à HA |
| 0x79FD | CDC du bloc Connect | Changements espacés de dix minutes |
| 0xA05E | CDC direct, utilisé par Satellite.cpp | Changements observés à une ou deux minutes |
| 0xA032 / 0xA033 | Cibles d'eau présumées, précédente / actuelle | 0000 / 0000 au test ; pas de mesure de départ démontrée |
| 0x7A16 / 0x7A17 | Compteur temporel 32 bits présumé | Évolue à chaque lecture ; pas de timestamp de capture identifié |

Les lectures individuelles de 0x79FE ont aussi montré 01E3 (48,3 °C) de 08:39 à 08:47 puis 0192 (40,2 °C) dès 08:48, jusqu'à 08:52. Cela exclut une explication limitée au filtrage de Home Assistant pour ce registre.

## Comparaison simultanée des deux blocs

Relevés regroupés uniquement aux changements observés.

| Heure | 79E2 brut | 79FE brut | 79E2 °C | 79FE °C |
|---|---|---|---:|---:|
| 09:42 | 014F | 014A | 33,5 | 33,0 |
| 09:43 | 0135 | 014A | 30,9 | 33,0 |
| 09:48 | 0135 | 0135 | 30,9 | 30,9 |
| 09:53 | 0130 | 0135 | 30,4 | 30,9 |
| 09:58 | 0130 | 0140 | 30,4 | 32,0 |
| 10:16 | 016C | 0171 | 36,4 | 36,9 |
| 10:18 | 016C | 01A0 | 36,4 | 41,6 |
| 10:23 | 01A0 | 01A0 | 41,6 | 41,6 |
| 10:28 | 01A0 | 0192 | 41,6 | 40,2 |
| 10:33 | 0189 | 0192 | 39,3 | 40,2 |
| 10:38 | 0189 | 0184 | 39,3 | 38,8 |

Les relevés intermédiaires sont stables jusqu'au changement suivant. Le cycle 09:42–09:59 a été observé en maintien. La série 10:16–10:39 confirme le décalage. Le fait que certaines valeurs soient identiques d'un bloc à l'autre n'établit pas à lui seul l'identité du capteur ou le moment exact de capture. Ne pas interpoler les valeurs absentes.

## CDC direct

Ces relevés sont historiques. Les deux premières lectures supplémentaires de `0xA05E` par le Connect sous Z1FIX.1 ont échoué lors du premier essai. Le correctif CDC a été abandonné volontairement dans Z1FIX.2, car cette mesure ne sert pas aux régulations Home Assistant et Smart Heating Frisquet de l'installation. Le CDC reprend le traitement officiel.

| Heure | A05E brut | °C |
|---|---|---:|
| 08:26 | 02A4 | 67,6 |
| 08:27 | 02BF | 70,3 |
| 08:28 | 02DC | 73,2 |
| 08:29 | 02DC | 73,2 |
| 08:30 | 02D2 | 72,2 |
| 08:31 | 02D2 | 72,2 |
| 08:32 | 02D7 | 72,7 |
| 08:33 | 02D7 | 72,7 |
| 08:34 | 02D2 | 72,2 |
| 08:35 | 02CE | 71,8 |
| 08:36 | 02C9 | 71,3 |

Lecture directe effectuée via le Connect actif, sans modification de réglage chaudière.

## Pistes écartées ou non résolues

- 0xA040–0xA062 : pas de nouvelle température de départ identifiée. 0xA05D reste non identifié (00C6).
- 0x79E5 : 015E (35,0 °C) lors d'un test ; valeur figée pendant six lectures. La cartographie communautaire l'associe à la sonde de sécurité CDC, pas au départ.
- La fonction de lecture 0x04, par analogie avec Modbus, n'est pas confirmée et ne fait pas partie du correctif initial.
- Le comportement des firmwares plus récents et la version de transition éventuelle ne sont pas établis.

## Références

- [Projet officiel](https://github.com/FreedomNX/OpenFrisquetVisio)
- [Connect.cpp de la version de référence](https://github.com/FreedomNX/OpenFrisquetVisio/blob/26.12.02.2007/src/Frisquet/Connect.cpp)
- [Satellite.cpp de la version de référence](https://github.com/FreedomNX/OpenFrisquetVisio/blob/26.12.02.2007/src/Frisquet/Satellite.cpp)
- [Discussion HACF, partie 2](https://forum.hacf.fr/t/pilotage-chaudiere-frisquet-eco-radio-system-visio-suite-partie-2/77377)
- Cartographie collaborative « Signification registres chaudières Frisquet » partagée sur HACF. Les interprétations non confirmées par le code ou les relevés restent des hypothèses.
