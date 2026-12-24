#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexAtelier.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'ATELIER DE TEXTURES, SANS SON ECRAN (16/12/2026). Tout ce qu'un bouton, une souris sur le
// canevas ou une phrase fait a la matiere passe ici, et finit en COMMANDES sur le document :
// l'application (l'espace « Texturing » de NKCraft) ne fait que peindre et appeler.
//
//   NkTexAtelier   la matiere ouverte, la copie que le canevas edite, l'annulation, le fichier,
//                  les couleurs, et la demande ecrite a l'IA.
//   NkTexFabrique  les images, calculees sur un AUTRE fil : l'ecran ne s'arrete jamais.
//
// Aucun dessin, aucune fenetre, aucun reseau : le banc (NkTexGrapheBanc) les joue tels quels.

#include "NKTexture/NkTexEcart.h"
#include "NKTexture/NkTexIA.h"
#include "NKTexture/NkTexPile.h"

#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkThread.h"
// <windows.h> arrive avec les fils et renomme nos methodes : SetProp y est une macro (SetPropA).
#ifdef SetProp
#undef SetProp
#endif
#ifdef GetProp
#undef GetProp
#endif

namespace nkentseu {
	namespace textures {

		/**
		 * @brief Une image prete a montrer : RGBA, huit bits, sRGB.
		 * @ingroup NKTexture
		 */
		struct NkTexPixels {
				int32 w = 0, h = 0;
				NkVector<uint8> px;
				/**
				 * @brief Remplit l'image a montrer depuis une image calculee ; chaque pixel est la moyenne de ceux
				 * qu'il couvre (une reduction par saut ferait scintiller un tissage).
				 * @param im L'image calculee (lineaire) ; invalide, l'image devient vide (w = h = 0).
				 * @param srgb Vrai : les valeurs sont converties en sRGB ; faux : copiees telles quelles.
				 * @param cote Reduite a ce carre si 0 < cote < la taille de `im` ; 0 garde la taille.
				 */
				void De(const NkTexImage &im, bool srgb, int32 cote = 0);
		};

		/**
		 * @brief Une variante a choisir (l'assistant les propose) : un document entier, et son image.
		 * @ingroup NKTexture
		 */
		struct NkTexProposition {
				NkString titre, commandes, document;
				NkTexPixels image;
		};

		/**
		 * @brief L'atelier de textures sans son ecran : la matiere ouverte, la toile que le canevas edite,
		 * l'annulation, le fichier, les couleurs et la demande ecrite a l'IA ; tout finit en commandes sur `doc`.
		 * @note Chaque methode qui agit ecrit `message` et `refus` (voir Dire).
		 * @ingroup NKTexture
		 */
		class NkTexAtelier {
			public:
				NkTexDocument doc;
				graph::NkNodeGraph toile; ///< CE QUE LE CANEVAS EDITE : une copie, jamais le document
				bool ouvert = false;	  ///< faux : l'accueil (choisir un modele ou ecrire une phrase)
				NkString chemin;		  ///< le fichier de la matiere ; vide : jamais enregistree
				NkString message;		  ///< la derniere chose a dire a l'utilisateur
				bool refus = false;		  ///< le message dit un refus

				// ── Commencer ────────────────────────────────────────────────────
				/**
				 * @brief Ouvre un modele de la bibliotheque : il devient la matiere, sans fichier.
				 * @param modele La cle ou le nom du modele (voir NkTexTrouveModele).
				 * @return true si le modele existe et a ete pose ; false sinon (le message dit pourquoi).
				 */
				bool Choisir(const char *modele);
				/**
				 * @brief Ouvre une matiere grise (un noeud uniforme relie a la sortie), a construire noeud par noeud.
				 */
				void Vierge();
				/**
				 * @brief Retour a l'accueil : le geste en cours est lache, la demande a l'IA abandonnee, les variantes
				 * oubliees ; la matiere reste dans l'annulation.
				 */
				void Fermer();

				// ── Modifier ─────────────────────────────────────────────────────
				/**
				 * @brief Joue une commande sur le document ; acceptee, la toile suit.
				 * @param commande Une ligne du langage des commandes (voir NkTexDocument::Executer).
				 * @return true si le document l'a acceptee ; false sinon, et le message dit le refus.
				 */
				bool Jouer(const char *commande);
				/**
				 * @brief Le canevas a change `toile` : son ecart est joue sur le document. Refuse, la toile
				 * redevient celle du document.
				 * @return true si l'ecart est accepte, ou s'il n'y avait rien a jouer ; false s'il est refuse.
				 */
				bool JouerToile();
				/**
				 * @brief Un geste continu (glisser un curseur) : UN cran d'annulation, quel qu'en soit le trajet.
				 */
				void Saisir();
				/**
				 * @brief Fin du geste continu commence par Saisir : le cran d'annulation se ferme. Sans geste en cours, rien.
				 */
				void Lacher();
				/**
				 * @brief Un geste continu est-il en cours ?
				 * @return true entre Saisir et Lacher.
				 */
				bool EnGeste() const {
					return mGeste;
				}
				/**
				 * @brief Change un reglage d'un noeud, par la commande « regler » ; une valeur qui contient une espace
				 * ou un point-virgule est mise entre guillemets.
				 * @param n Le noeud a regler.
				 * @param reglage Le nom du reglage.
				 * @param valeur La valeur, en texte.
				 * @return false si le noeud n'existe pas ou si la commande est refusee ; true sinon.
				 */
				bool Regler(graph::NkNodeId n, const char *reglage, const char *valeur);
				/**
				 * @brief Annule le dernier cran (le geste en cours est d'abord lache).
				 * @return true si un cran a ete annule ; false s'il n'y avait rien a annuler.
				 */
				bool Annuler();
				/**
				 * @brief Retablit le dernier cran annule (le geste en cours est d'abord lache).
				 * @return true si un cran a ete retabli ; false s'il n'y avait rien a retablir.
				 */
				bool Retablir();
				/**
				 * @brief La toile redevient celle du document (apres des commandes jouees sans passer par Jouer).
				 */
				void Suivre();

				// ── Les variantes proposees ──────────────────────────────────────
				NkVector<NkTexProposition> propositions;
				/**
				 * @brief La variante choisie devient la matiere, en un cran.
				 * @param rang Son rang dans `propositions`.
				 * @return false si le rang n'existe pas ou si son document ne se relit pas ; true sinon.
				 */
				bool Prendre(uint32 rang);

				// ── Les couleurs de la matiere (sous ses couches) ────────────────
				/**
				 * @brief Les couleurs de la matiere, sous ses couches : celle du noeud uniforme, ou les arrets de la rampe.
				 * @param out Les couleurs, lineaires ; videe avant d'etre remplie.
				 * @return Le nombre de couleurs ; 0 si la matiere n'a pas de noeud de couleur.
				 */
				uint32 Couleurs(NkVector<NkTexArret> &out) const;
				/**
				 * @brief Change une couleur de la matiere (voir Couleurs), par une commande « regler ».
				 * @param rang Le rang de la couleur, comme Couleurs les rend.
				 * @param lin La couleur neuve, lineaire (rouge, vert, bleu).
				 * @return false si ce rang n'existe pas ou si le reglage est refuse ; true sinon.
				 */
				bool PoserCouleur(uint32 rang, const float32 lin[3]);

				// ── Le fichier ───────────────────────────────────────────────────
				/**
				 * @brief Ecrit la matiere dans un fichier ; il devient le fichier de la matiere.
				 * @param fichier Le chemin du fichier a ecrire.
				 * @return false si le chemin est vide ou si l'ecriture echoue ; true sinon.
				 */
				bool Enregistrer(const char *fichier);
				/**
				 * @brief Lit une matiere depuis un fichier ; les variantes sont oubliees.
				 * @param fichier Le chemin du fichier a lire.
				 * @return false si le fichier n'existe pas, est vide ou n'est pas une matiere ; true sinon.
				 */
				bool Ouvrir(const char *fichier);
				/**
				 * @brief Exporte les cartes de la matiere en images (voir NkTexDocument::Exporter).
				 * @param dossier Le dossier ou ecrire les images.
				 * @param taille Le cote des images, en pixels.
				 * @return true si l'export a reussi ; le message dit ce qui a ete ecrit, ou l'erreur.
				 */
				bool Exporter(const char *dossier, int32 taille);
				/**
				 * @brief La matiere ouverte a-t-elle change depuis le fichier (ou depuis son ouverture) ?
				 * @return true si une matiere est ouverte et que sa version differe de celle du fichier.
				 */
				bool AEnregistrer() const {
					return ouvert && doc.Version() != mVersionFichier;
				}

				// ── La phrase ecrite a l'IA ──────────────────────────────────────
				/**
				 * @brief Commence. Puis l'hote envoie Session().Messages() a un modele et rend sa reponse a
				 * Repondre, tant que celui-ci dit NK_ENCORE ; ou SansModele s'il n'y en a pas.
				 * @param phrase La demande de l'utilisateur ; a l'accueil la session cree, sinon elle choisit seule.
				 */
				void Demander(const char *phrase);
				/**
				 * @brief La session avec le modele de langage, pour l'hote.
				 * @return La session commencee par Demander.
				 */
				const NkTexIASession &Session() const {
					return mIA;
				}
				/**
				 * @brief Une demande attend-elle encore une reponse ?
				 * @return true entre Demander et la fin de la conversation (ou Renoncer).
				 */
				bool EnAttente() const {
					return mAttend;
				}
				/**
				 * @brief Rend a la session la reponse du modele ; a la fin, la copie est posee sur la matiere.
				 * @param reponse Le texte brut du modele.
				 * @return L'etat rendu par NkTexIASession::Recevoir ; NK_ECHEC si aucune demande n'attend.
				 */
				NkTexIAEtat Repondre(const char *reponse);
				/**
				 * @brief Ce que l'atelier sait faire seul de la phrase (couleurs, matieres, usure...).
				 * @return true si les propositions de la phrase ont ete posees sans refus ; false si aucune demande n'attend,
				 *         ou si rien n'a pu etre pose.
				 */
				bool SansModele();
				/**
				 * @brief Abandonne la demande en cours, sans rien poser.
				 */
				void Renoncer() {
					mAttend = false;
				}

				/**
				 * @brief Ce qu'on dit a l'utilisateur, dans la barre.
				 * @param ok Faux : le message dit un refus (`refus` passe a vrai).
				 * @param texte Le message, recopie dans `message`.
				 * @return `ok`, pour qu'une methode puisse finir par « return Dire(...) ».
				 */
				bool Dire(bool ok, const NkString &texte);

			private:

				NkTexIASession mIA;
				NkString mPhrase;
				bool mAttend = false, mGeste = false;
				uint32 mVersionFichier = 0;
		};

		/**
		 * @brief La petite image d'un noeud, montree sur sa carte dans le canevas.
		 * @ingroup NKTexture
		 */
		struct NkTexVignette {
				graph::NkNodeId noeud = graph::NK_NODE_INVALID;
				NkTexPixels im;
		};

		/**
		 * @brief Ce que l'apercu a plat montre : la matiere, une de ses cartes, ou l'image d'un noeud (l'oeil d'un element).
		 * @ingroup NKTexture
		 */
		struct NkTexVoir {
				int32 carte = -1; ///< un canal (NkTexCanal) ; -1 : la matiere
				graph::NkNodeId noeud = graph::NK_NODE_INVALID;
				/**
				 * @brief Deux vues sont egales quand elles montrent la meme carte du meme noeud.
				 * @param v La vue a comparer.
				 * @return true si `carte` et `noeud` sont egaux.
				 */
				bool operator==(const NkTexVoir &v) const {
					return carte == v.carte && noeud == v.noeud;
				}
		};

		/**
		 * @brief UN TYPE DE NOEUD MONTRE PAR LUI-MEME (NkTexExemples.cpp) : le noeud, dans un petit graphe ou il fait ce qu'il sait
		 * faire. Un type sans exemple ecrit en recoit un selon ses prises : un catalogue qui grandit n'a pas de case vide.
		 * @param n Le type de noeud a montrer.
		 * @param d Le document ou l'exemple est construit ; il est vide d'abord.
		 * @param noeud Recoit le noeud a regarder (« vue », ou la sortie pour le type « sortie »).
		 * @return true si l'exemple s'est construit sans refus et que le noeud existe.
		 */
		bool NkTexNatureExemple(const NkTexNature &n, NkTexDocument &d, graph::NkNodeId &noeud);

		/**
		 * @brief Ce que la fabrique rend pour une version du document : l'apercu a plat, la matiere repetee,
		 * l'objet, et avec l'esquisse les vignettes et les cartes.
		 * @ingroup NKTexture
		 */
		struct NkTexRendu {
				uint32 version = 0;	 ///< celle du document
				bool esquisse = true; ///< le premier jet, petit ; le rendu fin suit
				NkTexVoir voir;		 ///< ce que `plat` et `repete` montrent
				NkTexPixels plat, repete, objet;
				NkVector<NkTexVignette> vignettes; ///< avec l'esquisse seulement
				NkTexPixels cartes[NK_TEX_CANAUX]; ///< avec l'esquisse : couleur, rugosite, metal, hauteur, occlusion
				NkString erreur;
				float32 ms = 0.f;
		};

		/**
		 * @brief Les images de l'atelier, calculees sur un autre fil : l'ecran ne s'arrete jamais.
		 * L'hote demande, puis recoit ce qui est pret a chaque image.
		 * @ingroup NKTexture
		 */
		class NkTexFabrique {
			public:
				int32 tailleVignette = 96, tailleFine = 512;

				/**
				 * @brief Arrete le fil de calcul (voir Arreter).
				 */
				~NkTexFabrique() {
					Arreter();
				}
				/**
				 * @brief La matiere a montrer ; la derniere demandee l'emporte. Rien si sa version est deja faite.
				 * @param doc Le document a calculer ; son graphe est copie, le fil ne le lit plus ensuite.
				 * @param voir Ce que l'apercu a plat doit montrer.
				 */
				void Demander(const NkTexDocument &doc, const NkTexVoir &voir = NkTexVoir());
				/**
				 * @brief Le cote des vignettes des noeuds, en pixels : la matiere montree se refait a cette taille.
				 * @param cote Le cote en pixels ; egal a l'actuel, rien ne se refait.
				 */
				void Vignettes(int32 cote);
				/**
				 * @brief Ce qui est pret depuis le dernier appel (faux : rien de neuf).
				 * @param out Recoit le plus ancien rendu pret.
				 * @return true si un rendu a ete rendu ; false si rien n'est pret.
				 */
				bool Recevoir(NkTexRendu &out);
				/**
				 * @brief Les vignettes de la bibliotheque, calculees quand rien d'autre n'attend.
				 * @param cote Le cote des vignettes en pixels ; seul le premier appel compte.
				 */
				void Bibliotheque(int32 cote);
				/**
				 * @brief La vignette suivante de la bibliotheque, dans l'ordre des modeles ; la fabrique ne la garde pas.
				 * @param indice Recoit le rang du modele.
				 * @param out Recoit la vignette.
				 * @return true si une vignette neuve etait prete ; false sinon.
				 */
				bool RecevoirModele(uint32 &indice, NkTexPixels &out);
				/**
				 * @brief Une vignette par type de noeud du catalogue, dans son ordre (vide : il ne peut pas se montrer seul).
				 * @param cote Le cote des vignettes en pixels ; seul le premier appel compte.
				 */
				void Catalogue(int32 cote);
				/**
				 * @brief La vignette suivante du catalogue des types de noeud, dans son ordre ; la fabrique ne la garde pas.
				 * @param indice Recoit le rang du type de noeud.
				 * @param out Recoit la vignette (vide si le type ne peut pas se montrer seul).
				 * @return true si une vignette neuve etait prete ; false sinon.
				 */
				bool RecevoirNature(uint32 &indice, NkTexPixels &out);
				/**
				 * @brief Le fil a-t-il une demande en cours ?
				 * @return true depuis une demande jusqu'a ce que le fil l'ait finie.
				 */
				bool Occupee() const {
					return mOccupe;
				}
				/**
				 * @brief Arrete le fil de calcul et l'attend ; le destructeur l'appelle. Sans fil lance, rien.
				 */
				void Arreter();

			private:
				void Demarrer();
				void Tourner();

				threading::NkThread mFil;
				threading::NkMutex mVerrou;
				threading::NkConditionVariable mReveil;
				bool mLance = false, mFin = false;
				volatile bool mOccupe = false;

				graph::NkNodeGraph mGraphe; ///< sous le verrou
				float32 mTuile = 1.f;
				uint32 mVoulue = 0;			 ///< la version demandee
				NkTexVoir mVoir;
				uint32 mTour = 0, mPris = 0; ///< une demande de plus, et la derniere commencee
				NkVector<NkTexRendu> mPrets;
				int32 mCoteModeles = 0;
				uint32 mModele = 0;
				NkVector<NkTexPixels> mModeles;
				uint32 mModelesRendus = 0;
				int32 mCoteNatures = 0;
				uint32 mNature = 0, mNaturesRendues = 0;
				NkVector<NkTexPixels> mNatures;

				NkTexCalcul mPetit, mGrand; ///< au fil de calcul, la memoire par noeud de chaque taille
		};

		/**
		 * @brief CONTRE-EPREUVE des bancs : vrai, un geste continu n'est plus groupe en un cran.
		 * @param actif true pour ne plus grouper, false pour revenir au fonctionnement normal.
		 */
		void NkTexMutationAtelier(bool actif);

	} // namespace textures
} // namespace nkentseu
