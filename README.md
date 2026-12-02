# OpenWrt pour Tenda Nova MW12

Portage communautaire expérimental du **Tenda Nova MW12**, cible
`realtek/rtl960x`, SoC **RTL9607C**, Linux **6.18.55** et backports Wi-Fi **7.2**.

**État au 2 décembre 2026 : sources préparées pour publication. Aucune image
générique installable n'est fournie.** La génération interne GTK011 a démarré
et passé les contrôles d'installation sur six appareils avec des images
personnalisées. Cela ne qualifie pas encore un firmware utilisable directement
sur un autre MW12. Ce dépôt n'est pas une distribution officielle OpenWrt.

Les sources permettent de reconstruire les composants radio et les modules
de carte. La création complète d'une image générique reste à intégrer et à
tester. Les images individuelles, sauvegardes flash et configurations du réseau
de développement sont exclues.

## Fonctionnement observé

| Fonction | Résultat dans les images de développement |
|---|---|
| Démarrage depuis la NOR, console UART | Vérifiés |
| Ethernet Gigabit, pont et accès Internet via un routeur existant | Vérifiés |
| Wi-Fi 2,4 GHz RTL8192FU, AP WPA2 | Vérifié ; pilote USB avec correctif GTK011 |
| Wi-Fi 5 GHz RTL8812FE, AP et transport entre bornes | Vérifiés dans les profils personnalisés |
| LED d'état, configuration persistante, mise à jour contrôlée | Vérifiées dans les images individuelles |
| Stabilité prolongée de GTK011 et incidents DHCP | Encore à qualifier ; causalité non démontrée |
| Itinérance, performances et récupération de toutes les situations | Qualification incomplète |
| Image publique générique, installation depuis l'interface Tenda, LuCI | Non fournis par ce dépôt |

Les anciens débits de laboratoire ne constituent pas une garantie de performance.
Le profil radio `high5` est une variante expérimentale distincte ; les résultats
des six installations GTK011 ne le qualifient pas séparément.

## Contenu

- `drivers/rtl8xxxu/` : source complète du pilote USB GTK011, profil de transport
  252 octets ; le constructeur de modules permet aussi le profil 254 octets.
- `patches/pcie/` : profils `low5` et `high5`, reconstruits depuis la même
  révision publique du pilote Realtek, avec empreintes des fichiers modifiés.
- `drivers/board/` : contrôleur NOR, politique des zones modifiables, LED et
  gestionnaire natif de redémarrage.
- `patches/kernel/` et `boot/` : PHY PCIe, Ethernet, garde DMA et décompression.
- `openwrt/` : premier profil UART de carte, conservé comme point de départ.
  Ethernet y est désactivé tant que l'identité propre à la carte n'est pas
  extraite ; ce profil n'est pas l'image fonctionnelle GTK011 complète.
- `scripts/` et `tests/` : préparation des sources, compilation des composants,
  conversion privée des calibrations, tests et contrôle de publication.
- `sources.lock.json` : révisions amont et empreintes des entrées.

## Vérifier et reconstruire

Les tests hôte utilisent Python 3, Git et un compilateur C :

```sh
python3 scripts/test_sources.py
python3 scripts/check_publication.py
```

Les deux profils USB et les deux profils PCIe ont été recompilés localement
avec les modules de carte. Les tests hôte et le contrôle de publication passent.
Le [bilan de validation](docs/VALIDATION.json) précise leurs limites.

La compilation croisée exige un environnement OpenWrt déjà préparé pour le
noyau et les backports indiqués. Elle produit des modules, sans les charger :
voir [la procédure de construction](docs/BUILD.md).

Les calibrations se créent localement depuis **la sauvegarde du MW12 concerné**,
dans un dossier privé. Elles contiennent notamment les MAC et les réglages RF
propres à l'appareil : voir [les données usine](docs/CALIBRATION.md).

## Installation et publication

Il n'existe actuellement aucun fichier `.bin` public à installer. Les anciennes
images individuelles portent une identité, des clés et une configuration propres
à leur appareil ; elles ne doivent pas être utilisées pour un autre MW12.

Le plan pour obtenir une image générique et son état de validation sont décrits
dans [la préparation d'une version installable](docs/RELEASE.md). Les limites
réelles du stockage flash sont décrites dans [la carte matérielle](docs/HARDWARE.md).

Le dépôt est exporté à partir d'une sélection explicite de sources. Les noms de
réseau personnels, mots de passe, clés SSH, identifiants de clients, journaux de
trafic, sauvegardes et calibrations individuelles sont exclus. Les mentions
d'attribution des auteurs amont sont conservées conformément à leurs licences.

## Licence

Le pilote USB et les composants dérivés de Linux/OpenWrt restent sous leurs
licences d'origine, principalement **GPL-2.0-only**. Les nouveaux outils sont
également proposés sous GPL-2.0-only. Le DTS conserve sa double licence
GPL-2.0-or-later / MIT. Les mentions de chaque fichier prévalent.

Voir [LICENSE](LICENSE), [LICENSES](LICENSES/) et [les attributions](NOTICE).
