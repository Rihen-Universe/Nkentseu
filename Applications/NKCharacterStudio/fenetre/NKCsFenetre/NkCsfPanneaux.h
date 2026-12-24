// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Applications/NKCharacterStudio/fenetre/NKCsFenetre/NkCsfPanneaux.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
//
// =============================================================================
//  LES DEUX PANNEAUX DE LA FENETRE DU STUDIO : LA VUE 3D ET LES REGLAGES (24/12/2026, nkavatar-createur-1)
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
// -----------------------------------------------------------------------------
#pragma once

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

			private:
				NkCsfPersonnage *mP = nullptr;
				NkVector<nkgui::NkRect> mRects;
				NkVector<uint8> mVisible;
				bool mOuvert[32] = {};
				bool mInit = false;
		};

	} // namespace studio
} // namespace nkentseu
