# Préparation d'une version installable

## État de cette préparation

Il s'agit d'une **préversion des sources**, avec reconstruction des composants,
et non d'une image universelle à flasher. Les six démarrages GTK011 consignés
le 1er décembre 2026 concernent des images individuelles et ne constituent pas
un essai de l'archive publique.

Les preuves brutes restent privées : elles contiennent des identités d'appareil,
des configurations et des informations réseau. Leur synthèse est donnée dans
le README, sans publication de leurs contenus.

## Travail nécessaire pour le firmware générique

1. Intégrer la cible complète au build OpenWrt : noyau, DTS, initramfs, modules,
   firmwares radio redistribuables et services. Figer aussi les feeds et options
   nécessaires, puis reconstruire depuis un environnement propre.
2. Lire l'identité et les calibrations de l'appareil cible au premier démarrage,
   sans importer de MAC, clé SSH, clé Wi-Fi ou identité de borne d'un donneur.
   Le premier profil UART du dépôt désactive Ethernet pour cette raison.
3. Créer une configuration initiale générique, les clés hôte localement et un
   parcours de configuration Wi-Fi propre à chaque installation. Les outils de
   supervision et de mise à jour doivent accepter ces nouvelles identités.
4. Adapter et qualifier les métadonnées d'upgrade, la conservation de
   configuration et le format initial depuis Tenda. Le dépôt ne fournit pas
   actuellement l'outil d'upgrade complet ni un fichier utilisable dans LuCI.
5. Tester une image fraîche sur matériel : démarrage UART/RAM, Ethernet,
   association et trafic WPA2 sur les bandes, perte de liaison, redémarrage,
   conservation des données usine, mise à jour et récupération. Vérifier
   séparément les profils USB 252/254 et la radio haute avec DFS.
6. Vérifier les licences de chaque firmware radio ajouté, les sources
   correspondantes, l'absence de données personnelles dans l'image décompressée
   et dans les métadonnées de compilation. Publier ensuite les empreintes et
   les résultats propres à cette image.

Ces étapes ne sont pas marquées accomplies par des tests de composants hôte.
La version GTK011 corrige la durée de vie du sélecteur GTK et le contrôle de
boîte H2C ; elle ne démontre pas à elle seule une résolution des incidents DHCP
ou de toutes les pertes de connectivité observées.

## Confidentialité du dépôt

L'export utilise une sélection explicite de code et reconstruit les patchs depuis
les sources publiques. Le contrôle automatique rejette notamment les clés, les
chemins personnels, les IPv4 privées et les fichiers binaires sensibles. Une
revue des identifiants du réseau d'origine complète cette recherche ; une
recherche par motifs seule ne prouve pas l'absence de tout secret imaginable.

Les notices et coordonnées déjà présentes dans les licences des auteurs amont
sont conservées. Aucune identité personnelle du propriétaire n'est ajoutée aux
nouveaux fichiers. L'historique Git initial et le nom du compte hébergeant le
dépôt sont indépendants du contenu source préparé ici.
