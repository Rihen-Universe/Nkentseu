// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKConverse) : écrire son dorsal, tenir une conversation, en tirer une spécification.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à conversation.attendu.
// Aucun réseau, aucun modèle : les dorsaux de l'exemple rendent une réponse connue d'avance.

#include "NKConverse/NkConverse.h"
#include "NKConverse/NkConverseChat.h"
#include "NKContainers/String/NkPrint.h"
#include "NKCore/NkTypes.h"

using namespace nkentseu;
using namespace nkentseu::converse;

// [extrait:dorsal]
// Un dorsal reçoit une requête et remplit une réponse. Celui-ci répète la demande :
// il suffit pour voir passer une requête, sans modèle.
class DorsalEcho final : public NkIConverseBackend {
	public:
		bool Complete(const NkConverseRequest &req, NkConverseReply &out) override {
			mDerniereInvite = req.prompt; // l'invite réellement envoyée, que DerniereInvite() rendra
			out.text = NkString("écho : ");
			out.text.Append(req.demande);
			out.success = true;
			return true;
		}

		bool IsAvailable() const override {
			return true;
		}

		const char *Name() const override {
			return "echo";
		}
};
// [/extrait]

int main() {
	// [extrait:requete]
	// La requête porte l'invite et la demande ; la réponse dit si l'appel a réussi, et pourquoi sinon.
	DorsalEcho echo;
	NkConverseRequest req;
	req.prompt = NkString("Tu réponds en une phrase.");
	req.demande = NkString("Bonjour");

	NkConverseReply rep;
	const bool ok = echo.Complete(req, rep);
	NkPrintln("{} a répondu : {} (réussi : {})", echo.Name(), rep.text.CStr(), ok);
	NkPrintln("invite gardée : {}", echo.DerniereInvite().CStr());
	// [/extrait]

	// [extrait:conversation]
	// Le dorsal en conserve rend le texte qu'on lui a posé : toute la chaîne tourne, sans modèle.
	NkConverseBackendConserve conserve;
	conserve.canned = NkString("Combien de joueurs ?");

	NkConverseConversation conv;
	conv.sujet = NkString("un menu de jeu");
	NkString erreur;
	conv.Envoyer(&conserve, "Je veux un menu simple.", erreur);
	conv.Envoyer(&conserve, "Deux joueurs.", erreur);

	// Transcrire écrit un tour par ligne : « moi> ... » ou « ia> ... ».
	NkString transcription;
	conv.Transcrire(transcription);
	NkPrint("{}", transcription.CStr());
	NkPrintln("{} tours, {} appels au dorsal", conv.Count(), conserve.calls);
	// [/extrait]

	// [extrait:refus]
	// Un dorsal qui ne rend rien donne une erreur nommée, jamais une réponse vide prise pour bonne.
	// Le tour de l'humain reste dans la conversation : il a bien été dit.
	NkConverseBackendConserve muet; // canned vide
	const bool envoye = conv.Envoyer(&muet, "Et le son ?", erreur);
	NkPrintln("envoyé : {}", envoye);
	NkPrintln("erreur : {}", erreur.CStr());
	NkPrintln("{} tours", conv.Count());
	// [/extrait]

	// [extrait:specification]
	// Une spécification garde chaque phrase de l'humain comme exigence, et l'échange pour savoir d'où elle vient.
	NkSpecification spec;
	NkSpecification::DepuisConversation(conv, "menu-jeu", spec);
	NkPrintln("{} ({}) : {} exigences", spec.nom.CStr(), spec.titre.CStr(), spec.CountExigences());

	// Affiner demande au dorsal de reformuler l'échange, une exigence par ligne commençant par « - ».
	NkConverseBackendConserve redacteur;
	redacteur.canned = NkString("- Un menu simple\n- Deux joueurs\n- Le son réglable\n");
	NkString pourquoi;
	if (NkSpecification::Affiner(conv, &redacteur, spec, pourquoi)) {
		for (uint32 i = 0; i < spec.CountExigences(); ++i)
			NkPrintln("exigence {} : {}", i + 1, spec.exigences[i].CStr());
	}
	// [/extrait]

	// [extrait:fichier]
	// Ecrire rend le document « nkuispec 1 » ; Lire le relit dans une spécification neuve.
	NkString document;
	spec.Ecrire(document);
	NkSpecification relue;
	const bool lue = relue.Lire(document.CStr());
	NkPrintln("relue : {}, {} exigences, {} tours", lue, relue.CountExigences(), static_cast<uint32>(relue.tours.Size()));
	// [/extrait]
	return 0;
}
