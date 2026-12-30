/**
 * @file NkPlanAppSocle.h
 * @brief LE SOCLE DE DESIGN À L'ÉCRAN, pour les dispositions de NKPlan (25/12/2026).
 * @details Il donne des NOMBRES et des RÈGLES (SOCLE_DESIGN_APPLICATIONS.md, à la racine du dossier de travail) à ce que
 *          dessinent les quatre dispositions choisies par Rodolf (A Atelier, A avec les règles, B Pas à pas, C Plan, volume et
 *          règles) :
 *            - les jetons d'espacement (4 en 4) et d'arrondi ;
 *            - la palette par RÔLES, en sombre neutre et en clair (le thème est choisi par la disposition) ;
 *            - les polices Inter à leur taille et à leur graisse RÉELLES (400, 500, 600 : jamais de gras factice), chargées
 *              une fois depuis Resources/Fonts/newfonts/ et téléversées par l'application ; sans elles, la police de
 *              l'interface mise à l'échelle (le dessin reste juste, seule la graisse manque) ;
 *            - les icônes au trait de 1,5 px, lues depuis les MÊMES chemins que les maquettes HTML (une boîte de 24) ;
 *            - les composants : bouton (primaire, secondaire, discret, danger), bouton icône, pastille d'état (point + mot),
 *              segment (choix parmi peu), puce, zone cliquable, carte, carte flottante, bulle, filet.
 *          Chaque composant interactif se déclare sous son nom à « setTarget » : la sonde des bancs le vise par « @<nom> »
 *          (NK_EVENEMENTS), comme les lignes du panneau d'origine. Aucun std::.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKGui/NKGui.h"

namespace nkentseu {
	namespace planapp {

		/// Les espacements du socle (base 4 px).
		struct NkPlanSpace {
				static constexpr float32 E1 = 4.f, E2 = 8.f, E3 = 12.f, E4 = 16.f, E6 = 24.f, E8 = 32.f, E12 = 48.f;
		};
		/// Les arrondis du socle (NkRadius).
		struct NkPlanRadius {
				static constexpr float32 Sm = 4.f, Md = 6.f, Lg = 10.f, Xl = 14.f;
		};

		/// La palette par rôles (SOCLE § 4) ; « claire » dit le thème.
		struct NkPlanPalette {
				nkgui::NkColor page, panneau, card, eleve, input, edge, text, subtle, inactive;
				nkgui::NkColor accent, accentText, softAccent, surAccent;
				nkgui::NkColor ok, attention, error, info, ia;
				nkgui::NkColor okSoft, softAttention, softError, softInfo, aiSoft, softNeutral;
				bool light = false;
		};
		NkPlanPalette NkPlanDarkPalette() noexcept;
		NkPlanPalette NkPlanLightPalette() noexcept;
		/// c mêlé à d dans la proportion t (0 : c ; 1 : d), alpha compris.
		nkgui::NkColor NkPlanBlend(const nkgui::NkColor &c, const nkgui::NkColor &d, float32 t) noexcept;
		/// c avec l'opacité a (0..255).
		nkgui::NkColor NkPlanAlpha(const nkgui::NkColor &c, nk_uint8 a) noexcept;

		/// Les rôles de texte (SOCLE § 3) : taille / interligne / graisse.
		enum class NkPlanTextStyle : nk_uint8 {
			NK_PlanTextStyle_Caption = 0,	///< 12 / 16 / 500
			NK_PlanTextStyle_Small,			///< 13 / 18 / 400 (texte des éditeurs, denses)
			NK_PlanTextStyle_SmallMedium,		///< 13 / 18 / 500
			NK_PlanTextStyle_SmallStrong,		///< 13 / 18 / 600 (noms des pièces sur le plan)
			NK_PlanTextStyle_Body,			///< 14 / 20 / 400
			NK_PlanTextStyle_Label,		///< 14 / 20 / 500
			NK_PlanTextStyle_Subtitle,		///< 16 / 24 / 600
			NK_PlanTextStyle_Title,			///< 20 / 28 / 600
			NK_PlanTextStyle_Digit,		///< 28 / 32 / 600
			NK_PlanTextStyle_Hero,			///< 40 / 44 / 600
			NK_PlanTextStyle_Number
		};

		/// Téléverse l'atlas d'une police vers le rendu de l'application (le texId est celui de la police).
		using NkPlanUpload = bool (*)(void *u, const nkgui::NkGuiFont &f);
		/// Charge les polices du socle (une fois) ; « repli » est la police de l'interface, de taille « repliPx », prise
		/// pour tout rôle dont le fichier manque. Rend le nombre de polices réellement chargées (0 à 10).
		nk_int32 NkPlanBaseFonts(const nkgui::NkGuiFont *repli, float32 repliPx, NkPlanUpload t, void *u) noexcept;
		/// (banc) Faux : les polices du socle ne sont pas prises (contre-épreuve « polices_absentes »).
		bool NkPlanBaseFontsLoaded() noexcept;
		float32 NkPlanTextWidth(NkPlanTextStyle t, const char *s) noexcept;
		float32 NkPlanLeading(NkPlanTextStyle t) noexcept;
		/// Le texte dans la ligne qui commence en (x, y) (haut de l'interligne du rôle) ; align 0 : x est le bord gauche,
		/// 1 : le centre, 2 : le bord droit ; maxW > 0 : abrégé par « … » s'il dépasse. Rend la largeur dessinée.
		float32 NkPlanText(nkgui::NkGuiDrawList &dl, NkPlanTextStyle t, float32 x, float32 y, const char *s, const nkgui::NkColor &c,
							int align = 0, float32 maxW = 0.f) noexcept;

		/// Une icône au trait, par son nom (fleche, piece, mur, porte, fenetre, cote, gomme, texte, annuler, retablir,
		/// niveaux, cube, plan, ville, quartier, parcelle, maison, pieceSeule, regles, plus, moins, plein, fermer,
		/// chevron, bas, coche, alerte, ia, recadrer, aimant, exporter, oeil, sens, escalier, envoyer, souris, recherche).
		/// « boite » : le carré de l'icône (16 ou 20 px). Faux : nom inconnu (rien n'est dessiné).
		bool NkPlanIcon(nkgui::NkGuiDrawList &dl, const char *nom, const nkgui::NkRect &boite, const nkgui::NkColor &c,
						 float32 trait = 1.5f) noexcept;

		/// Le contexte des composants pour une image.
		struct NkPlanBase {
				nkgui::NkGuiContext *ui = nullptr;
				const NkPlanPalette *p = nullptr;
				void (*setTarget)(void *u, const char *nom, const nkgui::NkRect &r) = nullptr;
				void *u = nullptr;
				nkgui::NkGuiDrawList &DL() noexcept {
					return ui->DL();
				}
				void Target(const char *name, const nkgui::NkRect &r) noexcept {
					if (setTarget)
						setTarget(u, name, r);
				}
		};

		enum class NkPlanKind : nk_uint8 {
			NK_PlanKind_Primary = 0,
			NK_PlanKind_Secondary,
			NK_PlanKind_Subtle,
			NK_PlanKind_Danger
		};
		enum class NkPlanTone : nk_uint8 {
			NK_PlanTone_Neutral = 0,
			NK_PlanTone_Info,
			NK_PlanTone_Ok,
			NK_PlanTone_Attention,
			NK_PlanTone_Error,
			NK_PlanTone_Ai
		};

		/// Une zone cliquable sans dessin (rend vrai au clic) ; elle se déclare sous « id ».
		bool NkPlanZone(NkPlanBase &s, const char *id, const nkgui::NkRect &r, bool *survol = nullptr) noexcept;
		/// Un bouton du socle : libellé centré (Libelle), icône de 16 px à gauche si « icone ».
		bool NkPlanButton(NkPlanBase &s, const char *id, const nkgui::NkRect &r, const char *libelle, NkPlanKind g,
						  const char *icone = nullptr, bool actif = true) noexcept;
		/// Largeur naturelle d'un bouton (12 px de marge de chaque côté, icône comprise).
		float32 NkPlanButtonWidth(const char *libelle, bool icone) noexcept;
		/// Un bouton icône carré ; « choisi » : fond accent doux et filet d'accent.
		bool NkPlanButtonIcon(NkPlanBase &s, const char *id, const nkgui::NkRect &r, const char *icone, bool choisi,
							   float32 tailleIcone = 20.f) noexcept;
		/// Une pastille d'état (point de 8 px + mot, 22 px de haut). Rend sa largeur.
		float32 NkPlanBadge(NkPlanBase &s, float32 x, float32 y, NkPlanTone ton, const char *mot, bool point = true) noexcept;
		float32 NkPlanBadgeWidth(const char *mot, bool point = true) noexcept;
		/// Un choix parmi peu : n options égales dans r ; vrai si « choisi » a changé.
		bool NkPlanSegment(NkPlanBase &s, const char *id, const nkgui::NkRect &r, const char *const *options, nk_int32 n,
						   nk_int32 &choisi) noexcept;
		/// Une puce (28 px, arrondie) ; « largeur » reçoit sa largeur. Vrai au clic.
		bool NkPlanChip(NkPlanBase &s, const char *id, float32 x, float32 y, const char *mot, bool choisie, float32 *largeur = nullptr) noexcept;
		float32 NkPlanChipWidth(const char *mot) noexcept;
		/// Une carte posée (fond carte, filet de 1 px).
		void NkPlanCard(NkPlanBase &s, const nkgui::NkRect &r, float32 rayon = NkPlanRadius::Lg) noexcept;
		/// Une carte qui flotte (fond panneau, filet, ombre).
		void NkPlanFloatingPanel(NkPlanBase &s, const nkgui::NkRect &r, float32 rayon = NkPlanRadius::Lg) noexcept;
		/// Une bulle sombre (texte blanc), avec une touche en petite pastille si « touche ».
		void NkPlanBulle(NkPlanBase &s, float32 x, float32 y, const char *texte, const char *touche = nullptr) noexcept;
		void NkPlanRuleH(NkPlanBase &s, float32 x, float32 y, float32 w) noexcept;
		void NkPlanRuleV(NkPlanBase &s, float32 x, float32 y, float32 h) noexcept;

	} // namespace planapp
} // namespace nkentseu
