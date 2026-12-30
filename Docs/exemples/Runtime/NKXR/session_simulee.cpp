/**
 * @file session_simulee.cpp
 * @brief Une session XR sur le casque SIMULÉ, sans fenêtre : la créer, la démarrer, vivre une frame (attendre, ouvrir,
 *        localiser les deux yeux, soumettre), puis la terminer comme l'exige un vrai casque (RequestExit, End).
 * @details Sans fenêtre, le simulateur tourne sur sa pose de départ (yeux à 1,70 m, regard vers -Z) et n'a aucune entrée :
 *          c'est ainsi que tournent les tests, et cet exemple ne demande aucun matériel.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKXR/NKXR.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::xr;

// Un nombre de mètres en millimètres entiers, pour une sortie qui se compare au caractère près.
static int32 Millimetres(float32 metres) {
	return int32(metres * 1000.f + (metres >= 0.f ? 0.5f : -0.5f));
}

int main() {
	NkXrSessionDesc desc;   // le backend par défaut est le simulateur
	desc.window = nullptr;  // sans fenêtre : pas d'entrées, pose de départ
	NkXrSession *session = NkXrSession::Create(desc);
	if (session == nullptr) {
		NkPrintln("session : refusee");
		return 1;
	}
	NkPrintln("systeme : {}", session->GetSystemInfo().systemName);

	// Le simulateur est READY dès sa création ; Begin le mène à FOCUSED, et l'application voit passer chaque état
	// par PollEvent, dans le même ordre qu'avec un vrai runtime.
	const bool begun = session->Begin();
	NkXrEvent event;
	uint32 changes = 0u;
	while (session->PollEvent(event)) {
		++changes;
	}
	NkPrintln("demarree : {} ; {} changements d'etat ; etat final {}", begun ? "oui" : "non", changes,
			  int32(session->GetState()));

	// Une frame : les poses se demandent pour l'instant d'affichage PRÉDIT, pas pour « maintenant ».
	NkXrFrameState frame;
	const bool waited = session->WaitFrame(frame);
	const bool opened = session->BeginFrame();
	NkXrView views[NK_XR_EYE_COUNT];
	const NkXrSpace stage(NkXrSpaceType::NK_XrSpaceType_Stage);
	const bool located = session->LocateViews(stage, frame.predictedDisplayTime, views);
	NkXrFrameEndInfo end;
	end.displayTime = frame.predictedDisplayTime;
	const bool submitted = session->EndFrame(end);
	NkPrintln("frame : attendue {}, ouverte {}, vues {}, soumise {}", waited ? "oui" : "non", opened ? "oui" : "non",
			  located ? "oui" : "non", submitted ? "oui" : "non");

	// Les deux yeux sont écartés de l'IPD (0,063 m par défaut), à hauteur des yeux, dans l'espace STAGE (sol).
	NkPrintln("oeil gauche x {} mm, oeil droit x {} mm, hauteur {} mm", Millimetres(views[0].position.x),
			  Millimetres(views[1].position.x), Millimetres(views[0].position.y));

	// La sortie : RequestExit mène à STOPPING, où End est permis.
	session->RequestExit();
	const bool ended = session->End();
	NkXrSession::Destroy(session);
	NkPrintln("terminee : {} ; pointeur remis a zero : {}", ended ? "oui" : "non", session == nullptr ? "oui" : "non");
	return (begun && waited && opened && located && submitted && ended) ? 0 : 1;
}
