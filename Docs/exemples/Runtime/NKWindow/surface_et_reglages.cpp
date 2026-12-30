/**
 * @file surface_et_reglages.cpp
 * @brief Exemple de la documentation (NKWindow) : les hints de surface et les masques de réglages auditables.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à surface_et_reglages.attendu.
 *        Aucune fenêtre n'est ouverte.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKWindow/Core/NkSurfaceHint.h"
#include "NKWindow/Core/NkWindowAudit.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

int main() {
	// [extrait:hints]
	// Un tableau compact de hints : on ajoute, on remplace, on lit avec une valeur par défaut.
	NkSurfaceHints hints;
	hints.Set(NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Visual_ID, 41);
	hints.Set(NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Visual_ID, 42);
	NkPrintln("nombre de hints : {}", hints.count);
	NkPrintln("visuel GLX : {}", static_cast<unsigned long long>(hints.Get(NkSurfaceHintKey::NK_SurfaceHintKey_GLX_Visual_ID)));
	NkPrintln("EGL présent : {}", hints.Has(NkSurfaceHintKey::NK_SurfaceHintKey_EGL_Display) ? "oui" : "non");
	hints.Clear();
	NkPrintln("après Clear : {}", hints.count);
	// [/extrait]

	// [extrait:masque]
	// Chaque réglage auditable a un bit ; on compose les masques avec |.
	const uint64 tenues = NK_WPROP(NK_WindowProp_Resizable) | NK_WPROP(NK_WindowProp_Frame);
	NkPrintln("réglage 0 : {}", NkWindowPropName(NkWindowProp::NK_WindowProp_Resizable));
	NkPrintln("Frame tenu : {}", (tenues & NkWindowPropBit(NkWindowProp::NK_WindowProp_Frame)) != 0 ? "oui" : "non");
	NkPrintln("Modal tenu : {}", (tenues & NkWindowPropBit(NkWindowProp::NK_WindowProp_Modal)) != 0 ? "oui" : "non");
	// [/extrait]
	return 0;
}
