# Construction des composants

Ce dépôt reconstruit les composants du portage. Il ne contient pas encore une
chaîne produisant une image générique complète depuis un clone OpenWrt vierge.
Les contrôleurs de services, l'assemblage initramfs, les métadonnées de mise à
jour et le premier démarrage générique restent à intégrer.

## Versions et dépendances

- Linux 6.18.55, architecture MIPS big endian, configuration du portage RTL9607C.
- Backports mac80211 7.2 et leurs vrais symboles `Module.symvers` ou
  `Module.symvers.tmp`.
- Toolchain OpenWrt MIPS 24kc / musl compatible ; les constructions de référence
  utilisent GCC 14.4.0.
- Python 3.10 ou supérieur, Git, make, Perl et un compilateur C hôte.

Les révisions et empreintes sont dans `sources.lock.json`. Changer le noyau,
ses options ou les backports impose une nouvelle qualification ABI et matérielle.
Les empreintes historiques de modules ne sont pas une promesse de reproduction
binaire : les chemins de compilation et les informations de debug peuvent changer.

## Reconstruire les sources PCIe

Obtenir la révision publique du dépôt GP3000 indiquée dans `sources.lock.json`.
Le sous-dossier `rtl8192cd` doit contenir les fichiers originaux de cette révision.
Définir `VENDOR_DRIVER` vers ce sous-dossier, puis :

```sh
python3 scripts/prepare_pcie.py \
  --vendor-tree "$VENDOR_DRIVER" \
  --output /tmp/mw12-low5-source \
  --profile low5
```

Le script vérifie les empreintes de tous les fichiers de la base importée,
applique le correctif et vérifie chaque fichier modifié. Il ne modifie pas
l'entrée. Avec un clone Git complet, l'alternative `--vendor "$VENDOR_REPO"`
utilise directement le commit figé ; un clone partiel peut nécessiter un accès
réseau pour matérialiser ses objets manquants.

Le profil `low5` contient le pilote de la radio basse 5 GHz utilisé dans les
images de référence, avec remontée des probes. `high5` reconstruit un profil
distinct pour la radio haute et ses contraintes DFS ; sa présence ne vaut pas
qualification matérielle de cette variante.

## Compiler

Préparer les variables suivantes vers ses propres dépendances : `KERNEL_DIR`,
`BACKPORTS_DIR`, `CROSS_COMPILE` et `STAGING_DIR`. `CROSS_COMPILE` désigne le
préfixe absolu de la toolchain, se terminant par `mips-openwrt-linux-musl-`.
Le noyau doit être une **copie de travail inscriptible** d'un environnement
déjà compilé ; Kbuild peut régénérer des fichiers dans cet environnement.

```sh
python3 scripts/build_modules.py \
  --kernel-dir "$KERNEL_DIR" \
  --backports-dir "$BACKPORTS_DIR" \
  --cross-compile "$CROSS_COMPILE" \
  --staging-dir "$STAGING_DIR" \
  --pcie-source /tmp/mw12-low5-source \
  --output /tmp/mw12-components-252 \
  --usb-block 252 -j 4
```

Tous les dossiers de sortie doivent être nouveaux et les chemins Kbuild sans
espaces. `--usb-block 254` prépare l'autre transport USB, en modifiant uniquement
`writeN_block_size` dans `8192f.c`. Les sources du cœur sont identiques.
Omettre `--pcie-source` permet de compiler uniquement USB et modules de carte.

La commande conserve les logs et un inventaire SHA256 dans son dossier de
sortie. Elle n'installe aucun module et ne construit aucun firmware installable.
Ne pas charger un module isolé sur une image dont le noyau, les symboles,
les calibrations et la supervision n'ont pas été vérifiés ensemble.

## Tests et archive publique

```sh
python3 scripts/test_sources.py
python3 scripts/check_publication.py
python3 scripts/package_sources.py
```

Les tests exécutent les fonctions réelles du pilote USB contre des mocks,
incluant un témoin négatif du défaut GTK, 48 cas de boîte H2C, les limites et
callbacks NOR, le redémarrage et la conversion de données usine synthétiques.
Ils ne remplacent pas un démarrage et un essai radio sur appareil.

L'archive `dist/` contient seulement les fichiers source contrôlés. Les modules,
logs, sauvegardes et calibrations générés restent hors de cette archive.
