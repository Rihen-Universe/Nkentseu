/**
 * @file NkPlanAppIlyana.h
 * @brief « DEMANDER À ILYANA » (26/12/2026).
 * @details Une phrase que les règles de NkPlanAppComprendre ne comprennent pas part chez le modèle choisi dans les réglages
 *          PARTAGÉS des fournisseurs de la famille (NKConverse : un serveur local ou distant, un modèle local ; les mêmes
 *          réglages que NkAnimaEditor, UnkenyEditor et NKCraft, dans <AppData>/Nkentseu/IA). Le modèle reçoit la description du
 *          niveau montré (chaque pièce : identifiant, nom, type, mesures) et les quatre verbes de NKPlan ; il doit rendre UNE
 *          ligne de verbe. Cette ligne est relue par NkPlanAppParseVerb, puis la chaîne d'avant ne change pas : essai sur une
 *          copie du document, aperçu, « Accepter ». Rien ne change dans le plan avant « Accepter ».
 *
 *          Le banc n'appelle jamais de modèle : NK_PLAN_IA_REPONSE donne une réponse écrite d'avance, qui passe par la MÊME
 *          lecture (NkPlanAppIlyanaParse) ; aucune demande n'est confiée à NKConverse (demandes=0).
 *          Contre-épreuves (NK_PLAN_DISPO_MUTATION) : ilyana_reponse_ignoree, ilyana_lecture_stricte, ilyana_applique_aussitot.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKConverse/NkConverseChatStream.h"

namespace nkentseu {
	namespace planapp {

		struct NkPlanAppProposition; // NkPlanAppDispositions.h (qui inclut cet en-tête : la disposition garde Ilyana)

		enum class NkPlanAppIlyanaPhase : nk_uint8 {
			NK_PlanAppIlyana_Idle = 0,
			NK_PlanAppIlyana_Waiting, ///< une demande est en vol
			NK_PlanAppIlyana_Delivered,  ///< la réponse est là (à lire)
			NK_PlanAppIlyana_Failure	  ///< rien n'est revenu : « raison » dit pourquoi
		};

		struct NkPlanAppIlyana {
				NkPlanAppIlyanaPhase phase = NkPlanAppIlyanaPhase::NK_PlanAppIlyana_Idle;
				NkString phrase;		   ///< la demande partie
				NkString reply;		   ///< ce que le modèle a écrit (ou la réponse écrite d'avance)
				NkString reason;		   ///< un échec : pourquoi (aucun modèle déclaré, serveur absent...)
				NkString instruction;		   ///< le message système de la dernière demande (la sonde le lit)
				nk_int32 roomsInstruction = 0; ///< les pièces du niveau nommées dans la consigne
				nk_int32 verbsInstruction = 0; ///< les verbes décrits dans la consigne
				/// les demandes confiées à NKConverse (son fil parle au fournisseur, ou refuse AVANT toute connexion : un
				/// modèle non choisi, une clé absente ; « diag » le dit). Ce n'est pas un compte de connexions.
				nk_int32 requests = 0;
				NkString diag;			   ///< le diagnostic de NKConverse pour la dernière demande (« ok », « modele absent »...)
				nk_int32 scriptedReplies = 0; ///< réponses écrites d'avance lues (bancs)
				bool toDeliver = false;	   ///< une réponse (ou un échec) attend d'être signalée par la trame
				// les fournisseurs partagés, lus à la première demande
				bool read = false;
				NkString folder;
				NkVector<converse::NkProviderSettings> providers;
				nk_int32 active = 0;
				converse::NkAIChatSend chatSend;
		};

		/// La consigne (message système) : le niveau montré, ses pièces, les quatre verbes, « une seule ligne ».
		NkString NkPlanAppIlyanaInstruction(const NkPlanAppState &e, nk_int32 *pieces = nullptr, nk_int32 *verbes = nullptr);
		/// Envoie la phrase. Faux si une demande est déjà en vol. Avec NK_PLAN_IA_REPONSE, la réponse écrite d'avance est
		/// prise aussitôt (aucun réseau) ; sans fournisseur déclaré, l'échec le dit.
		bool NkPlanAppIlyanaAsk(NkPlanAppIlyana &ia, const NkPlanAppState &e, const char *phrase);
		/// Une fois par image : récolte la réponse. Vrai une seule fois, à l'image où elle arrive (Rendue ou Echec).
		bool NkPlanAppIlyanaFrame(NkPlanAppIlyana &ia);
		/// Lit une réponse : la première ligne qui est un verbe de NKPlan (« porte ch esc »...), même entourée de prose,
		/// de guillemets ou d'accents graves, le verbe en majuscule ou accentué. Faux : aucun verbe lisible (p.raison).
		bool NkPlanAppIlyanaParse(const NkPlanAppState &e, const NkString &reponse, NkPlanAppProposition &p);
		/// Vrai sous la contre-épreuve « ilyana_applique_aussitot » : la proposition d'Ilyana passe sans « Accepter ».
		bool NkPlanAppIlyanaAppliesImmediately();

	} // namespace planapp
} // namespace nkentseu
