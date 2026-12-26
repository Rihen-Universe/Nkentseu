// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppIlyana.h — « DEMANDER À ILYANA » (26/12/2026).
//
// Une phrase que les règles de NkPlanAppComprendre ne comprennent pas part chez le modèle choisi dans les réglages
// PARTAGÉS des fournisseurs de la famille (NKConverse : un serveur local ou distant, un modèle local ; les mêmes
// réglages que NkAnimaEditor, UnkenyEditor et NKCraft, dans <AppData>/Nkentseu/IA). Le modèle reçoit la description du
// niveau montré (chaque pièce : identifiant, nom, type, mesures) et les quatre verbes de NKPlan ; il doit rendre UNE
// ligne de verbe. Cette ligne est relue par NkPlanAppLireVerbe, puis la chaîne d'avant ne change pas : essai sur une
// copie du document, aperçu, « Accepter ». Rien ne change dans le plan avant « Accepter ».
//
// Le banc n'appelle jamais de modèle : NK_PLAN_IA_REPONSE donne une réponse écrite d'avance, qui passe par la MÊME
// lecture (NkPlanAppIlyanaLire) ; aucune demande n'est confiée à NKConverse (demandes=0).
// Contre-épreuves (NK_PLAN_DISPO_MUTATION) : ilyana_reponse_ignoree, ilyana_lecture_stricte, ilyana_applique_aussitot.
// =============================================================================
#pragma once

#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKConverse/NkConverseChatFlux.h"

namespace nkentseu {
	namespace planapp {

		struct NkPlanAppProposition; // NkPlanAppDispositions.h (qui inclut cet en-tête : la disposition garde Ilyana)

		enum class NkPlanAppIlyanaPhase : nk_uint8 {
			NK_PlanAppIlyana_Repos = 0,
			NK_PlanAppIlyana_Attente, ///< une demande est en vol
			NK_PlanAppIlyana_Rendue,  ///< la réponse est là (à lire)
			NK_PlanAppIlyana_Echec	  ///< rien n'est revenu : « raison » dit pourquoi
		};

		struct NkPlanAppIlyana {
				NkPlanAppIlyanaPhase phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Repos;
				NkString phrase;		   ///< la demande partie
				NkString reponse;		   ///< ce que le modèle a écrit (ou la réponse écrite d'avance)
				NkString raison;		   ///< un échec : pourquoi (aucun modèle déclaré, serveur absent...)
				NkString consigne;		   ///< le message système de la dernière demande (la sonde le lit)
				nk_int32 consignePieces = 0; ///< les pièces du niveau nommées dans la consigne
				nk_int32 consigneVerbes = 0; ///< les verbes décrits dans la consigne
				/// les demandes confiées à NKConverse (son fil parle au fournisseur, ou refuse AVANT toute connexion : un
				/// modèle non choisi, une clé absente ; « diag » le dit). Ce n'est pas un compte de connexions.
				nk_int32 demandes = 0;
				NkString diag;			   ///< le diagnostic de NKConverse pour la dernière demande (« ok », « modele absent »...)
				nk_int32 envoisEcrits = 0; ///< réponses écrites d'avance lues (bancs)
				bool aRendre = false;	   ///< une réponse (ou un échec) attend d'être signalée par la trame
				// les fournisseurs partagés, lus à la première demande
				bool lus = false;
				NkString dossier;
				NkVector<converse::NkReglagesFournisseur> fournisseurs;
				nk_int32 actif = 0;
				converse::NkEnvoiChatIA envoi;
		};

		/// La consigne (message système) : le niveau montré, ses pièces, les quatre verbes, « une seule ligne ».
		NkString NkPlanAppIlyanaConsigne(const NkPlanAppEtat &e, nk_int32 *pieces = nullptr, nk_int32 *verbes = nullptr);
		/// Envoie la phrase. Faux si une demande est déjà en vol. Avec NK_PLAN_IA_REPONSE, la réponse écrite d'avance est
		/// prise aussitôt (aucun réseau) ; sans fournisseur déclaré, l'échec le dit.
		bool NkPlanAppIlyanaDemander(NkPlanAppIlyana &ia, const NkPlanAppEtat &e, const char *phrase);
		/// Une fois par image : récolte la réponse. Vrai une seule fois, à l'image où elle arrive (Rendue ou Echec).
		bool NkPlanAppIlyanaTrame(NkPlanAppIlyana &ia);
		/// Lit une réponse : la première ligne qui est un verbe de NKPlan (« porte ch esc »...), même entourée de prose,
		/// de guillemets ou d'accents graves, le verbe en majuscule ou accentué. Faux : aucun verbe lisible (p.raison).
		bool NkPlanAppIlyanaLire(const NkPlanAppEtat &e, const NkString &reponse, NkPlanAppProposition &p);
		/// Vrai sous la contre-épreuve « ilyana_applique_aussitot » : la proposition d'Ilyana passe sans « Accepter ».
		bool NkPlanAppIlyanaAppliqueAussitot();

	} // namespace planapp
} // namespace nkentseu
