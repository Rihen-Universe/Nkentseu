// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/fenetre/NKCsFenetre/NkCsfPanneaux.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES DEUX PANNEAUX DE LA FENETRE DU STUDIO : LA VUE 3D ET LES REGLAGES (24/12/2026)
// =============================================================================
//  LA VUE 3D (au centre). Le personnage dans une camera orbitale : glisser (bouton gauche) tourne autour, la molette
//  rapproche, le bouton du milieu deplace le point vise ; trois cadrages (Corps, Visage, Profil). Le dessin passe par
//  la liste de dessin 2D du kit (NKGui, un seul AddMesh par image) : les sommets sont projetes en perspective sur le
//  processeur, eclaires par sommet (lumiere principale, lumiere d'appoint et contre-jour lies a la camera, la peau
//  teintee par les ascendances du personnage), les faces de dos ecartees, les autres triees de l'arriere vers
//  l'avant (tri par seaux sur 16 bits). Ce chemin marche sous tous les dorsaux du kit, rendu logiciel compris, et ne
//  demande pas la carte : le rendu 3D complet (NKRenderer) viendra quand le kit saura l'heberger sans le modeleur.
//
//  LES REGLAGES (a droite). Un curseur par parametre du .nkparams, ranges par categorie (repliables), le nom lisible
//  tire de l'identifiant. Bouger un curseur reconstruit le personnage a l'image suivante (NkCsfPersonnage).
//  Le rectangle de chaque curseur est garde (le resolveur des sondes : « @c_<id> », « @c_<id>_g », « @c_<id>_d »).
//
//  LES CHEVEUX (24/12). Les reglages ont une categorie « Cheveux » : le style (une ligne par
//  coiffure livree, la choisie en surbrillance), la longueur et les deux melanines. La vue dessine les meches dans le
//  MEME tri que la peau : chaque segment de meche devient un ruban mince (deux triangles) a la profondeur de son
//  milieu, eclaire comme un cheveu (Kajiya et Kay : la lumiere depend de la tangente, pas d'une normale). Pour garder
//  l'image fluide, la vue dessine environ kSegmentsBudget rubans (kMechesVues meches au moins, kSegmentsVus segments
//  par meche au plus ; une boucle serree, un point par tour et la largeur de la boucle) : un echantillon du calcul, le
//  fichier .nkmeches garde tout. Points des sondes : « @s_<style> », « @h_<reglage>[_g|_d] ».
// -----------------------------------------------------------------------------
#pragma once

#include "NKCsFenetre/NkCsfCheveux.h"
#include "NKCsFenetre/NkCsfPersonnage.h"
#include "NKEditorKit/NkEditorKit.h"

namespace nkentseu {
	namespace studio {

		class NkCsfVue3D : public editorkit::NkEditorPanel {
			public:
				explicit NkCsfVue3D(NkCsfPersonnage *p) noexcept;
				void OnUI(editorkit::NkEditorFrameContext &ec) override;
				/// 0 le corps entier, 1 le visage, 2 le profil (le corps, vu du cote gauche).
				void Cadrer(int32 mode) noexcept;

				nkgui::NkRect zone{0.f, 0.f, 0.f, 0.f}; ///< la zone de la vue a la derniere image
				uint32 trianglesPeints = 0u;

			private:
				void Preparer(const nkgui::NkRect &a) noexcept;

				NkCsfPersonnage *mP = nullptr;
				float32 mLacet = 0.35f, mTangage = 0.08f, mDist = 3.f;
				math::NkVec3f mCible{0.f, 0.9f, 0.f};
				bool mCadre = false;
				// le cache : refait quand le maillage, la camera ou la zone changent
				uint32 mVersion = 0xFFFFFFFFu;
				float32 mCle[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
				NkVector<nkgui::NkVec2> mPts;
				NkVector<nkgui::NkColor> mCols;
				NkVector<float32> mProf;
				NkVector<uint32> mIdx;
				NkVector<uint32> mTmp;
				NkVector<uint16> mCles;
				NkVector<uint32> mCompte;

			public:
				/// (24/12) les cheveux a dessiner (nul : aucun) ; la vue les lit, ne les change pas
				const NkCsfCheveux *cheveux = nullptr;
				uint32 segmentsPeints = 0u; ///< les rubans de meches dessines a la derniere preparation
				static constexpr uint32 kMechesVues = 2500u;	   ///< au moins ce nombre de meches dessinees
				static constexpr uint32 kSegmentsVus = 16u;		   ///< au plus ce nombre de segments par meche
				// (24/12 vers 09 h 30) LA CAPACITE DE NKCANVAS : NkBatchRenderer2D garde 262 144 sommets et 393 216
				// indices ; un lot plus gros est ecrit au-dela et les triangles dessines en dernier (les plus proches,
				// apres le tri) tombaient : a 90 000 rubans (364 000 sommets) le visage disparaissait sous les cheveux
				// (planche2). La vue entiere (corps + rubans) reste sous kSommetsVue et kIndicesVue, et l'interface
				// garde de la place. Ligne d'avant : static constexpr uint32 kSegmentsBudget = 90000u;
				static constexpr uint32 kSegmentsBudget = 36000u; ///< (24/12) les rubans d'une image, environ
				static constexpr uint32 kSommetsVue = 200000u;	  ///< au plus : sommets du corps + 4 par ruban
				static constexpr uint32 kIndicesVue = 300000u;	  ///< au plus : 3 par face du corps + 6 par ruban

			private:
				uint32 mVersionCheveux = 0xFFFFFFFFu;
				/// Les rubans des meches (Preparer) : 4 sommets par segment, apres ceux du corps dans mPts / mCols ; leur
				/// profondeur est dans mProfRuban ; dans le tri, une entree >= kRuban designe le ruban (entree - kRuban).
				NkVector<float32> mProfRuban;
				static constexpr uint32 kRuban = 0x80000000u;
		};

		class NkCsfReglages : public editorkit::NkEditorPanel {
			public:
				explicit NkCsfReglages(NkCsfPersonnage *p) noexcept;
				void OnUI(editorkit::NkEditorFrameContext &ec) override;

				/// Le rectangle du curseur `id` a la derniere image ou il etait visible ; faux sinon.
				bool RectCurseur(const char *id, nkgui::NkRect &r) const noexcept;
				/// (24/12) Un point SUR LA PISTE du curseur `id` : `part` dans [0, 1] le long de la piste, ou < 0 pour la
				/// poignee (la valeur courante). Faux si le curseur n'a pas ete dessine a l'image precedente.
				bool PointCurseur(const char *id, float32 part, float32 &x, float32 &y) const noexcept;
				/// Une valeur a change depuis la derniere reconstruction.
				bool sale = false;

				/// (24/12) les cheveux : la categorie « Cheveux » n'apparait que si ce pointeur est pose
				NkCsfCheveux *cheveux = nullptr;
				/// Le style clique a cette image (0xFFFFFFFF : aucun) ; l'application le choisit (NkCsfCheveux::Choisir).
				uint32 styleDemande = 0xFFFFFFFFu;
				/// Le centre de la ligne du style `i` a la derniere image ; faux si la categorie etait repliee.
				bool PointStyle(uint32 i, float32 &x, float32 &y) const noexcept;
				/// Un point sur la piste d'un reglage des cheveux (`id` : longueur, eumelanine, pheomelanine), comme
				/// PointCurseur.
				bool PointCheveux(const char *id, float32 part, float32 &x, float32 &y) const noexcept;

			private:
				NkCsfPersonnage *mP = nullptr;
				NkVector<nkgui::NkRect> mRects;
				NkVector<uint8> mVisible;
				bool mOuvert[32] = {};
				bool mInit = false;
				bool mCheveuxOuvert = true;
				nkgui::NkRect mRectStyle[NkCsfCheveux::kNbStyles] = {};
				nkgui::NkRect mRectCheveux[3] = {};
				bool mCheveuxVisibles = false;
				void ReglagesCheveux(nkgui::NkGuiContext &ctx) noexcept;
		};

	} // namespace studio
} // namespace nkentseu
