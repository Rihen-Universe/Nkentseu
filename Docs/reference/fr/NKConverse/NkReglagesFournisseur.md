---
classe: NkReglagesFournisseur
---
# NkReglagesFournisseur

<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## Description

**`NkIaAppliquerMagasin`** (fonction libre de NkConverseFournisseurs.h).

Pose le modele par defaut du MAGASIN dans les fournisseurs lus (Rodolf, 19/12 : Ilyana « par defaut dans tout
nos applications »). Rien ne casse :
- pas de defaut dans le magasin : rien ne change (l'application garde son modele) ;
- un defaut servi par Ollama (moteur = ollama) : il devient le modele d'un fournisseur Ollama LOCAL qui n'en
avait pas choisi ; un modele choisi par l'utilisateur n'est jamais remplace ;
- un defaut de NOTRE moteur (Ilyana) : le fournisseur « nos-modeles » (protocole d'Ollama, adresse du service)
est ajoute ou mis a jour ; (19/12, ilyana-partout-2) service arrete MAIS commande NKIa trouvee
(NkIaCommandeNKIa) : le meme fournisseur passe par NKIa en processus (le repli, NK_PROCESSUS) ;
il devient ACTIF seulement si le service tourne (ou le repli existe) ET que l'actif etait local (ou
vide) : un choix distant (Claude, cle) n'est jamais remplace. Service arrete : un actif « nos-modeles »
revient a « ollama-local ».
Contre-epreuve du banc : NK_IA_MAGASIN_MUTATION=magasin-ignore.

**`NkIaIsolerMagasin`** (fonction libre de NkConverseFournisseurs.h).

(19/12/2026, ilyana-partout-2) L'ISOLEMENT DES BANCS. Un banc lit ses réglages dans un dossier à lui
(NK_IA_DOSSIER, ou le dossier qu'il passe à NkIaLireReglages) ; sans cette règle il aurait vu le magasin
RÉEL de la machine (Ilyana, son service), et un banc qui compte ses fournisseurs aurait rougi le jour où
Ilyana y entre. Règle : un dossier de réglages qui n'est pas celui de l'utilisateur, et pas de NK_IA_MODELES
=> le magasin de l'utilisateur devient `<dossier>/modeles`, JETABLE, pour tout le processus (NK_IA_MODELES
est posé), et NK_IA_MODELES_PLUS, NK_IA_MODELE, NK_IA_SERVICE sont vidés. Un NK_IA_MODELES déjà posé (un banc
qui prépare son magasin) est respecté. Nos applications, elles, lisent le dossier de l'utilisateur : rien ne
change pour elles. Contre-épreuve : NK_IA_MAGASIN_MUTATION=sans-isolement.
