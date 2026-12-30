// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKCAMERADEMOS_CAMERAVIEWERDEMO_H__
#define __NKENTSEU_NKCAMERADEMOS_CAMERAVIEWERDEMO_H__
// =============================================================================
// CameraViewerDemo.h -- Demo 1 : visualiseur plein ecran d'une camera physique.
//
// Ouvre la camera d'index 0, affiche le flux video plein ecran dans une
// fenetre 1280x720 (texture mise a jour chaque frame). Raccourcis :
//   P     : prise de photo PNG (NkCameraSystem::SaveFrameToFile)
//   R     : demarre / arrete un enregistrement NK_Mode_Image_Sequence_Only
//   Echap : quitte la demo
// =============================================================================

#include "NKWindow/Core/NkEntry.h"

namespace nkentseu {
	namespace cameradem {

		// Entree principale de la demo viewer. La signature reproduit nkmain
		// pour conserver state.args si la demo veut parser des sous-options.
		int RunCameraViewerDemo(const NkEntryState &state);

	} // namespace cameradem
} // namespace nkentseu

#endif // __NKENTSEU_NKCAMERADEMOS_CAMERAVIEWERDEMO_H__
