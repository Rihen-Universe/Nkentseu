#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexDocument.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LE DOCUMENT D'UNE TEXTURE NODALE, ET SES COMMANDES (15/12/2026)
// =============================================================================
//  Rodolf (15/12) : « nos models d'ia devrons pouvoir la piloter, ajouter, retirer,
//  modifier, corriger, bref la totale. »
//
//  UNE SEULE PORTE : `Executer(ligne)`. Un geste de l'interface, une ligne tapee et
//  une reponse d'IA passent par elle ; rien d'autre ne modifie le graphe. Une
//  commande refusee ne change RIEN et dit pourquoi, et ce qui est permis.
//
//  LE FICHIER EST LA MEME LANGUE : `.nktexg` est la suite de commandes qui refait le
//  graphe. Un modele qui sait lire un document sait donc en ecrire un.
//
//      titre "Lin ecru"
//      tuile 0.12
//      ajouter tissage fils fils_x=96 fils_y=96
//      ajouter rampe teinte arrets="0 #8d7f68; 1 #d9cdb4"
//      ajouter sortie sortie rugosite=0.9
//      relier fils.hauteur -> teinte.entree
//      relier teinte.couleur -> sortie.couleur
//
//  ANNULER rend une COPIE ENTIERE de l'etat d'avant (identites des noeuds comprises).
//  Un LOT (une demande a l'IA) compte pour un seul cran.
// =============================================================================

#include "NKTexture/NkTexGraphe.h"

namespace nkentseu {
	namespace textures {

		class NkTexDocument;

		/**
		 * @brief UNE COUCHE : une matiere posee par-dessus (rouille, mousse, rayures, briques). Le
		 * verbe « couche » s'ecrit en commandes ordinaires : le graphe reste modifiable.
		 * @ingroup NKTexture
		 */
		struct NkTexCouche {
				NkString nom, motif = NkString("taches");
				float32 couleur[3] = {0.f, 0.f, 0.f};
				bool aCouleur = false;
				float32 quantite = 0.3f; ///< la part couverte, mesuree sur le motif (quantile)
				float32 echelle = 0.f;	 ///< 0 : celle du motif
				float32 opacite = 1.f;
				float32 rugosite = -1.f, metal = -1.f; ///< negatif : la carte n'est pas touchee
				float32 relief = 0.f;				   ///< -1..1, en part de la hauteur
				bool aRelief = false;
				int32 graine = -1; ///< -1 : tiree du nombre de noeuds
				NkString matiere;  ///< un modele de la bibliotheque : la couche est CETTE matiere (lierre : feuillage)
		};
		/**
		 * @brief Les motifs d'une couche : « taches|rayures|... », pour les refus, l'interface et l'IA.
		 * @return La liste des motifs, separes par « | ».
		 */
		const char *NkTexCoucheMotifs();
		/**
		 * @brief Combien de motifs ont ete mesures pour leur quantite : une mesure retenue ne se refait pas.
		 * @return Le nombre de mesures retenues jusqu'ici.
		 */
		uint32 NkTexCoucheMesures();
		/**
		 * @brief Le motif que ce mot designe (« tache » -> « taches »), ou nullptr.
		 * @param mot Le mot a lire.
		 * @return La cle du motif, ou nullptr si le mot n'en designe aucun.
		 */
		const char *NkTexCoucheMotif(const char *mot);
		/**
		 * @brief Les commandes qui posent la couche sur `d`. Faux : refus motive dans `rep`.
		 * @param d Le document sur lequel la couche se pose (il n'est pas modifie).
		 * @param c La couche ; elle doit changer au moins une chose (couleur, rugosite, metal, relief ou matiere).
		 * @param lignes Recoit les commandes, ajoutees a la suite.
		 * @param rep Recoit le refus, ajoute a la suite.
		 * @return false si le motif est inconnu ou si la couche ne change rien ; true sinon.
		 */
		bool NkTexCoucheTexte(const NkTexDocument &d, const NkTexCouche &c, NkString &lignes, NkString &rep);

		/**
		 * @brief Les commandes d'un MASQUE de calque sous le nom `nom` : un motif de couche, ou « relief » (les hauts),
		 * « occlusion » (les creux larges). `hauteur`, `occlusion` : ce qu'il y a dessous (« noeud.prise », ou vide).
		 * `valeur` : la prise qui porte le masque ; vide : tout est couvert.
		 * @param d Le document (il n'est pas modifie).
		 * @param nom Le nom du masque ; ses noeuds en portent le prefixe.
		 * @param motif Un motif de couche, « relief » ou « occlusion ».
		 * @param quantite La part couverte, de 0 a 1.
		 * @param echelle L'echelle du motif ; 0 ou moins : celle du motif.
		 * @param graine La graine des bruits.
		 * @param hauteur Le relief du dessous (« noeud.prise »), ou une chaine vide.
		 * @param occlusion L'occlusion du dessous (« noeud.prise »), ou une chaine vide.
		 * @param lignes Recoit les commandes, ajoutees a la suite.
		 * @param valeur Recoit la prise qui porte le masque ; vide : tout est couvert.
		 * @param rep Recoit le refus, ajoute a la suite.
		 * @return false si le motif est inconnu, ou si « relief » (ou « occlusion » sans occlusion dessous)
		 *         n'a aucun relief a lire ; true sinon.
		 */
		bool NkTexMasqueTexte(const NkTexDocument &d, const char *nom, const char *motif, float32 quantite, float32 echelle, int32 graine,
							  const char *hauteur, const char *occlusion, NkString &lignes, NkString &valeur, NkString &rep);

		/**
		 * @brief Ce que l'application prete au document (facultatif).
		 * @ingroup NKTexture
		 */
		struct NkTexHote {
				void *donnees = nullptr;
				/**
				 * @brief Pose la matiere sur l'objet nomme (vide : l'objet choisi). `reponse` dit quoi, ou pourquoi non.
				 */
				bool (*Appliquer)(void *d, NkTexDocument &doc, const char *objet, NkString &reponse) = nullptr;
		};

		/**
		 * @brief Le document d'une texture nodale : son graphe, son titre, sa tuile, et l'historique
		 * d'annulation. Executer est la seule porte qui le modifie.
		 * @note Le langage des commandes et le format .nktexg sont decrits en tete de ce fichier.
		 * @ingroup NKTexture
		 */
		class NkTexDocument {
			public:
				/**
				 * @brief Un document neuf : une sortie, rien d'autre, et un historique vide.
				 */
				NkTexDocument();
				/**
				 * @brief Remet un graphe neuf : titre « Texture », une seule sortie. L'historique n'est pas touche.
				 */
				void Nouveau();
				/**
				 * @brief L'etat d'un autre document, sans son historique : une copie de travail, pour un autre fil. Au bit pres : un
				 * document ecrit puis relu peut bouger d'un dernier chiffre.
				 * @param d Le document dont l'etat est copie.
				 */
				void Reprendre(const NkTexDocument &d) {
					mE = d.mE;
					++mVersion;
				}

				/**
				 * @brief LA PORTE. `reponse` : le resultat, ou le refus motive. Une ligne vide ou un
				 * commentaire (#) est acceptee et ne fait rien.
				 * @param ligne Une commande, du verbe a ses arguments.
				 * @param reponse Recoit (apres avoir ete videe) le resultat, ou le refus et ce qui est permis.
				 * @return true si la commande est acceptee ; false si elle est refusee, et l'etat d'avant revient en entier.
				 */
				bool Executer(const char *ligne, NkString &reponse);

				/**
				 * @brief Un texte de plusieurs lignes, en UN lot. Rend le nombre de refus ; chaque refus
				 * est situe (« ligne 3 : ... »). `toutOuRien` : au premier refus, l'etat d'avant revient.
				 * @param texte Les commandes, une par ligne.
				 * @param reponse Recoit (apres avoir ete videe) les refus, un par ligne.
				 * @param toutOuRien Vrai : au premier refus, l'etat d'avant le lot revient et la lecture s'arrete.
				 * @param outFaites Si non nul, recoit le nombre de lignes acceptees qui ont repondu quelque chose.
				 * @return Le nombre de refus ; 0 : tout est passe.
				 */
				uint32 ExecuterTexte(const char *texte, NkString &reponse, bool toutOuRien = false, uint32 *outFaites = nullptr);

				/**
				 * @brief Ouvre un lot : les commandes jusqu'a FermerLot comptent pour un seul cran d'annulation.
				 * Les lots s'emboitent ; seul le plus exterieur compte.
				 */
				void OuvrirLot();
				/**
				 * @brief Ferme le lot ouvert par OuvrirLot ; si le plus exterieur a change le document, il devient un cran.
				 */
				void FermerLot();

				/**
				 * @brief UN CHANTIER (16/12/2026) : l'assistant travaille en plusieurs étapes, et chacune peut être
				 * défaite seule (il se corrige). « ChantierAgit(true) » ouvre la main de l'assistant,
				 * « ChantierAgit(false) » la ferme ; FermerChantier fond SES étapes en UN seul cran. Un geste de
				 * l'utilisateur fait au milieu garde le sien.
				 */
				void OuvrirChantier();
				/**
				 * @brief Dit si les commandes qui suivent sont celles de l'assistant (elles appartiennent au chantier)
				 * ou celles de l'utilisateur. Sans chantier ouvert, rien.
				 * @param oui true : la main est a l'assistant ; false : a l'utilisateur.
				 */
				void ChantierAgit(bool oui) {
					mAgit = oui && mChantier != 0;
				}
				/**
				 * @brief Ferme le chantier : ses etapes se fondent en un seul cran, et ce qu'il a essaye puis rejete
				 * ne se retablit pas. Sans chantier ouvert, rien.
				 */
				void FermerChantier();
				/**
				 * @brief Un chantier est-il ouvert ?
				 * @return true entre OuvrirChantier et FermerChantier.
				 */
				bool EnChantier() const {
					return mChantier != 0;
				}
				/**
				 * @brief Revient au cran d'avant ; pendant un lot, defait le lot en cours.
				 * @return true si quelque chose a ete defait ; false sinon.
				 */
				bool Annuler();
				/**
				 * @brief Refait le dernier cran annule.
				 * @return false pendant un lot ou s'il n'y a rien a retablir ; true sinon.
				 */
				bool Retablir();
				/**
				 * @brief Le nombre de crans que l'on peut annuler.
				 * @return Ce nombre.
				 */
				uint32 NbAnnuler() const {
					return (uint32)mPasse.Size();
				}
				/**
				 * @brief Le nombre de crans que l'on peut retablir.
				 * @return Ce nombre.
				 */
				uint32 NbRetablir() const {
					return (uint32)mFutur.Size();
				}

				/**
				 * @brief Le texte du document. `positions` : avec les « placer » (le fichier) ; sans, la
				 * version courte qu'on donne a une IA.
				 * @param out Recoit le texte (apres avoir ete vide).
				 * @param positions Vrai : la version fichier, avec son en-tete et les « placer » ; faux : la version courte.
				 */
				void Ecrire(NkString &out, bool positions = true) const;
				/**
				 * @brief Remplace le document (annulable). Au premier refus, rien ne change.
				 * @param texte Le document, en commandes (le format .nktexg).
				 * @param erreur Si non nul, recoit les refus quand la lecture echoue.
				 * @return true si tout le texte est passe ; false sinon, et le document n'a pas change.
				 */
				bool Lire(const char *texte, NkString *erreur = nullptr);

				/**
				 * @brief Le graphe de la matiere, en lecture : seul Executer le modifie.
				 * @return Le graphe courant.
				 */
				const graph::NkNodeGraph &Graphe() const {
					return mE.g;
				}
				/**
				 * @brief Le titre de la matiere.
				 * @return Le titre (« Texture » pour un document neuf).
				 */
				const NkString &Titre() const {
					return mE.titre;
				}
				/**
				 * @brief La taille de calcul voulue par le document, en pixels.
				 * @return Le cote des cartes (1024 par defaut).
				 */
				int32 Taille() const {
					return mE.taille;
				}
				/**
				 * @brief La taille d'une tuile de la matiere, en metres.
				 * @return La tuile (1 par defaut).
				 */
				float32 Tuile() const {
					return mE.tuile;
				}
				/**
				 * @brief Monte a chaque changement (l'apercu se recalcule quand il bouge).
				 * @return Le numero de version courant.
				 */
				uint32 Version() const {
					return mVersion;
				}
				/**
				 * @brief Le noeud vivant qui porte ce nom.
				 * @param nom Le nom du noeud.
				 * @return Son identifiant, ou NK_NODE_INVALID s'il est absent.
				 */
				graph::NkNodeId Trouve(const char *nom) const;
				/**
				 * @brief Le noeud qui donne sa couleur a la MATIERE, sous ses couches : une rampe, ou (si `rampe`
				 * est faux) une couleur unie. NK_NODE_INVALID : aucun.
				 * @param rampe Vrai : seule une rampe convient ; faux : une rampe ou un noeud uniforme.
				 * @return Le noeud trouve en remontant de la sortie, ou NK_NODE_INVALID.
				 */
				graph::NkNodeId NoeudCouleur(bool rampe = false) const;

				/**
				 * @brief Calcule les cartes (memoire par noeud gardee d'un appel a l'autre).
				 * @param taille Le cote des cartes, en pixels (16 a 4096).
				 * @param out Recoit les cartes.
				 * @param erreur Si non nul, recoit la raison d'un refus.
				 * @param tout Vrai : calcule aussi les noeuds que la sortie ne lit pas.
				 * @return Le resultat de NkTexCalcul::Calculer.
				 */
				bool Calculer(int32 taille, NkTexCartes &out, NkString *erreur = nullptr, bool tout = false);
				/**
				 * @brief Ecrit les quatre cartes en PNG et le document `.nktexg` dans `dossier`.
				 * Rien n'a change depuis le dernier export au meme endroit : les fichiers sont la, il ne refait rien.
				 * @param dossier Le dossier ; les fichiers y portent le nom du titre (« titre_couleur.png », « titre.nktexg »).
				 * @param taille Le cote des cartes, en pixels.
				 * @param reponse Recoit (apres avoir ete videe) ce qui a ete ecrit, ou l'erreur.
				 * @return false si le calcul ou une ecriture echoue ; true sinon.
				 */
				bool Exporter(const char *dossier, int32 taille, NkString &reponse);
				/**
				 * @brief Le dernier export : sa version, sa taille, son chemin de base et sa reponse, pour ne pas le refaire.
				 */
				struct Export {
						uint32 version = 0;
						int32 taille = 0;
						NkString base, reponse;
						bool cuit = false; ///< l'application a fait les siens a partir de ceux-la
				};
				Export exporte;

				NkTexHote hote;
				NkTexCalcul calcul;

			private:
				struct Etat {
						graph::NkNodeGraph g;
						NkString titre;
						int32 taille = 1024;
						float32 tuile = 1.f;
						uint32 numero = 0;	 ///< l'identité de cet état dans l'historique
						uint32 chantier = 0; ///< le chantier qui l'a produit (0 : la main de l'utilisateur)
				};
				/**
				 * @brief Un état neuf : il reçoit son numéro, et le chantier en cours s'il est de lui.
				 */
				void Numeroter();
				struct Mots;

				graph::NkNodeId AjouterNoeud(const NkTexNature &nat, const char *nom);
				bool PoserReglage(graph::NkNodeId n, const char *nom, const char *valeur, NkString &rep);
				bool Relier(const char *de, const char *vers, NkString &rep);
				/**
				 * @brief Les prises d'image du noeud, telles que sa propriete les dit : les fils de celles qui restent sont gardes.
				 */
				void PoserPrises(graph::NkNodeId n, const char *prises);
				/**
				 * @brief Ouvre la prise d'image d'un reglage (deja ouverte : rien ne change).
				 */
				bool OuvrirPrise(graph::NkNodeId n, const char *reglage, NkString &rep);
				bool Verbe(const NkString &verbe, Mots &m, NkString &rep, bool &change);
				/**
				 * @brief `seul` : un noeud (« regler fils taille=2 ») ; sinon toute la matiere.
				 */
				bool Variante(Mots &m, NkString &rep, graph::NkNodeId seul = graph::NK_NODE_INVALID);
				bool Palette(Mots &m, NkString &rep);
				bool Couche(Mots &m, NkString &rep);
				/**
				 * @brief Le verbe « pile » (NkTexPile.cpp) : les calques, lus et ecrits dans les noeuds.
				 */
				bool Empiler(const NkVector<NkString> &nu, const NkVector<NkString> &cle, const NkVector<NkString> &valeur, NkString &rep, bool &change);
				friend struct NkTexPileMain;
				/**
				 * @brief Retire un noeud et RECOUD : ce qui l'alimentait alimente ceux qui le lisaient.
				 */
				void Recoudre(graph::NkNodeId n, NkString &rep);
				void RangerNeufs();
			public:
				/**
				 * @brief Ecarte les rangees d'un fichier d'avant les reglages sur les noeuds. Vrai : des noeuds ont bouge.
				 * @return true si des noeuds ont bouge.
				 */
				bool Desserrer();
			private:
				bool Mesurer(const char *quoi, NkString &rep);
				void Ranger();
				graph::NkNodeId Exiger(const char *nom, NkString &rep) const;

				Etat mE, mAvantLot;
				NkVector<Etat> mPasse, mFutur;
				uint32 mLot = 0;
				bool mLotChange = false;
				bool mRelit = false; ///< un fichier se relit : un reglage inconnu se garde (NK_TP_INCONNUS) au lieu d'etre refuse
				uint32 mVersion = 1;
				Etat mDebut; ///< l'état d'avant le chantier
				uint32 mNumero = 0, mChantier = 0, mChantiers = 0;
				bool mAgit = false;
		};

		/**
		 * @brief CONTRE-EPREUVE des bancs : vrai, un chantier fermé garde toutes ses étapes (autant de Ctrl+Z).
		 * @param actif true pour garder les etapes, false pour revenir au fonctionnement normal.
		 */
		void NkTexMutationChantier(bool actif);

		/**
		 * @brief Le verbe qu'une personne ou un modele voulait dire (« supprimer » -> « retirer ») ;
		 * nullptr : ce mot n'est pas un verbe.
		 * @param mot Le mot a lire ; il est normalise.
		 * @return Le verbe du langage des commandes, ou nullptr.
		 */
		const char *NkTexVerbe(const char *mot);

		/**
		 * @brief Le catalogue, pour une IA : une ligne par type de noeud (son aide, ses entrees, ses sorties,
		 * ses reglages et leurs defauts). La fiche d'un seul type est NkTexFiche.
		 * @param out Recoit le catalogue, ajoute a la suite.
		 */
		void NkTexCatalogueTexte(NkString &out);
		/**
		 * @brief La fiche d'un type de noeud : son aide, ses entrees, ses sorties et ce qu'attend chaque reglage.
		 * @param type La cle ou un synonyme du type.
		 * @param out Recoit la fiche, ou le refus, ajoute a la suite.
		 * @return false si le type est inconnu ; true sinon.
		 */
		bool NkTexFiche(const char *type, NkString &out);

		/**
		 * @brief Ecrit une image du graphe en PNG (couleur : encodee en sRGB si `srgb`).
		 * `opacite` (de la meme taille) devient la transparence de l'image ; nulle ou vide : tout est plein.
		 * @param im L'image a ecrire.
		 * @param chemin Le chemin du fichier PNG.
		 * @param srgb Vrai : les canaux sont encodes en sRGB.
		 * @param opacite Une image grise de la meme taille, ou nullptr.
		 * @return false si l'image ne se cree pas ou si l'ecriture echoue ; true sinon.
		 */
		bool NkTexEcrirePNG(const NkTexImage &im, const char *chemin, bool srgb, const NkTexImage *opacite = nullptr);

		/**
		 * @brief Un nombre au plus court, relu a l'identique par NkTexLireNombre.
		 * @param v Le nombre.
		 * @return Le texte le plus court (de 0 a 9 decimales) qui se relit a l'identique ; « -0 » s'ecrit « 0 ».
		 */
		NkString NkTexEcrireNombre(float32 v);
		/**
		 * @brief Lit un nombre : un signe, des chiffres, un point ou une virgule, et un « % » final qui divise par 100.
		 * @param s Le texte ; les espaces de tete sont sautees, rien ne doit suivre le nombre.
		 * @param out Recoit le nombre ; intact en cas d'echec.
		 * @return true si tout le texte est un nombre ; false sinon.
		 */
		bool NkTexLireNombre(const char *s, float32 &out);

		// ── LA BIBLIOTHEQUE DE DEPART (NkTexModeles.cpp) ─────────────────────────
		/**
		 * @brief Un modele de la bibliotheque de depart : sa cle, son titre, ses mots cles et son document.
		 * @ingroup NKTexture
		 */
		struct NkTexModele {
				const char *cle;	  ///< « bois »
				const char *titre;
				const char *motsCles; ///< « parquet|planche|chene » : pour choisir d'apres une phrase
				const char *texte;	  ///< le document
		};
		/**
		 * @brief Le nombre de modeles de la bibliotheque.
		 * @return Ce nombre.
		 */
		uint32 NkTexModeleCount();
		/**
		 * @brief Un modele de la bibliotheque, par son rang.
		 * @param i Son rang ; hors bornes, le premier modele est rendu.
		 * @return Le modele.
		 */
		const NkTexModele &NkTexModeleAt(uint32 i);
		/**
		 * @brief Un modele par sa cle, ou par un de ses mots cles (« parquet » mene au bois).
		 * @param cle La cle ou le mot ; il est normalise.
		 * @return Le modele, ou nullptr.
		 */
		const NkTexModele *NkTexTrouveModele(const char *cle);

		/**
		 * @brief « COMMENT C'EST FAIT » (NkTexExemples.cpp) : les commandes qui refont un motif pret avec les seuls elements de
		 * base. Le dernier noeud s'appelle « refait ». nullptr : pas encore ecrit pour ce motif.
		 * @param cle La cle du motif.
		 * @return Les commandes, ou nullptr.
		 */
		const char *NkTexCommentCestFait(const char *cle);
		/**
		 * @brief Les memes commandes, avec des noms libres dans `d` (la commande « refaire nom »). `dernier` : le noeud a regarder.
		 * @param d Le document ou les commandes seront jouees (pour choisir des noms libres).
		 * @param cle La cle du motif.
		 * @param dernier Recoit le nom du dernier noeud (« refait » suivi du suffixe).
		 * @return Les commandes renommees ; vide si le motif n'a pas de recette.
		 */
		NkString NkTexRefaireTexte(const NkTexDocument &d, const char *cle, NkString &dernier);

	} // namespace textures
} // namespace nkentseu
