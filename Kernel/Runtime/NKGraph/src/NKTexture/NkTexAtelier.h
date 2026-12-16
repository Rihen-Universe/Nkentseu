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

		/// Une image prete a montrer : RGBA, huit bits, sRGB.
		struct NkTexPixels {
				int32 w = 0, h = 0;
				NkVector<uint8> px;
				void De(const NkTexImage &im, bool srgb, int32 cote = 0); ///< `cote` : reduite a ce carre
		};

		/// Une variante a choisir (l'assistant les propose) : un document entier, et son image.
		struct NkTexProposition {
				NkString titre, commandes, document;
				NkTexPixels image;
		};

		class NkTexAtelier {
			public:
				NkTexDocument doc;
				graph::NkNodeGraph toile; ///< CE QUE LE CANEVAS EDITE : une copie, jamais le document
				bool ouvert = false;	  ///< faux : l'accueil (choisir un modele ou ecrire une phrase)
				NkString chemin;		  ///< le fichier de la matiere ; vide : jamais enregistree
				NkString message;		  ///< la derniere chose a dire a l'utilisateur
				bool refus = false;		  ///< le message dit un refus

				// ── Commencer ────────────────────────────────────────────────────
				bool Choisir(const char *modele); ///< un modele de la bibliotheque
				void Vierge();					  ///< une matiere grise, a construire noeud par noeud
				void Fermer();					  ///< retour a l'accueil ; la matiere reste dans l'annulation

				// ── Modifier ─────────────────────────────────────────────────────
				bool Jouer(const char *commande);
				/// Le canevas a change `toile` : son ecart est joue sur le document. Refuse, la toile
				/// redevient celle du document.
				bool JouerToile();
				/// Un geste continu (glisser un curseur) : UN cran d'annulation, quel qu'en soit le trajet.
				void Saisir();
				void Lacher();
				bool EnGeste() const {
					return mGeste;
				}
				bool Regler(graph::NkNodeId n, const char *reglage, const char *valeur);
				bool Annuler();
				bool Retablir();
				/// La toile redevient celle du document (apres des commandes jouees sans passer par Jouer).
				void Suivre();

				// ── Les variantes proposees ──────────────────────────────────────
				NkVector<NkTexProposition> propositions;
				bool Prendre(uint32 rang); ///< la variante devient la matiere, en un cran

				// ── Les couleurs de la matiere (sous ses couches) ────────────────
				uint32 Couleurs(NkVector<NkTexArret> &out) const;
				bool PoserCouleur(uint32 rang, const float32 lin[3]);

				// ── Le fichier ───────────────────────────────────────────────────
				bool Enregistrer(const char *fichier);
				bool Ouvrir(const char *fichier);
				bool Exporter(const char *dossier, int32 taille);
				bool AEnregistrer() const {
					return ouvert && doc.Version() != mVersionFichier;
				}

				// ── La phrase ecrite a l'IA ──────────────────────────────────────
				/// Commence. Puis l'hote envoie Session().Messages() a un modele et rend sa reponse a
				/// Repondre, tant que celui-ci dit NK_ENCORE ; ou SansModele s'il n'y en a pas.
				void Demander(const char *phrase);
				const NkTexIASession &Session() const {
					return mIA;
				}
				bool EnAttente() const {
					return mAttend;
				}
				NkTexIAEtat Repondre(const char *reponse);
				/// Ce que l'atelier sait faire seul de la phrase (couleurs, matieres, usure...).
				bool SansModele();
				void Renoncer() {
					mAttend = false;
				}

				/// Ce qu'on dit a l'utilisateur, dans la barre.
				bool Dire(bool ok, const NkString &texte);

			private:

				NkTexIASession mIA;
				NkString mPhrase;
				bool mAttend = false, mGeste = false;
				uint32 mVersionFichier = 0;
		};

		struct NkTexVignette {
				graph::NkNodeId noeud = graph::NK_NODE_INVALID;
				NkTexPixels im;
		};

		/// Ce que l'apercu a plat montre : la matiere, une de ses cartes, ou l'image d'un noeud (l'oeil d'un element).
		struct NkTexVoir {
				int32 carte = -1; ///< un canal (NkTexCanal) ; -1 : la matiere
				graph::NkNodeId noeud = graph::NK_NODE_INVALID;
				bool operator==(const NkTexVoir &v) const {
					return carte == v.carte && noeud == v.noeud;
				}
		};

		/// UN TYPE DE NOEUD MONTRE PAR LUI-MEME (NkTexExemples.cpp) : le noeud, dans un petit graphe ou il fait ce qu'il sait
		/// faire. Un type sans exemple ecrit en recoit un selon ses prises : un catalogue qui grandit n'a pas de case vide.
		bool NkTexNatureExemple(const NkTexNature &n, NkTexDocument &d, graph::NkNodeId &noeud);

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

		class NkTexFabrique {
			public:
				int32 tailleVignette = 96, tailleFine = 512;

				~NkTexFabrique() {
					Arreter();
				}
				/// La matiere a montrer ; la derniere demandee l'emporte. Rien si sa version est deja faite.
				void Demander(const NkTexDocument &doc, const NkTexVoir &voir = NkTexVoir());
				/// Le cote des vignettes des noeuds, en pixels : la matiere montree se refait a cette taille.
				void Vignettes(int32 cote);
				/// Ce qui est pret depuis le dernier appel (faux : rien de neuf).
				bool Recevoir(NkTexRendu &out);
				/// Les vignettes de la bibliotheque, calculees quand rien d'autre n'attend.
				void Bibliotheque(int32 cote);
				bool RecevoirModele(uint32 &indice, NkTexPixels &out);
				/// Une vignette par type de noeud du catalogue, dans son ordre (vide : il ne peut pas se montrer seul).
				void Catalogue(int32 cote);
				bool RecevoirNature(uint32 &indice, NkTexPixels &out);
				bool Occupee() const {
					return mOccupe;
				}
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

		/// CONTRE-EPREUVE des bancs : vrai, un geste continu n'est plus groupe en un cran.
		void NkTexMutationAtelier(bool actif);

	} // namespace textures
} // namespace nkentseu
