# Historique Z1FIX

## 26.12.02.2007-Z1FIX.2 — expérimentale

- Retrait des lectures directes du CDC par le Connect, de leur état de fraîcheur et de leurs diagnostics. Le CDC reprend le traitement officiel.
- Le périmètre de la variante se limite au départ Z1. Les premiers essais de Z1FIX.1 ont confirmé des relevés valides à partir de la seconde 30 et le rejet d'une valeur plus ancienne du bloc officiel.

## 26.12.02.2007-Z1FIX.1 — expérimentale

- Création de la branche de variante depuis le tag officiel 26.12.02.2007.
- Documentation du comportement observé sur le firmware chaudière 19.02.0109 et des objectifs du correctif.
- Lecture alternée du départ Z1 à `0x79E2` et `0x79FE`, et lecture directe du CDC à `0xA05E`, dans les fenêtres radio disponibles du contexte validé.
- Conservation des mesures récentes, indication de leur ancienneté après 15 minutes sans relevé Z1FIX et diagnostics en mode développeur.
- Nouvelle tentative facultative de détection du firmware chaudière si la lecture initiale échoue. Reprise des mesures après un recul important de l'heure chaudière.
- Version intégrée `26.12.02.2007-Z1FIX.1` et workflow OTA Heltec V3 avec PlatformIO Core 6.2.0 et Espressif32 8.0.0.
- La validation des secondes de rafraîchissement, de la charge radio et du retour OTA sur chaudière reste à faire.

L'historique officiel reste dans CHANGELOG.md.
