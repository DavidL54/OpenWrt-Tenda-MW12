# Matériel et flash

La carte étudiée utilise un RTL9607C à 900 MHz, 256 Mio de RAM et une NOR SPI
de 16 Mio. Les radios sont une RTL8192FU USB en 2,4 GHz et deux RTL8812FE PCIe
en 5 GHz. La console de développement utilise 115200 bauds, 8N1.

| Zone NOR | Utilisation dans les images de développement |
|---|---|
| `0x000000–0x04ffff` | U-Boot, environnement et BSP ; protégés |
| `0x050000–0xe8ffff` | Enveloppe Tenda, noyau et initramfs |
| `0xe90000–0xe9ffff` | Journal de configuration, slot 0 |
| `0xea0000–0xeaffff` | Journal de configuration, slot 1 |
| `0xeb0000–0xffffff` | LOG/CFM/CFG et données usine ; protégés |

Cette carte est celle du format de développement. Les slots de configuration
ne doivent pas être supposés libres dans un firmware Tenda quelconque.

Le pilote NOR contient une seconde barrière dans ses callbacks : une mutation
doit rester entièrement dans une région permise. Les tests parcourent chaque
adresse, les limites, les débordements, les protections et les erreurs de
programmation/relecture. Le pilote ne désactive pas les protections du composant.
Les identifiants NOR pris en charge sont W25Q128 (`ef4018`) et BH25Q128 (`684018`).

Le stockage ne fournit pas deux banques de firmware. Une coupure pendant une
écriture peut nécessiter une récupération physique. Aucun flasheur générique
ou parcours de récupération universel n'est fourni ici.

La garde DMA est exécutée avant le transfert U-Boot vers Linux pour arrêter
l'activité du GMAC. Le gestionnaire de redémarrage natif n'écrit pas de registre
au chargement ; il enregistre le callback utilisé lors du redémarrage du noyau.

Les correctifs de noyau sont des éléments d'intégration séparés. Le patch du
tagger DSA et celui NAPI visent leurs bases de développement respectives ; ils
ne constituent pas une série automatiquement applicable à un noyau vierge.
