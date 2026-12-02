# Données usine et calibrations

Chaque MW12 doit utiliser ses propres données usine. Les trois radios portent
des paramètres de puissance, de compensation et des MAC propres à l'appareil.
Une calibration récupérée sur une autre borne ne constitue pas un remplacement.

Le convertisseur accepte une sauvegarde NOR de 16 Mio ou la partition CFG de
64 Kio située à `0xfe0000`. Il vérifie le CRC32 constructeur après neutralisation
de la fin ECC `0xf400–0xffff`, puis sélectionne uniquement les champs RF reconnus.
Les mots de passe et autres paramètres du firmware Tenda ne sont pas exportés.

Placer la sauvegarde dans un dossier privé, définir `BACKUP_FILE`, puis :

```sh
python3 scripts/extract_calibration.py \
  --backup "$BACKUP_FILE" \
  --output private/factory-calibration
```

Le dossier de sortie doit être nouveau. Les trois fichiers sont créés en mode
`0600`, sous un dossier `0700` :

- `tenda-mw12-8192fu-cal.bin` : format USB `MW12RF01`, 118 octets.
- `tenda-mw12-pcie0-cal.bin` : format PCIe `MW12PC01`, 2 384 octets.
- `tenda-mw12-pcie1-cal.bin` : même format, pour le second port PCIe.

Ces fichiers sont privés, ignorés par Git et interdits par le contrôle de
publication. Ne pas les joindre à une issue ou à une release.

Le format PCIe reproduit la conversion des différences de puissance par paires
décimales du constructeur, la borne de sortie de 177 octets et les extensions à
196 octets attendues par le pilote. Les octets TSSI signés sont conservés.
Le convertisseur refuse les profils scalaires sortant du domaine validé :
RFE3 sur PCIe0, RFE2 sur PCIe1, domaine usine 3, PA de type 0. Une autre révision
matérielle doit être étudiée avant toute émission RF.

La conversion ne charge aucun pilote, ne contacte aucun appareil et ne vérifie
pas le comportement RF. L'intégration automatique de ces données au premier
démarrage de l'image publique reste à réaliser.
