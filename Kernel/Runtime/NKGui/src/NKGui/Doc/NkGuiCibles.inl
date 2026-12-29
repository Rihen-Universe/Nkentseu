// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// -----------------------------------------------------------------------------
// @File    NkGuiCibles.inl
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiCibles.inl
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La cible courante : le défaut compilé, et la surcharge d'aperçu.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-cibles.md
 * @ingroup NKGui
 */

#ifndef NK_GUI_DOC_NKGUICIBLES_INL
#define NK_GUI_DOC_NKGUICIBLES_INL

namespace nkentseu {
	namespace nkgui {

		/**
		 * @fn NkGMutableTarget
		 * @brief ⚠️ UNE VARIABLE DE FONCTION, PAS UNE GLOBALE DE FICHIER. Un en-tête inclus
		 *    par plusieurs unités de compilation doit donner UNE SEULE cible : une
		 *    globale par unité aurait rendu l'aperçu vrai dans l'une et faux dans
		 *    l'autre, et le désaccord se serait vu en PIXELS, jamais dans un compteur.
		 *    C'est exactement la forme que prennent déjà les registres des jetons et
		 *    des icônes.
		 * @return La cible courante, modifiable, statique au processus ; NkGuiTarget::NK_GuiTarget_All au départ.
		 */
		inline NkGuiTarget &NkGMutableTarget() noexcept {
			static NkGuiTarget s = NkGuiTarget::NK_GuiTarget_All;
			return s;
		}

		inline NkGuiTarget NkGuiCurrentTarget() noexcept {
			const NkGuiTarget c = NkGMutableTarget();
			// `Toutes` veut dire « personne n'a rien imposé » : on rend ce que la
			// compilation dit. Mettre le défaut compilé DANS la variable à
			// l'initialisation aurait marché aussi — et aurait rendu impossible de
			// distinguer « l'hôte a demandé Bureau » de « on tourne sur un PC ».
			if (c == NkGuiTarget::NK_GuiTarget_All)
				return NkGuiCompiledTarget();
			return c;
		}

		inline void NkGuiSetTarget(NkGuiTarget c) noexcept {
			NkGMutableTarget() = c;
		}

	} // namespace nkgui
} // namespace nkentseu

#endif // NK_GUI_DOC_NKGUICIBLES_INL

// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
