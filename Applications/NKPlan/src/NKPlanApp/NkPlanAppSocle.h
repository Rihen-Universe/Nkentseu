// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppSocle.h — LE SOCLE DE DESIGN À L'ÉCRAN, pour les dispositions de NKPlan (25/12/2026).
//
// Il donne des NOMBRES et des RÈGLES (SOCLE_DESIGN_APPLICATIONS.md, à la racine du dossier de travail) à ce que
// dessinent les quatre dispositions choisies par Rodolf (A Atelier, A avec les règles, B Pas à pas, C Plan, volume et
// règles) :
//   - les jetons d'espacement (4 en 4) et d'arrondi ;
//   - la palette par RÔLES, en sombre neutre et en clair (le thème est choisi par la disposition) ;
//   - les polices Inter à leur taille et à leur graisse RÉELLES (400, 500, 600 : jamais de gras factice), chargées
//     une fois depuis Resources/Fonts/newfonts/ et téléversées par l'application ; sans elles, la police de
//     l'interface mise à l'échelle (le dessin reste juste, seule la graisse manque) ;
//   - les icônes au trait de 1,5 px, lues depuis les MÊMES chemins que les maquettes HTML (une boîte de 24) ;
//   - les composants : bouton (primaire, secondaire, discret, danger), bouton icône, pastille d'état (point + mot),
//     segment (choix parmi peu), puce, zone cliquable, carte, carte flottante, bulle, filet.
// Chaque composant interactif se déclare sous son nom à « poserCible » : la sonde des bancs le vise par « @<nom> »
// (NK_EVENEMENTS), comme les lignes du panneau d'origine. Aucun std::.
// =============================================================================
#pragma once

#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKGui/NKGui.h"

namespace nkentseu {
	namespace planapp {

		/// Les espacements du socle (base 4 px).
		struct NkPlanEspace {
				static constexpr float32 E1 = 4.f, E2 = 8.f, E3 = 12.f, E4 = 16.f, E6 = 24.f, E8 = 32.f, E12 = 48.f;
		};
		/// Les arrondis du socle (NkRadius).
		struct NkPlanRayon {
				static constexpr float32 Sm = 4.f, Md = 6.f, Lg = 10.f, Xl = 14.f;
		};

		/// La palette par rôles (SOCLE § 4) ; « claire » dit le thème.
		struct NkPlanPalette {
				nkgui::NkColor page, panneau, carte, eleve, saisie, bord, texte, discret, inactif;
				nkgui::NkColor accent, accentTexte, accentDoux, surAccent;
				nkgui::NkColor ok, attention, erreur, info, ia;
				nkgui::NkColor okDoux, attentionDoux, erreurDoux, infoDoux, iaDoux, neutreDoux;
				bool claire = false;
		};
		NkPlanPalette NkPlanPaletteSombre() noexcept;
		NkPlanPalette NkPlanPaletteClaire() noexcept;
		/// c mêlé à d dans la proportion t (0 : c ; 1 : d), alpha compris.
		nkgui::NkColor NkPlanMelange(const nkgui::NkColor &c, const nkgui::NkColor &d, float32 t) noexcept;
		/// c avec l'opacité a (0..255).
		nkgui::NkColor NkPlanAlpha(const nkgui::NkColor &c, nk_uint8 a) noexcept;

		/// Les rôles de texte (SOCLE § 3) : taille / interligne / graisse.
		enum class NkPlanTypo : nk_uint8 {
			NK_PlanTypo_Legende = 0,	///< 12 / 16 / 500
			NK_PlanTypo_Petit,			///< 13 / 18 / 400 (texte des éditeurs, denses)
			NK_PlanTypo_PetitMoyen,		///< 13 / 18 / 500
			NK_PlanTypo_PetitFort,		///< 13 / 18 / 600 (noms des pièces sur le plan)
			NK_PlanTypo_Corps,			///< 14 / 20 / 400
			NK_PlanTypo_Libelle,		///< 14 / 20 / 500
			NK_PlanTypo_SousTitre,		///< 16 / 24 / 600
			NK_PlanTypo_Titre,			///< 20 / 28 / 600
			NK_PlanTypo_Chiffre,		///< 28 / 32 / 600
			NK_PlanTypo_Heros,			///< 40 / 44 / 600
			NK_PlanTypo_Nombre
		};

		/// Téléverse l'atlas d'une police vers le rendu de l'application (le texId est celui de la police).
		using NkPlanTeleverser = bool (*)(void *u, const nkgui::NkGuiFont &f);
		/// Charge les polices du socle (une fois) ; « repli » est la police de l'interface, de taille « repliPx », prise
		/// pour tout rôle dont le fichier manque. Rend le nombre de polices réellement chargées (0 à 10).
		nk_int32 NkPlanSoclePolices(const nkgui::NkGuiFont *repli, float32 repliPx, NkPlanTeleverser t, void *u) noexcept;
		/// (banc) Faux : les polices du socle ne sont pas prises (contre-épreuve « polices_absentes »).
		bool NkPlanSoclePolicesPrises() noexcept;
		float32 NkPlanTexteLargeur(NkPlanTypo t, const char *s) noexcept;
		float32 NkPlanInterligne(NkPlanTypo t) noexcept;
		/// Le texte dans la ligne qui commence en (x, y) (haut de l'interligne du rôle) ; align 0 : x est le bord gauche,
		/// 1 : le centre, 2 : le bord droit ; maxW > 0 : abrégé par « … » s'il dépasse. Rend la largeur dessinée.
		float32 NkPlanTexte(nkgui::NkGuiDrawList &dl, NkPlanTypo t, float32 x, float32 y, const char *s, const nkgui::NkColor &c,
							int align = 0, float32 maxW = 0.f) noexcept;

		/// Une icône au trait, par son nom (fleche, piece, mur, porte, fenetre, cote, gomme, texte, annuler, retablir,
		/// niveaux, cube, plan, ville, quartier, parcelle, maison, pieceSeule, regles, plus, moins, plein, fermer,
		/// chevron, bas, coche, alerte, ia, recadrer, aimant, exporter, oeil, sens, escalier, envoyer, souris, recherche).
		/// « boite » : le carré de l'icône (16 ou 20 px). Faux : nom inconnu (rien n'est dessiné).
		bool NkPlanIcone(nkgui::NkGuiDrawList &dl, const char *nom, const nkgui::NkRect &boite, const nkgui::NkColor &c,
						 float32 trait = 1.5f) noexcept;

		/// Le contexte des composants pour une image.
		struct NkPlanSocle {
				nkgui::NkGuiContext *ui = nullptr;
				const NkPlanPalette *p = nullptr;
				void (*poserCible)(void *u, const char *nom, const nkgui::NkRect &r) = nullptr;
				void *u = nullptr;
				nkgui::NkGuiDrawList &DL() noexcept {
					return ui->DL();
				}
				void Cible(const char *nom, const nkgui::NkRect &r) noexcept {
					if (poserCible)
						poserCible(u, nom, r);
				}
		};

		enum class NkPlanGenre : nk_uint8 {
			NK_PlanGenre_Primaire = 0,
			NK_PlanGenre_Secondaire,
			NK_PlanGenre_Discret,
			NK_PlanGenre_Danger
		};
		enum class NkPlanTon : nk_uint8 {
			NK_PlanTon_Neutre = 0,
			NK_PlanTon_Info,
			NK_PlanTon_Ok,
			NK_PlanTon_Attention,
			NK_PlanTon_Erreur,
			NK_PlanTon_Ia
		};

		/// Une zone cliquable sans dessin (rend vrai au clic) ; elle se déclare sous « id ».
		bool NkPlanZone(NkPlanSocle &s, const char *id, const nkgui::NkRect &r, bool *survol = nullptr) noexcept;
		/// Un bouton du socle : libellé centré (Libelle), icône de 16 px à gauche si « icone ».
		bool NkPlanBouton(NkPlanSocle &s, const char *id, const nkgui::NkRect &r, const char *libelle, NkPlanGenre g,
						  const char *icone = nullptr, bool actif = true) noexcept;
		/// Largeur naturelle d'un bouton (12 px de marge de chaque côté, icône comprise).
		float32 NkPlanBoutonLargeur(const char *libelle, bool icone) noexcept;
		/// Un bouton icône carré ; « choisi » : fond accent doux et filet d'accent.
		bool NkPlanBoutonIcone(NkPlanSocle &s, const char *id, const nkgui::NkRect &r, const char *icone, bool choisi,
							   float32 tailleIcone = 20.f) noexcept;
		/// Une pastille d'état (point de 8 px + mot, 22 px de haut). Rend sa largeur.
		float32 NkPlanPastille(NkPlanSocle &s, float32 x, float32 y, NkPlanTon ton, const char *mot, bool point = true) noexcept;
		float32 NkPlanPastilleLargeur(const char *mot, bool point = true) noexcept;
		/// Un choix parmi peu : n options égales dans r ; vrai si « choisi » a changé.
		bool NkPlanSegment(NkPlanSocle &s, const char *id, const nkgui::NkRect &r, const char *const *options, nk_int32 n,
						   nk_int32 &choisi) noexcept;
		/// Une puce (28 px, arrondie) ; « largeur » reçoit sa largeur. Vrai au clic.
		bool NkPlanPuce(NkPlanSocle &s, const char *id, float32 x, float32 y, const char *mot, bool choisie, float32 *largeur = nullptr) noexcept;
		float32 NkPlanPuceLargeur(const char *mot) noexcept;
		/// Une carte posée (fond carte, filet de 1 px).
		void NkPlanCarte(NkPlanSocle &s, const nkgui::NkRect &r, float32 rayon = NkPlanRayon::Lg) noexcept;
		/// Une carte qui flotte (fond panneau, filet, ombre).
		void NkPlanFlottant(NkPlanSocle &s, const nkgui::NkRect &r, float32 rayon = NkPlanRayon::Lg) noexcept;
		/// Une bulle sombre (texte blanc), avec une touche en petite pastille si « touche ».
		void NkPlanBulle(NkPlanSocle &s, float32 x, float32 y, const char *texte, const char *touche = nullptr) noexcept;
		void NkPlanFiletH(NkPlanSocle &s, float32 x, float32 y, float32 w) noexcept;
		void NkPlanFiletV(NkPlanSocle &s, float32 x, float32 y, float32 h) noexcept;

	} // namespace planapp
} // namespace nkentseu
