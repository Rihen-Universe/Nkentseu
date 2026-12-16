#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexGraphe.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES TEXTURES NODALES : LE CATALOGUE ET LE CALCUL (15/12/2026)
// =============================================================================
//  Rodolf (13/11) : « integrer la creation de texture nodale » ; (15/12) « nos models
//  d'ia devrons pouvoir la piloter ».
//
//  UN GRAPHE D'IMAGES, PAS UN NUANCEUR. Le graphe de materiaux (NkMatGraphTypes.h)
//  s'ecrit en NkSL : chaque pixel ne connait que lui-meme. Une TEXTURE a besoin de
//  ses voisins (flou, deformation, semis, normale tiree d'une hauteur) et doit se
//  REPETER SANS COUTURE. Elle se calcule donc ici, image par image, en virgule
//  flottante et par le processeur : la meme image sur les quatre dorsaux par
//  construction, sans carte graphique, donc aussi dans un banc et sur un telephone.
//  Le graphe de materiaux la lit ensuite par son noeud « Image Texture ».
//
//  TOUT EST PERIODIQUE : chaque noeud replie ses coordonnees sur le carre unite.
//  Les longueurs (rayon d'un flou, force d'une deformation) sont des FRACTIONS DE
//  TUILE, jamais des pixels : l'apercu a 256 et l'export a 2048 montrent la meme
//  matiere.
//
//  COULEURS : lineaires dans le graphe ; un code « #rrggbb » est en sRGB.
//
//  LE CATALOGUE EST UNE DONNEE : noms, bornes, aides. L'interface y prend ses
//  curseurs, les commandes leurs refus motives, et une IA sa documentation. Un seul
//  endroit a changer quand un noeud gagne un reglage.
// =============================================================================

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKGraph/NkNodeGraph.h"

namespace nkentseu {
	namespace textures {

		// Les deux types de prises, enregistres dans le NkNodeGraph. Les deux
		// conversions sont permises (gris vers couleur : repete ; couleur vers gris :
		// luminance). Une image garde ses canaux : un flou de gris rend du gris.
		static const char *const NK_TT_GRIS = "tex.gris";
		static const char *const NK_TT_COULEUR = "tex.couleur";
		static const char *const NK_TT_REEL = "tex.reel";
		static const char *const NK_TT_TEXTE = "tex.texte";

		/// La propriete qui porte le titre du groupe d'un noeud (un cadre a l'ecran).
		static const char *const NK_TP_GROUPE = "groupe";
		/// « entree=hauteur » : cette entree lit la carte TELLE QU'ELLE EST SOUS le calque du noeud. Quand la pile change
		/// d'ordre, elle suit (un masque par les creux, un reglage pose sur ce qu'il y a dessous).
		static const char *const NK_TP_DESSOUS = "dessous";
		/// Les reglages qu'un fichier plus recent portait et que cette version ne connait pas : gardes, recrits tels quels.
		static const char *const NK_TP_INCONNUS = "inconnus";

		static constexpr uint32 NK_TEX_ENTREES_MAX = 7;
		static constexpr uint32 NK_TEX_SORTIES_MAX = 5;
		static constexpr uint32 NK_TEX_REGLAGES_MAX = 24;

		enum class NkTexGenre : uint8 { NK_REEL = 0, NK_ENTIER, NK_CHOIX, NK_COULEUR, NK_RAMPE, NK_TEXTE };

		struct NkTexPrise {
				const char *nom = nullptr;
				bool couleur = false;	///< le type de la prise (gris sinon)
				float32 defaut = 0.f;	///< la constante d'une entree libre (0..1)
				bool facultative = false; ///< libre, elle est ABSENTE (pas une constante)
		};

		struct NkTexReglage {
				const char *nom = nullptr;
				NkTexGenre genre = NkTexGenre::NK_REEL;
				float32 mini = 0.f, maxi = 1.f, defaut = 0.f;
				/// CHOIX : « a|b|c » (le premier est le defaut) ; COULEUR, RAMPE, TEXTE : la
				/// valeur par defaut.
				const char *texte = nullptr;
				const char *aide = nullptr;
				/// Un reglage de CALQUE (l'oeil, le dossier, le rang) : la pile le tient ; il ne se montre ni dans les
				/// reglages du noeud ni dans la documentation donnee a une IA.
				bool calque = false;
		};

		struct NkTexImage;
		namespace texcalcul {
			struct Vue;
		}
		/// Le calcul d'un noeud : une image par sortie. false : `err` dit pourquoi.
		using NkTexCalculNoeud = bool (*)(const texcalcul::Vue &e, float32 tuileM, NkTexImage *o, NkString &err);

		struct NkTexNature {
				const char *cle = nullptr;		 ///< le type, tel qu'il s'ecrit (« bruit »)
				const char *titre = nullptr;	 ///< le titre affiche
				const char *categorie = nullptr; ///< Source, Motif, Filtre, Melange, Sortie
				const char *aide = nullptr;		 ///< une phrase, pour l'utilisateur et pour l'IA
				const char *synonymes = nullptr; ///< « noise|fbm » : ce qu'un petit modele ecrit
				NkTexPrise entrees[NK_TEX_ENTREES_MAX];
				uint32 nEntrees = 0;
				NkTexPrise sorties[NK_TEX_SORTIES_MAX];
				uint32 nSorties = 0;
				NkTexReglage reglages[NK_TEX_REGLAGES_MAX];
				uint32 nReglages = 0;
				/// Son calcul (NkTexNoeuds*.cpp) ; nul : un noeud du premier catalogue, calcule dans NkTexGraphe.cpp.
				NkTexCalculNoeud calcul = nullptr;
				/// LE TEMPS (16/12/2026, PREVU, rien ne l'utilise) : vrai, son image depend de NkTexCalcul::instant (lave, eau).
				/// Lui seul, et ce qui le lit, se recalcule alors d'un instant a l'autre.
				bool temps = false;
				/// UN SEMEUR : une image branchee sur un nombre (reel) se lit au CENTRE de chaque element, jamais point par
				/// point ; un element garde donc une seule taille, un seul angle (texcalcul::Vue::Au).
				bool parElement = false;

				int32 TrouveEntree(const char *nom) const;
				int32 TrouveSortie(const char *nom) const;
				int32 TrouveReglage(const char *nom) const;
		};

		uint32 NkTexNatureCount();
		const NkTexNature &NkTexNatureAt(uint32 i);
		/// Par cle exacte, puis par synonyme ; accents et majuscules ignores. nullptr sinon.
		const NkTexNature *NkTexTrouveNature(const char *cle);

		/// Minuscules sans accents (UTF-8 latin) : « Échelle_X » -> « echelle_x ».
		NkString NkTexNormalise(const char *s);

		/// Une image du graphe : 1 canal (gris) ou 3 (couleur lineaire), lignes du haut
		/// vers le bas, v croissant vers le bas comme les cartes existantes.
		struct NkTexImage {
				int32 w = 0, h = 0, canaux = 0;
				NkVector<float32> px;

				bool Valide() const {
					return w > 0 && h > 0 && canaux > 0;
				}
				void Creer(int32 l, int32 ht, int32 c);
				float32 Gris(int32 x, int32 y) const; ///< luminance si couleur
				float32 Canal(int32 x, int32 y, int32 c) const; ///< gris repete si 1 canal
		};

		/// Les quatre cartes d'une matiere, au standard glTF : couleur lineaire,
		/// normale dans 0..1 (convention OpenGL de NkMatieresProcedurales), ORM
		/// (r occlusion, g rugosite, b metal), hauteur 0..1.
		struct NkTexCartes {
				NkTexImage couleur, normale, orm, hauteur;
				/// Ce qui est plein (1) ou troue (0) : une feuille decoupee. VIDE quand la matiere ne dit rien de son opacite.
				NkTexImage opacite;
		};

		/// Une couleur « #rrggbb » (ou « r g b » de 0 a 1, lineaire) vers le lineaire.
		bool NkTexLireCouleur(const char *s, float32 out[3]);
		NkString NkTexEcrireCouleur(const float32 lin[3]); ///< « #rrggbb » (sRGB)
		float32 NkTexVersSRGB(float32 c);
		/// Tourne la teinte (degres), multiplie saturation et lumiere d'une couleur lineaire.
		void NkTexTeinter(const float32 in[3], float32 rotation, float32 saturation, float32 lumiere, float32 *out);
		float32 NkTexDepuisSRGB(float32 c);

		/// Une rampe « 0 #101010 ; 0.5 #804020 ; 1 #ffffff » : positions croissantes.
		struct NkTexArret {
				float32 t = 0.f;
				float32 c[3] = {0.f, 0.f, 0.f};
		};
		bool NkTexLireRampe(const char *s, NkVector<NkTexArret> &out, NkString *erreur = nullptr);

		/// Le calcul, avec une MEMOIRE PAR NOEUD : un noeud dont ni les reglages ni les
		/// entrees n'ont change garde son image (c'est ce qui rend l'apercu direct).
		class NkTexCalcul {
			public:
				/// La tuile en metres et le relief (reglage de la sortie, en millimetres)
				/// donnent la pente vraie des normales.
				float32 tuileM = 1.f;
				/// L'instant, en secondes, des noeuds animes (NkTexNature::temps ; aucun a ce jour).
				float32 instant = 0.f;

				/// Calcule tout le graphe en `taille` x `taille` (16 a 4096). `tout` : aussi les
				/// noeuds que la sortie ne lit pas (les vignettes du canevas).
				bool Calculer(const graph::NkNodeGraph &g, int32 taille, NkTexCartes &out, NkString *erreur = nullptr,
							  bool tout = false);
				/// L'image d'un noeud a la derniere evaluation (nullptr : pas calculee).
				const NkTexImage *ImageDe(graph::NkNodeId n, uint32 sortie = 0) const;
				uint32 DerniersCalcules() const {
					return mCalcules;
				}
				uint32 DerniersRepris() const {
					return mRepris;
				}
				void Oublier() {
					mCases.Clear();
				}

			private:
				struct Case {
						graph::NkNodeId id = graph::NK_NODE_INVALID;
						uint64 cle = 0;
						bool vu = false;
						NkTexImage img[NK_TEX_SORTIES_MAX];
				};
				NkVector<Case> mCases;
				uint32 mCalcules = 0, mRepris = 0;
		};

		/// L'ecart de RACCORD d'une image : le saut moyen entre le bord droit et le bord
		/// gauche (et haut / bas), divise par le saut moyen entre voisins interieurs.
		/// Environ 1 : sans couture ; au-dela de 2 : une couture se voit.
		float32 NkTexRaccord(const NkTexImage &im);

		// ── VOIR SANS CARTE GRAPHIQUE (NkTexApercu.cpp) ──────────────────────────
		/// La matiere sur une boule eclairee, `repeter` tuiles sur un demi-tour : le brillant et le
		/// relief ne se lisent pas sur une carte a plat. Couleur lineaire.
		bool NkTexBoule(const NkTexCartes &c, int32 taille, float32 repeter, NkTexImage &out);
		/// La matiere posee a plat, `fois` x `fois` tuiles, sous la meme lumiere que la boule ; trouee, elle laisse voir un fond clair.
		bool NkTexPlat(const NkTexCartes &c, int32 taille, float32 fois, NkTexImage &out);
		/// La tuile repetee `fois` x `fois` : une couture ou une tache qui revient s'y voit.
		bool NkTexRepete(const NkTexImage &im, int32 taille, int32 fois, NkTexImage &out);

		/// CONTRE-EPREUVE des bancs : vrai, les bruits ne se replient plus au bord.
		void NkTexMutationNonPeriodique(bool actif);

	} // namespace textures
} // namespace nkentseu
