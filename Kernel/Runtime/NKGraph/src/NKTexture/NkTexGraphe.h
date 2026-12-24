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

		/**
		 * @brief La propriete qui porte le titre du groupe d'un noeud (un cadre a l'ecran).
		 */
		static const char *const NK_TP_GROUPE = "groupe";
		/**
		 * @brief « entree=hauteur » : cette entree lit la carte TELLE QU'ELLE EST SOUS le calque du noeud. Quand la pile change
		 * d'ordre, elle suit (un masque par les creux, un reglage pose sur ce qu'il y a dessous).
		 */
		static const char *const NK_TP_DESSOUS = "dessous";
		/**
		 * @brief Les reglages qu'un fichier plus recent portait et que cette version ne connait pas : gardes, recrits tels quels.
		 */
		static const char *const NK_TP_INCONNUS = "inconnus";

		static constexpr uint32 NK_TEX_ENTREES_MAX = 7;
		static constexpr uint32 NK_TEX_SORTIES_MAX = 5;
		static constexpr uint32 NK_TEX_REGLAGES_MAX = 24;

		/**
		 * @brief Le genre d'un reglage : un reel borne, un entier, un choix parmi des mots, une couleur, une rampe, un texte.
		 * @ingroup NKTexture
		 */
		enum class NkTexGenre : uint8 { NK_REEL = 0, NK_ENTIER, NK_CHOIX, NK_COULEUR, NK_RAMPE, NK_TEXTE };

		/**
		 * @brief Une prise d'un type de noeud (entree ou sortie) : son nom, gris ou couleur, et sa constante quand rien n'y est branche.
		 * @ingroup NKTexture
		 */
		struct NkTexPrise {
				const char *nom = nullptr;
				bool couleur = false;	///< le type de la prise (gris sinon)
				float32 defaut = 0.f;	///< la constante d'une entree libre (0..1)
				bool facultative = false; ///< libre, elle est ABSENTE (pas une constante)
		};

		/**
		 * @brief Un reglage d'un type de noeud : son nom, son genre, ses bornes, son defaut et son aide.
		 * @ingroup NKTexture
		 */
		struct NkTexReglage {
				const char *nom = nullptr;
				NkTexGenre genre = NkTexGenre::NK_REEL;
				float32 mini = 0.f, maxi = 1.f, defaut = 0.f;
				/**
				 * @brief CHOIX : « a|b|c » (le premier est le defaut) ; COULEUR, RAMPE, TEXTE : la
				 * valeur par defaut.
				 */
				const char *texte = nullptr;
				const char *aide = nullptr;
				/**
				 * @brief Un reglage de CALQUE (l'oeil, le dossier, le rang) : la pile le tient ; il ne se montre ni dans les
				 * reglages du noeud ni dans la documentation donnee a une IA.
				 */
				bool calque = false;
		};

		struct NkTexImage;
		namespace texcalcul {
			struct Vue;
		}
		/**
		 * @brief Le calcul d'un noeud : une image par sortie. false : `err` dit pourquoi.
		 * @ingroup NKTexture
		 */
		using NkTexCalculNoeud = bool (*)(const texcalcul::Vue &e, float32 tuileM, NkTexImage *o, NkString &err);

		/**
		 * @brief Un TYPE de noeud du catalogue des textures : sa cle, ses prises, ses reglages et son calcul.
		 * @ingroup NKTexture
		 */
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
				/**
				 * @brief Son calcul (NkTexNoeuds*.cpp) ; nul : un noeud du premier catalogue, calcule dans NkTexGraphe.cpp.
				 */
				NkTexCalculNoeud calcul = nullptr;
				/**
				 * @brief LE TEMPS (16/12/2026, PREVU, rien ne l'utilise) : vrai, son image depend de NkTexCalcul::instant (lave, eau).
				 * Lui seul, et ce qui le lit, se recalcule alors d'un instant a l'autre.
				 */
				bool temps = false;
				/**
				 * @brief UN SEMEUR : une image branchee sur un nombre (reel) se lit au CENTRE de chaque element, jamais point par
				 * point ; un element garde donc une seule taille, un seul angle (texcalcul::Vue::Au).
				 */
				bool parElement = false;

				/**
				 * @brief Le rang d'une entree, par son nom.
				 * @param nom Le nom de l'entree.
				 * @return Son rang dans `entrees`, ou -1 si le type n'a pas cette entree.
				 */
				int32 TrouveEntree(const char *nom) const;
				/**
				 * @brief Le rang d'une sortie, par son nom.
				 * @param nom Le nom de la sortie.
				 * @return Son rang dans `sorties`, ou -1 si le type n'a pas cette sortie.
				 */
				int32 TrouveSortie(const char *nom) const;
				/**
				 * @brief Le rang d'un reglage, par son nom.
				 * @param nom Le nom du reglage.
				 * @return Son rang dans `reglages`, ou -1 si le type n'a pas ce reglage.
				 */
				int32 TrouveReglage(const char *nom) const;
		};

		/**
		 * @brief Le nombre de types de noeud du catalogue.
		 * @return Ce nombre.
		 */
		uint32 NkTexNatureCount();
		/**
		 * @brief Un type de noeud du catalogue, par son rang.
		 * @param i Son rang, de 0 a NkTexNatureCount() - 1 ; hors bornes, le premier type est rendu.
		 * @return Le type de noeud.
		 */
		const NkTexNature &NkTexNatureAt(uint32 i);
		/**
		 * @brief Par cle exacte, puis par synonyme ; accents et majuscules ignores. nullptr sinon.
		 * @param cle La cle ou un synonyme du type (« bruit », « noise »).
		 * @return Le type trouve, ou nullptr.
		 */
		const NkTexNature *NkTexTrouveNature(const char *cle);

		/**
		 * @brief Minuscules sans accents (UTF-8 latin) : « Échelle_X » -> « echelle_x ».
		 * @param s Le texte, en UTF-8.
		 * @return Le texte en minuscules, sans accents.
		 */
		NkString NkTexNormalise(const char *s);

		/**
		 * @brief Une image du graphe : 1 canal (gris) ou 3 (couleur lineaire), lignes du haut
		 * vers le bas, v croissant vers le bas comme les cartes existantes.
		 * @ingroup NKTexture
		 */
		struct NkTexImage {
				int32 w = 0, h = 0, canaux = 0;
				NkVector<float32> px;

				/**
				 * @brief L'image a-t-elle une taille et des canaux ?
				 * @return true si w, h et canaux sont tous positifs.
				 */
				bool Valide() const {
					return w > 0 && h > 0 && canaux > 0;
				}
				/**
				 * @brief Donne a l'image sa taille et son nombre de canaux, et dimensionne ses pixels.
				 * @param l La largeur, en pixels.
				 * @param ht La hauteur, en pixels.
				 * @param c Le nombre de canaux : 1 (gris) ou 3 (couleur).
				 */
				void Creer(int32 l, int32 ht, int32 c);
				/**
				 * @brief La valeur grise d'un pixel : la luminance si l'image est en couleur.
				 * @param x La colonne, de 0 a w - 1 (non verifiee).
				 * @param y La ligne, de 0 a h - 1 (non verifiee).
				 * @return Le gris, ou 0,2126 r + 0,7152 v + 0,0722 b pour une image en couleur.
				 */
				float32 Gris(int32 x, int32 y) const;
				/**
				 * @brief Un canal d'un pixel ; une image grise rend son gris pour chaque canal.
				 * @param x La colonne, de 0 a w - 1 (non verifiee).
				 * @param y La ligne, de 0 a h - 1 (non verifiee).
				 * @param c Le canal, de 0 a 2 ; ignore si l'image n'a qu'un canal.
				 * @return La valeur du canal.
				 */
				float32 Canal(int32 x, int32 y, int32 c) const;
		};

		/**
		 * @brief Les quatre cartes d'une matiere, au standard glTF : couleur lineaire,
		 * normale dans 0..1 (convention OpenGL de NkMatieresProcedurales), ORM
		 * (r occlusion, g rugosite, b metal), hauteur 0..1.
		 * @ingroup NKTexture
		 */
		struct NkTexCartes {
				NkTexImage couleur, normale, orm, hauteur;
				/**
				 * @brief Ce qui est plein (1) ou troue (0) : une feuille decoupee. VIDE quand la matiere ne dit rien de son opacite.
				 */
				NkTexImage opacite;
		};

		/**
		 * @brief Une couleur « #rrggbb » (ou « r g b » de 0 a 1, lineaire) vers le lineaire.
		 * @param s Le texte : « #rrggbb », trois nombres, ou un nom (« brun », « bleu_nuit »).
		 * @param out Recoit la couleur lineaire.
		 * @return true si la couleur a ete lue ; false si le texte est nul ou illisible.
		 */
		bool NkTexLireCouleur(const char *s, float32 out[3]);
		/**
		 * @brief Une couleur lineaire vers « #rrggbb » (sRGB), chaque canal borne a 0..1.
		 * @param lin La couleur lineaire.
		 * @return Le texte « #rrggbb ».
		 */
		NkString NkTexEcrireCouleur(const float32 lin[3]);
		/**
		 * @brief Un canal lineaire vers sRGB.
		 * @param c La valeur lineaire.
		 * @return La valeur sRGB.
		 */
		float32 NkTexVersSRGB(float32 c);
		/**
		 * @brief Tourne la teinte (degres), multiplie saturation et lumiere d'une couleur lineaire.
		 * @param in La couleur lineaire de depart.
		 * @param rotation La rotation de teinte, en degres.
		 * @param saturation Le facteur de saturation (1 : inchangee).
		 * @param lumiere Le facteur de lumiere (1 : inchangee).
		 * @param out Recoit la couleur lineaire (trois valeurs).
		 */
		void NkTexTeinter(const float32 in[3], float32 rotation, float32 saturation, float32 lumiere, float32 *out);
		/**
		 * @brief Un canal sRGB vers le lineaire.
		 * @param c La valeur sRGB.
		 * @return La valeur lineaire.
		 */
		float32 NkTexDepuisSRGB(float32 c);

		/**
		 * @brief Une rampe « 0 #101010 ; 0.5 #804020 ; 1 #ffffff » : positions croissantes.
		 * @ingroup NKTexture
		 */
		struct NkTexArret {
				float32 t = 0.f;
				float32 c[3] = {0.f, 0.f, 0.f};
		};
		/**
		 * @brief Lit une rampe « 0 #101010 ; 0.5 #804020 ; 1 #ffffff » : des positions de 0 a 1, croissantes, et leurs couleurs.
		 * @param s Le texte de la rampe.
		 * @param out Recoit les arrets ; videe avant d'etre remplie.
		 * @param erreur Si non nul, recoit la raison d'un refus.
		 * @return true si la rampe a de 1 a 32 arrets bien ordonnes ; false sinon.
		 */
		bool NkTexLireRampe(const char *s, NkVector<NkTexArret> &out, NkString *erreur = nullptr);

		/**
		 * @brief Le calcul, avec une MEMOIRE PAR NOEUD : un noeud dont ni les reglages ni les
		 * entrees n'ont change garde son image (c'est ce qui rend l'apercu direct).
		 * @ingroup NKTexture
		 */
		class NkTexCalcul {
			public:
				/**
				 * @brief La tuile en metres et le relief (reglage de la sortie, en millimetres)
				 * donnent la pente vraie des normales.
				 */
				float32 tuileM = 1.f;
				/**
				 * @brief L'instant, en secondes, des noeuds animes (NkTexNature::temps ; aucun a ce jour).
				 */
				float32 instant = 0.f;

				/**
				 * @brief Calcule tout le graphe en `taille` x `taille` (16 a 4096). `tout` : aussi les
				 * noeuds que la sortie ne lit pas (les vignettes du canevas).
				 * @param g Le graphe de la matiere.
				 * @param taille Le cote des cartes, en pixels (16 a 4096).
				 * @param out Recoit les cartes de la matiere.
				 * @param erreur Si non nul, recoit la raison d'un refus.
				 * @param tout Vrai : calcule aussi les noeuds que la sortie ne lit pas.
				 * @return false si la taille est hors bornes, si le graphe a un cycle, un type inconnu, une entree sans image,
				 *         ou s'il n'a pas de noeud sortie ; true sinon.
				 */
				bool Calculer(const graph::NkNodeGraph &g, int32 taille, NkTexCartes &out, NkString *erreur = nullptr,
							  bool tout = false);
				/**
				 * @brief L'image d'un noeud a la derniere evaluation (nullptr : pas calculee).
				 * @param n Le noeud.
				 * @param sortie Le rang de sa sortie.
				 * @return L'image gardee en memoire, ou nullptr.
				 */
				const NkTexImage *ImageDe(graph::NkNodeId n, uint32 sortie = 0) const;
				/**
				 * @brief Le nombre de noeuds recalcules par le dernier Calculer.
				 * @return Ce nombre.
				 */
				uint32 DerniersCalcules() const {
					return mCalcules;
				}
				/**
				 * @brief Le nombre de noeuds repris de la memoire (inchanges) par le dernier Calculer.
				 * @return Ce nombre.
				 */
				uint32 DerniersRepris() const {
					return mRepris;
				}
				/**
				 * @brief Vide la memoire par noeud : le prochain Calculer refait tout.
				 */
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

		/**
		 * @brief L'ecart de RACCORD d'une image : le saut moyen entre le bord droit et le bord
		 * gauche (et haut / bas), divise par le saut moyen entre voisins interieurs.
		 * Environ 1 : sans couture ; au-dela de 2 : une couture se voit.
		 * @param im L'image a juger.
		 * @return L'ecart de raccord ; 0 si l'image est invalide ou plus petite que 8 x 8.
		 */
		float32 NkTexRaccord(const NkTexImage &im);

		// ── VOIR SANS CARTE GRAPHIQUE (NkTexApercu.cpp) ──────────────────────────
		/**
		 * @brief La matiere sur une boule eclairee, `repeter` tuiles sur un demi-tour : le brillant et le
		 * relief ne se lisent pas sur une carte a plat. Couleur lineaire.
		 * @param c Les cartes de la matiere ; couleur, normale et orm doivent etre valides.
		 * @param taille Le cote de l'image, en pixels (16 a 4096).
		 * @param repeter Le nombre de tuiles sur un demi-tour.
		 * @param out Recoit l'image, en couleur lineaire.
		 * @return false si une carte manque ou si la taille est hors bornes ; true sinon.
		 */
		bool NkTexBoule(const NkTexCartes &c, int32 taille, float32 repeter, NkTexImage &out);
		/**
		 * @brief La matiere posee a plat, `fois` x `fois` tuiles, sous la meme lumiere que la boule ; trouee, elle laisse voir un fond clair.
		 * @param c Les cartes de la matiere ; couleur, normale et orm doivent etre valides.
		 * @param taille Le cote de l'image, en pixels (16 a 4096).
		 * @param fois Le nombre de tuiles sur chaque cote.
		 * @param out Recoit l'image, en couleur lineaire.
		 * @return false si une carte manque ou si la taille est hors bornes ; true sinon.
		 */
		bool NkTexPlat(const NkTexCartes &c, int32 taille, float32 fois, NkTexImage &out);
		/**
		 * @brief La tuile repetee `fois` x `fois` : une couture ou une tache qui revient s'y voit.
		 * @param im La tuile.
		 * @param taille Le cote de l'image, en pixels (16 au moins).
		 * @param fois Le nombre de tuiles sur chaque cote (1 au moins).
		 * @param out Recoit l'image, avec les canaux de la tuile.
		 * @return false si la tuile est invalide, `fois` < 1 ou `taille` < 16 ; true sinon.
		 */
		bool NkTexRepete(const NkTexImage &im, int32 taille, int32 fois, NkTexImage &out);

		/**
		 * @brief CONTRE-EPREUVE des bancs : vrai, les bruits ne se replient plus au bord.
		 * @param actif true pour casser le repli, false pour revenir au fonctionnement normal.
		 */
		void NkTexMutationNonPeriodique(bool actif);

	} // namespace textures
} // namespace nkentseu
