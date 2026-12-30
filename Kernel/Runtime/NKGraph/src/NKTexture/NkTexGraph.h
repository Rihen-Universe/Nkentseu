/**
 * @file NkTexGraph.h
 * @brief LES TEXTURES NODALES : LE CATALOGUE ET LE CALCUL (15/12/2026)
 * @details Rodolf (13/11) : « integrer la creation de texture nodale » ; (15/12) « nos models
 *          d'ia devrons pouvoir la piloter ».
 *
 *          UN GRAPHE D'IMAGES, PAS UN NUANCEUR. Le graphe de materiaux (NkMatGraphTypes.h)
 *          s'ecrit en NkSL : chaque pixel ne connait que lui-meme. Une TEXTURE a besoin de
 *          ses voisins (flou, deformation, semis, normale tiree d'une hauteur) et doit se
 *          REPETER SANS COUTURE. Elle se calcule donc ici, image par image, en virgule
 *          flottante et par le processeur : la meme image sur les quatre dorsaux par
 *          construction, sans carte graphique, donc aussi dans un banc et sur un telephone.
 *          Le graphe de materiaux la lit ensuite par son noeud « Image Texture ».
 *
 *          TOUT EST PERIODIQUE : chaque noeud replie ses coordonnees sur le carre unite.
 *          Les longueurs (rayon d'un flou, force d'une deformation) sont des FRACTIONS DE
 *          TUILE, jamais des pixels : l'apercu a 256 et l'export a 2048 montrent la meme
 *          matiere.
 *
 *          COULEURS : lineaires dans le graphe ; un code « #rrggbb » est en sRGB.
 *
 *          LE CATALOGUE EST UNE DONNEE : noms, bornes, aides. L'interface y prend ses
 *          curseurs, les commandes leurs refus motives, et une IA sa documentation. Un seul
 *          endroit a changer quand un noeud gagne un reglage.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKGRAPH_NKTEXGRAPH_H__
#define __NKENTSEU_NKGRAPH_NKTEXGRAPH_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKGraph/NkNodeGraph.h"

namespace nkentseu {
	namespace textures {

		/// @brief Les deux types de prises, enregistres dans le NkNodeGraph. Les deux
		/// conversions sont permises (gris vers couleur : repete ; couleur vers gris :
		/// luminance). Une image garde ses canaux : un flou de gris rend du gris.
		static const char *const NK_TT_GRAY = "tex.gris";
		/// @brief Le type de prise d'une image en couleur (voir NK_TT_GRAY).
		static const char *const NK_TT_COLOR = "tex.couleur";
		/// @brief Le type d'un reglage reel.
		static const char *const NK_TT_REAL = "tex.reel";
		/// @brief Le type d'un reglage de texte.
		static const char *const NK_TT_TEXT = "tex.texte";

		/**
		 * @brief La propriete qui porte le titre du groupe d'un noeud (un cadre a l'ecran).
		 */
		static const char *const NK_TP_GROUP = "groupe";
		/**
		 * @brief « entree=hauteur » : cette entree lit la carte TELLE QU'ELLE EST SOUS le calque du noeud. Quand la
		 * pile change d'ordre, elle suit (un masque par les creux, un reglage pose sur ce qu'il y a dessous).
		 */
		static const char *const NK_TP_BELOW = "dessous";
		/**
		 * @brief Les reglages qu'un fichier plus recent portait et que cette version ne connait pas : gardes, recrits
		 * tels quels.
		 */
		static const char *const NK_TP_UNKNOWN = "inconnus";

		/// @brief Le nombre maximal d'entrees d'un type de noeud.
		static constexpr uint32 NK_TEX_INPUTS_MAX = 7;
		/// @brief Le nombre maximal de sorties d'un type de noeud.
		static constexpr uint32 NK_TEX_OUTPUTS_MAX = 5;
		/// @brief Le nombre maximal de reglages d'un type de noeud.
		static constexpr uint32 NK_TEX_SETTINGS_MAX = 24;

		/**
		 * @enum NkTexCategory
		 * @brief Le genre d'un reglage : un reel borne, un entier, un choix parmi des mots, une couleur, une rampe, un
		 * texte.
		 * @ingroup NKTexture
		 */
		enum class NkTexCategory : uint8 {
			NK_TexCategory_Real = 0, ///< un reel borne
			NK_TexCategory_Integer, ///< un entier
			NK_TexCategory_Choice, ///< un choix parmi des mots
			NK_TexCategory_Color, ///< une couleur
			NK_TexCategory_Ramp, ///< une rampe
			NK_TexCategory_Text ///< un texte
		};

		/**
		 * @struct NkTexSocket
		 * @brief Une prise d'un type de noeud (entree ou sortie) : son nom, gris ou couleur, et sa constante quand rien
		 * n'y est branche.
		 * @ingroup NKTexture
		 */
		struct NkTexSocket {
				const char *name = nullptr; ///< le nom de la prise
				bool color = false;		///< le type de la prise (gris sinon)
				float32 fallback = 0.f; ///< la constante d'une entree libre (0..1)
				bool optional = false;	///< libre, elle est ABSENTE (pas une constante)
		};

		/**
		 * @struct NkTexSetting
		 * @brief Un reglage d'un type de noeud : son nom, son genre, ses bornes, son defaut et son aide.
		 * @ingroup NKTexture
		 */
		struct NkTexSetting {
				const char *name = nullptr; ///< le nom du reglage
				NkTexCategory category = NkTexCategory::NK_TexCategory_Real; ///< son genre
				float32 minimum = 0.f, maximum = 1.f, fallback = 0.f; ///< ses bornes et son defaut
				/**
				 * @brief CHOIX : « a|b|c » (le premier est le defaut) ; COULEUR, RAMPE, TEXTE : la
				 * valeur par defaut.
				 */
				const char *text = nullptr;
				const char *help = nullptr; ///< son aide, une phrase
				/**
				 * @brief Un reglage de CALQUE (l'oeil, le dossier, le rang) : la pile le tient ; il ne se montre ni
				 * dans les reglages du noeud ni dans la documentation donnee a une IA.
				 */
				bool layer = false;
		};

		struct NkTexImage;

		namespace texcompute {
			struct View;
		}

		/**
		 * @typedef NkTexNodeComputeFn
		 * @brief Le calcul d'un noeud : une image par sortie. false : `err` dit pourquoi.
		 * @ingroup NKTexture
		 */
		using NkTexNodeComputeFn = bool (*)(const texcompute::View &e, float32 tileM, NkTexImage *o, NkString &err);

		/**
		 * @struct NkTexKind
		 * @brief Un TYPE de noeud du catalogue des textures : sa cle, ses prises, ses reglages et son calcul.
		 * @ingroup NKTexture
		 */
		struct NkTexKind {
				const char *key = nullptr;		///< le type, tel qu'il s'ecrit (« bruit »)
				const char *title = nullptr;	///< le titre affiche
				const char *category = nullptr; ///< Source, Motif, Filtre, Melange, Sortie
				const char *help = nullptr;		///< une phrase, pour l'utilisateur et pour l'IA
				const char *synonyms = nullptr; ///< « noise|fbm » : ce qu'un petit modele ecrit
				NkTexSocket inputs[NK_TEX_INPUTS_MAX]; ///< les prises d'entree
				uint32 nInputs = 0; ///< leur nombre
				NkTexSocket outputs[NK_TEX_OUTPUTS_MAX]; ///< les prises de sortie
				uint32 nOutputs = 0; ///< leur nombre
				NkTexSetting settings[NK_TEX_SETTINGS_MAX]; ///< les reglages
				uint32 nSettings = 0; ///< leur nombre
				/**
				 * @brief Son calcul (NkTex*Nodes.cpp) ; nul : un noeud du premier catalogue, calcule dans
				 * NkTexGraph.cpp.
				 */
				NkTexNodeComputeFn calc = nullptr;
				/**
				 * @brief LE TEMPS (16/12/2026, PREVU, rien ne l'utilise) : vrai, son image depend de
				 * NkTexEvaluator::instant (lave, eau). Lui seul, et ce qui le lit, se recalcule alors d'un instant a
				 * l'autre.
				 */
				bool time = false;
				/**
				 * @brief UN SEMEUR : une image branchee sur un nombre (reel) se lit au CENTRE de chaque element, jamais
				 * point par point ; un element garde donc une seule taille, un seul angle (texcalcul::View::At).
				 */
				bool byElement = false;

				/**
				 * @fn FindInput
				 * @brief Le rang d'une entree, par son nom.
				 * @param name Le nom de l'entree.
				 * @return Son rang dans `inputs`, ou -1 si le type n'a pas cette entree.
				 */
				int32 FindInput(const char *name) const;
				/**
				 * @fn FindOutput
				 * @brief Le rang d'une sortie, par son nom.
				 * @param name Le nom de la sortie.
				 * @return Son rang dans `outputs`, ou -1 si le type n'a pas cette sortie.
				 */
				int32 FindOutput(const char *name) const;
				/**
				 * @fn FindSetting
				 * @brief Le rang d'un reglage, par son nom.
				 * @param name Le nom du reglage.
				 * @return Son rang dans `settings`, ou -1 si le type n'a pas ce reglage.
				 */
				int32 FindSetting(const char *name) const;
		};

		/**
		 * @fn NkTexKindCount
		 * @brief Le nombre de types de noeud du catalogue.
		 * @return Ce nombre.
		 */
		uint32 NkTexKindCount();
		/**
		 * @fn NkTexKindAt
		 * @brief Un type de noeud du catalogue, par son rang.
		 * @param i Son rang, de 0 a NkTexKindCount() - 1 ; hors bornes, le premier type est rendu.
		 * @return Le type de noeud.
		 */
		const NkTexKind &NkTexKindAt(uint32 i);
		/**
		 * @fn NkTexFindKind
		 * @brief Par cle exacte, puis par synonyme ; accents et majuscules ignores. nullptr sinon.
		 * @param key La cle ou un synonyme du type (« bruit », « noise »).
		 * @return Le type trouve, ou nullptr.
		 */
		const NkTexKind *NkTexFindKind(const char *key);

		/**
		 * @fn NkTexNormalize
		 * @brief Minuscules sans accents (UTF-8 latin) : « Échelle_X » -> « echelle_x ».
		 * @param s Le texte, en UTF-8.
		 * @return Le texte en minuscules, sans accents.
		 */
		NkString NkTexNormalize(const char *s);

		/**
		 * @struct NkTexImage
		 * @brief Une image du graphe : 1 canal (gris) ou 3 (couleur lineaire), lignes du haut
		 * vers le bas, v croissant vers le bas comme les cartes existantes.
		 * @ingroup NKTexture
		 */
		struct NkTexImage {
				int32 w = 0, h = 0, channels = 0; ///< largeur, hauteur et nombre de canaux
				NkVector<float32> px; ///< les pixels, canaux entrelaces

				/**
				 * @fn Valid
				 * @brief L'image a-t-elle une taille et des canaux ?
				 * @return true si w, h et canaux sont tous positifs.
				 */
				bool Valid() const {
					return w > 0 && h > 0 && channels > 0;
				}

				/**
				 * @fn Create
				 * @brief Donne a l'image sa taille et son nombre de canaux, et dimensionne ses pixels.
				 * @param l La largeur, en pixels.
				 * @param ht La hauteur, en pixels.
				 * @param c Le nombre de canaux : 1 (gris) ou 3 (couleur).
				 */
				void Create(int32 l, int32 ht, int32 c);
				/**
				 * @fn Gray
				 * @brief La valeur grise d'un pixel : la luminance si l'image est en couleur.
				 * @param x La colonne, de 0 a w - 1 (non verifiee).
				 * @param y La ligne, de 0 a h - 1 (non verifiee).
				 * @return Le gris, ou 0,2126 r + 0,7152 v + 0,0722 b pour une image en couleur.
				 */
				float32 Gray(int32 x, int32 y) const;
				/**
				 * @fn Channel
				 * @brief Un canal d'un pixel ; une image grise rend son gris pour chaque canal.
				 * @param x La colonne, de 0 a w - 1 (non verifiee).
				 * @param y La ligne, de 0 a h - 1 (non verifiee).
				 * @param c Le canal, de 0 a 2 ; ignore si l'image n'a qu'un canal.
				 * @return La valeur du canal.
				 */
				float32 Channel(int32 x, int32 y, int32 c) const;
		};

		/**
		 * @struct NkTexMaps
		 * @brief Les quatre cartes d'une matiere, au standard glTF : couleur lineaire,
		 * normale dans 0..1 (convention OpenGL de NkMatieresProcedurales), ORM
		 * (r occlusion, g rugosite, b metal), hauteur 0..1.
		 * @ingroup NKTexture
		 */
		struct NkTexMaps {
				NkTexImage color, normal, orm, height; ///< les quatre cartes
				/**
				 * @brief Ce qui est plein (1) ou troue (0) : une feuille decoupee. VIDE quand la matiere ne dit rien de
				 * son opacite.
				 */
				NkTexImage opacity;
		};

		/**
		 * @fn NkTexReadColor
		 * @brief Une couleur « #rrggbb » (ou « r g b » de 0 a 1, lineaire) vers le lineaire.
		 * @param s Le texte : « #rrggbb », trois nombres, ou un nom (« brun », « bleu_nuit »).
		 * @param out Recoit la couleur lineaire.
		 * @return true si la couleur a ete lue ; false si le texte est nul ou illisible.
		 */
		bool NkTexReadColor(const char *s, float32 out[3]);
		/**
		 * @fn NkTexWriteColor
		 * @brief Une couleur lineaire vers « #rrggbb » (sRGB), chaque canal borne a 0..1.
		 * @param lin La couleur lineaire.
		 * @return Le texte « #rrggbb ».
		 */
		NkString NkTexWriteColor(const float32 lin[3]);
		/**
		 * @fn NkTexToSRGB
		 * @brief Un canal lineaire vers sRGB.
		 * @param c La valeur lineaire.
		 * @return La valeur sRGB.
		 */
		float32 NkTexToSRGB(float32 c);
		/**
		 * @fn NkTexTint
		 * @brief Tourne la teinte (degres), multiplie saturation et lumiere d'une couleur lineaire.
		 * @param in La couleur lineaire de depart.
		 * @param rotation La rotation de teinte, en degres.
		 * @param saturation Le facteur de saturation (1 : inchangee).
		 * @param light Le facteur de lumiere (1 : inchangee).
		 * @param out Recoit la couleur lineaire (trois valeurs).
		 */
		void NkTexTint(const float32 in[3], float32 rotation, float32 saturation, float32 light, float32 *out);
		/**
		 * @fn NkTexFromSRGB
		 * @brief Un canal sRGB vers le lineaire.
		 * @param c La valeur sRGB.
		 * @return La valeur lineaire.
		 */
		float32 NkTexFromSRGB(float32 c);

		/**
		 * @struct NkTexRampStop
		 * @brief Une rampe « 0 #101010 ; 0.5 #804020 ; 1 #ffffff » : positions croissantes.
		 * @ingroup NKTexture
		 */
		struct NkTexRampStop {
				float32 t = 0.f; ///< la position, de 0 a 1
				float32 c[3] = {0.f, 0.f, 0.f}; ///< la couleur, lineaire
		};

		/**
		 * @fn NkTexReadRamp
		 * @brief Lit une rampe « 0 #101010 ; 0.5 #804020 ; 1 #ffffff » : des positions de 0 a 1, croissantes, et leurs
		 * couleurs.
		 * @param s Le texte de la rampe.
		 * @param out Recoit les arrets ; videe avant d'etre remplie.
		 * @param error Si non nul, recoit la raison d'un refus.
		 * @return true si la rampe a de 1 a 32 arrets bien ordonnes ; false sinon.
		 */
		bool NkTexReadRamp(const char *s, NkVector<NkTexRampStop> &out, NkString *error = nullptr);

		/**
		 * @class NkTexEvaluator
		 * @brief Le calcul, avec une MEMOIRE PAR NOEUD : un noeud dont ni les reglages ni les
		 * entrees n'ont change garde son image (c'est ce qui rend l'apercu direct).
		 * @ingroup NKTexture
		 */
		class NkTexEvaluator {
			public:
				/**
				 * @brief La tuile en metres et le relief (reglage de la sortie, en millimetres)
				 * donnent la pente vraie des normales.
				 */
				float32 tileM = 1.f;
				/**
				 * @brief L'instant, en secondes, des noeuds animes (NkTexKind::time ; aucun a ce jour).
				 */
				float32 instant = 0.f;

				/**
				 * @fn Compute
				 * @brief Calcule tout le graphe en `size` x `size` (16 a 4096). `all` : aussi les
				 * noeuds que la sortie ne lit pas (les vignettes du canevas).
				 * @param g Le graphe de la matiere.
				 * @param size Le cote des cartes, en pixels (16 a 4096).
				 * @param out Recoit les cartes de la matiere.
				 * @param error Si non nul, recoit la raison d'un refus.
				 * @param all Vrai : calcule aussi les noeuds que la sortie ne lit pas.
				 * @return false si la taille est hors bornes, si le graphe a un cycle, un type inconnu, une entree sans
				 * image, ou s'il n'a pas de noeud sortie ; true sinon.
				 */
				bool Compute(const graph::NkNodeGraph &g, int32 size, NkTexMaps &out, NkString *error = nullptr,
							 bool all = false);
				/**
				 * @fn ImageOf
				 * @brief L'image d'un noeud a la derniere evaluation (nullptr : pas calculee).
				 * @param n Le noeud.
				 * @param output Le rang de sa sortie.
				 * @return L'image gardee en memoire, ou nullptr.
				 */
				const NkTexImage *ImageOf(graph::NkNodeId n, uint32 output = 0) const;

				/**
				 * @fn LastComputed
				 * @brief Le nombre de noeuds recalcules par le dernier Compute.
				 * @return Ce nombre.
				 */
				uint32 LastComputed() const {
					return mComputed;
				}

				/**
				 * @fn LastReused
				 * @brief Le nombre de noeuds repris de la memoire (inchanges) par le dernier Compute.
				 * @return Ce nombre.
				 */
				uint32 LastReused() const {
					return mReused;
				}

				/**
				 * @fn Forget
				 * @brief Vide la memoire par noeud : le prochain Compute refait tout.
				 */
				void Forget() {
					mCells.Clear();
				}

			private:
				struct Cell {
						graph::NkNodeId id = graph::NK_NODE_INVALID;
						uint64 key = 0;
						bool seen = false;
						NkTexImage img[NK_TEX_OUTPUTS_MAX];
				};

				NkVector<Cell> mCells;
				uint32 mComputed = 0, mReused = 0;
		};

		/**
		 * @fn NkTexSeam
		 * @brief L'ecart de RACCORD d'une image : le saut moyen entre le bord droit et le bord
		 * gauche (et haut / bas), divise par le saut moyen entre voisins interieurs.
		 * Environ 1 : sans couture ; au-dela de 2 : une couture se voit.
		 * @param im L'image a juger.
		 * @return L'ecart de raccord ; 0 si l'image est invalide ou plus petite que 8 x 8.
		 */
		float32 NkTexSeam(const NkTexImage &im);

		// ── VOIR SANS CARTE GRAPHIQUE (NkTexPreview.cpp) ──────────────────────────
		/**
		 * @fn NkTexSphere
		 * @brief La matiere sur une boule eclairee, `repeat` tuiles sur un demi-tour : le brillant et le
		 * relief ne se lisent pas sur une carte a plat. Couleur lineaire.
		 * @param c Les cartes de la matiere ; couleur, normale et orm doivent etre valides.
		 * @param size Le cote de l'image, en pixels (16 a 4096).
		 * @param repeat Le nombre de tuiles sur un demi-tour.
		 * @param out Recoit l'image, en couleur lineaire.
		 * @return false si une carte manque ou si la taille est hors bornes ; true sinon.
		 */
		bool NkTexSphere(const NkTexMaps &c, int32 size, float32 repeat, NkTexImage &out);
		/**
		 * @fn NkTexFlat
		 * @brief La matiere posee a plat, `times` x `times` tuiles, sous la meme lumiere que la boule ; trouee, elle
		 * laisse voir un fond clair.
		 * @param c Les cartes de la matiere ; couleur, normale et orm doivent etre valides.
		 * @param size Le cote de l'image, en pixels (16 a 4096).
		 * @param times Le nombre de tuiles sur chaque cote.
		 * @param out Recoit l'image, en couleur lineaire.
		 * @return false si une carte manque ou si la taille est hors bornes ; true sinon.
		 */
		bool NkTexFlat(const NkTexMaps &c, int32 size, float32 times, NkTexImage &out);
		/**
		 * @fn NkTexRepeat
		 * @brief La tuile repetee `times` x `times` : une couture ou une tache qui revient s'y voit.
		 * @param im La tuile.
		 * @param size Le cote de l'image, en pixels (16 au moins).
		 * @param times Le nombre de tuiles sur chaque cote (1 au moins).
		 * @param out Recoit l'image, avec les canaux de la tuile.
		 * @return false si la tuile est invalide, `times` < 1 ou `size` < 16 ; true sinon.
		 */
		bool NkTexRepeat(const NkTexImage &im, int32 size, int32 times, NkTexImage &out);

		/**
		 * @fn NkTexMutationNonPeriodic
		 * @brief CONTRE-EPREUVE des bancs : vrai, les bruits ne se replient plus au bord.
		 * @param active true pour casser le repli, false pour revenir au fonctionnement normal.
		 */
		void NkTexMutationNonPeriodic(bool active);

	} // namespace textures
} // namespace nkentseu

#endif // __NKENTSEU_NKGRAPH_NKTEXGRAPH_H__
