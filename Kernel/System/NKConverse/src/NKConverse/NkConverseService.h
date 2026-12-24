#pragma once
// -----------------------------------------------------------------------------
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// @File    Kernel/System/NKConverse/src/NKConverse/NkConverseService.h
// @Brief   LE SERVICE DE NOS MODÈLES (`NKIa servir`), comme `ollama serve` (19/12/2026, ilyana-partout-2).
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// Rodolf (19/12/2026 02:48) : « nos applications doivent avoir un moyent a eux de trouver nos agent [...] » ; « un peu
// comme l;e fait ollama ».
//
// CE QU'IL FAIT
//   - Il écoute sur 127.0.0.1 SEULEMENT (port 11488 par défaut) et parle le protocole d'Ollama :
//       GET  /                 « NKIa is running »
//       GET  /api/version      {"version":"..."}
//       GET  /api/tags         les modèles COMPLETS du magasin qu'un moteur sait calculer
//       GET  /api/ps           rien de gardé en mémoire aujourd'hui (la liste est vide)
//       POST /api/show         le manifeste et les capacités d'un modèle
//       POST /api/generate     {model, prompt, system, stream, options} : NDJSON, « response » morceau par morceau
//       POST /api/chat         {model, messages, stream, options}       : NDJSON, « message.content »
//     Toute application qui parle déjà à Ollama parle à nos modèles en changeant seulement l'adresse (NkIaDiscuter,
//     le panneau IA du kit, NKCode, un script Python).
//   - En démarrant, il ÉCRIT `<magasin de l'utilisateur>/service.txt` (adresse, pid) ; en s'arrêtant, il l'EFFACE.
//     NkIaServiceAdresse le lit et vérifie le pid : un service tué ne passe pas pour vivant.
//   - Il s'arrête à la demande : Arreter(), ou le fichier `<magasin>/service.stop` (`NKIa arreter`) qu'il guette.
//   - LE CALCUL PASSE PAR UN MOTEUR REMPLAÇABLE (NkIaMoteur) : pour chaque modèle, le premier moteur qui le « sait ».
//       NkIaMoteurEssai    une réponse FIXE, en morceaux : les bancs (aucun modèle chargé, aucune carte graphique) ;
//       NkIaMoteurOllama   les modèles du magasin d'Ollama (moteur = ollama), relayés à Ollama par NkIaDiscuter ;
//       NkIaMoteurCommande nos modèles (moteur = nkinfer) : une commande réglée (`moteur.nkinfer = ` dans
//                          reglages.txt, ou NK_IA_MOTEUR_NKINFER), lancée à chaque demande (NKBoltTrain --repondre).
//     Un seul calcul à la fois (une carte graphique) ; les listes répondent pendant un calcul.
//     PLUS TARD (après l'entraînement d'Ilyana, sur la carte) : un moteur NKInfer qui GARDE le modèle chargé.
//
// Contre-épreuves (NK_IA_MAGASIN_MUTATION) : service-garde-fichier (le fichier reste à l'arrêt), flux-entier (la
// réponse d'essai en un seul morceau), pid-ignore (un pid mort passe pour vivant), sans-repli (pas de repli NKIa sans
// service) ; chacune doit faire rougir tests/test_service.cpp.
// -----------------------------------------------------------------------------

/**
 * @file NkConverseService.h
 * @brief Le service de nos modèles (« NKIa servir »), au protocole d'Ollama, avec des moteurs remplaçables.
 * @ingroup ConverseModule
 */

#include "NKConverse/NkConverseFournisseurs.h"
#include "NKContainers/Functional/NkFunction.h"
#include "NKCore/NkAtomic.h"
#include "NKNetwork/Transport/NkSocket.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkScopedLock.h"
#include "NKThreading/NkThread.h"
#include "NKTime/NkChrono.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace nkentseu::converse {

	/** @brief Le port de notre service (Ollama : 11434 ; nous : 11488). */
	constexpr uint16 NK_IA_SERVICE_PORT = 11488u;

	// ═══════════════════════════════════════════════════════════════════════
	//  LA DEMANDE, telle que le service la passe au moteur
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Un message d'une demande au service : son rôle (system, user, assistant ou tool) et son contenu.
	 * @ingroup ConverseModule
	 */
	struct NkIaMessageService {
			NkString role; ///< system | user | assistant | tool
			NkString contenu;
	};
	/**
	 * @brief Une demande telle que le service la passe au moteur : le modèle demandé, les messages et les options de
	 *        calcul.
	 * Options à 0 (jetons, contexte) ou négative (température) : la valeur du moteur ou du modèle s'applique.
	 * @ingroup ConverseModule
	 */
	struct NkIaDemandeService {
			NkString modele; ///< le nom DEMANDÉ (« ilyana », « ilyana:latest »)
			NkVector<NkIaMessageService> messages;
			int32 tokens = 0;	///< options.num_predict ; 0 = celui du moteur
			int32 contexte = 0; ///< options.num_ctx ; 0 = celui du modèle
			float32 temperature = -1.f; ///< options.temperature ; < 0 = celle du moteur
	};
	/**
	 * @brief Reçoit chaque morceau de la réponse ; rend FAUX pour arrêter (le client est parti, le service s'arrête).
	 */
	using NkIaSurMorceau = nkentseu::NkFunction<bool(const NkString &)>;

	/**
	 * @brief LE MOTEUR : qui calcule. Le service ne sait rien de la carte, des poids ni des gabarits.
	 * @ingroup ConverseModule
	 */
	class NkIaMoteur {
		public:
			virtual ~NkIaMoteur() = default;
			/**
			 * @brief Le nom court du moteur (« essai », « ollama », « commande »).
			 * @return une chaîne constante.
			 */
			virtual const char *Nom() const = 0;
			/**
			 * @brief Dit si ce moteur sait calculer un modèle (d'après son champ « moteur = », un réglage
			 *        présent...).
			 * @param m le modèle du magasin.
			 * @return true si le moteur peut le calculer.
			 */
			virtual bool Sait(const NkIaModele &m) const = 0;
			/**
			 * @brief Calcule la réponse d'une demande, morceau par morceau.
			 * @param m le modèle à calculer.
			 * @param d la demande (messages et options).
			 * @param sur reçoit chaque morceau de texte ; rend false pour arrêter.
			 * @param erreur reçoit la raison d'un échec.
			 * @return false si rien n'a pu être calculé.
			 */
			virtual bool Generer(const NkIaModele &m, const NkIaDemandeService &d, const NkIaSurMorceau &sur,
								 NkString &erreur) = 0;
	};

	namespace servicedetail {
		/**
		 * @brief Dit si une contre-épreuve est demandée, par la même variable que le magasin
		 *        (NK_IA_MAGASIN_MUTATION).
		 * @param nom le nom de la contre-épreuve.
		 * @return true si la variable vaut ce nom.
		 */
		inline bool Muter(const char *nom) {
			return magasindetail::Mutation(nom);
		}
		/**
		 * @brief Le contenu du dernier message d'un rôle donné.
		 * @param d la demande.
		 * @param role le rôle cherché.
		 * @return le contenu, ou une chaîne vide s'il n'y en a pas.
		 */
		inline NkString Dernier(const NkIaDemandeService &d, const char *role) {
			for (usize i = d.messages.Size(); i > 0; --i)
				if (d.messages[i - 1].role == role)
					return d.messages[i - 1].contenu;
			return NkString();
		}
		/**
		 * @brief Écrit un entier signé en décimal.
		 * @param v la valeur.
		 * @return le texte décimal de v.
		 */
		inline NkString Entier(int64 v) {
			char b[32];
			snprintf(b, sizeof(b), "%lld", static_cast<long long>(v));
			return NkString(b);
		}
		/**
		 * @brief Remplace chaque occurrence d'un trou par une valeur.
		 * @param s le texte à modifier sur place.
		 * @param trou le motif à remplacer.
		 * @param val le texte mis à sa place.
		 */
		inline void Remplir(NkString &s, const char *trou, const NkString &val) {
			const NkString::SizeType lt = static_cast<NkString::SizeType>(strlen(trou));
			NkString::SizeType pos = 0;
			for (;;) {
				const NkString::SizeType i = s.Find(trou, pos);
				if (i == NkString::npos)
					break;
				s.Replace(i, lt, val.CStr());
				pos = i + val.Length();
			}
		}
		/**
		 * @brief Met un texte sur une ligne : les sauts de ligne deviennent des espaces, « | » devient « / », les
		 *        bords sont nettoyés.
		 * La barre est le séparateur de NKBoltTrain.
		 * @param t le texte.
		 * @return le texte sur une ligne.
		 */
		inline NkString SurUneLigne(const NkString &t) {
			NkString o;
			for (NkString::SizeType i = 0; i < t.Length(); ++i) {
				const char c = t[i];
				if (c == '\r')
					continue;
				o.Append(c == '\n' ? ' ' : (c == '|' ? '/' : c));
			}
			o.Trim();
			return o;
		}
		/**
		 * @brief L'heure UTC au format d'Ollama (« created_at », par exemple « 2026-12-24T14:05:00Z »).
		 * @return l'heure écrite.
		 */
		inline NkString Maintenant() {
			const time_t t = ::time(nullptr); // « time » seul désigne l'espace nkentseu::time
			struct tm g;
			memset(&g, 0, sizeof(g));
#if defined(_WIN32)
			(void)gmtime_s(&g, &t);
#else
			(void)gmtime_r(&t, &g);
#endif
			char b[40];
			snprintf(b, sizeof(b), "%04d-%02d-%02dT%02d:%02d:%02dZ", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour,
					 g.tm_min, g.tm_sec);
			return NkString(b);
		}
	} // namespace servicedetail

	// ═══════════════════════════════════════════════════════════════════════
	//  LES MOTEURS
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief LE MOTEUR D'ESSAI : une réponse FIXE (« Réponse d'essai de <modèle>, sans modèle chargé. »), un morceau par mot,
	 * pour que le flux se voie. Aucun poids lu, aucune carte. C'est un INSTRUMENT de banc, pas un bouchon de confort :
	 * il prouve toute la chaîne (service, protocole, flux, repli) de façon reproductible. Condition de retrait : aucune.
	 * @ingroup ConverseModule
	 */
	class NkIaMoteurEssai final : public NkIaMoteur {
		public:
			NkAtomicUInt32 appels{0u};

			/**
			 * @brief La réponse fixe du moteur d'essai pour un modèle.
			 * @param m le modèle.
			 * @return « Réponse d'essai de <nom complet>, sans modèle chargé. »
			 */
			static NkString Texte(const NkIaModele &m) {
				return NkString("Réponse d'essai de ") + m.NomComplet() + ", sans modèle chargé.";
			}
			const char *Nom() const override {
				return "essai";
			}
			bool Sait(const NkIaModele &) const override {
				return true;
			}
			bool Generer(const NkIaModele &m, const NkIaDemandeService &, const NkIaSurMorceau &sur, NkString &) override {
				(void)appels.FetchAdd(1u);
				const NkString t = Texte(m);
				if (servicedetail::Muter("flux-entier")) {
					(void)sur(t);
					return true;
				}
				NkString::SizeType a = 0;
				for (NkString::SizeType i = 1; i <= t.Length(); ++i)
					if (i == t.Length() || t[i] == ' ') {
						if (!sur(t.SubStr(a, i - a)))
							return true;
						a = i;
					}
				return true;
			}
	};

	/**
	 * @brief LE RELAIS VERS OLLAMA : un modèle du magasin d'Ollama (moteur = ollama) est calculé par Ollama lui-même, par le
	 * client de production (NkIaDiscuter). Adresse : `adresse`, sinon NK_IA_OLLAMA, sinon http://127.0.0.1:11434.
	 * @ingroup ConverseModule
	 */
	class NkIaMoteurOllama final : public NkIaMoteur {
		public:
			NkString adresse;

			/**
			 * @brief L'adresse du service Ollama qui calcule : le champ adresse, sinon NK_IA_OLLAMA, sinon
			 *        http://127.0.0.1:11434.
			 * @return l'adresse.
			 */
			NkString Adresse() const {
				if (!adresse.Empty())
					return adresse;
				const char *e = env::GetEnvVar("NK_IA_OLLAMA");
				return (e && *e) ? NkString(e) : NkString("http://127.0.0.1:11434");
			}
			const char *Nom() const override {
				return "ollama";
			}
			bool Sait(const NkIaModele &m) const override {
				return m.moteur == "ollama";
			}
			bool Generer(const NkIaModele &m, const NkIaDemandeService &d, const NkIaSurMorceau &sur,
						 NkString &erreur) override {
				NkReglagesFournisseur r;
				r.id = NkString("ollama-relais");
				r.genre = NkGenreFournisseur::NK_OLLAMA;
				r.adresse = Adresse();
				r.modele = m.NomComplet();
				if (d.contexte > 0)
					r.contexte = d.contexte;
				if (d.tokens > 0)
					r.sortieMax = d.tokens;
				if (d.temperature >= 0.f)
					r.temperature = d.temperature;
				NkRequeteIA q;
				q.outilsNatifs = false;
				for (usize i = 0; i < d.messages.Size(); ++i) {
					NkMessageIA x;
					const NkString &ro = d.messages[i].role;
					x.role = ro == "system"	   ? NkRoleIA::NK_SYSTEME
							 : ro == "assistant" ? NkRoleIA::NK_ASSISTANT
							 : ro == "tool"		 ? NkRoleIA::NK_OUTIL
												 : NkRoleIA::NK_UTILISATEUR;
					x.texte = d.messages[i].contenu;
					q.messages.PushBack(x);
				}
				NkReponseIA rep;
				bool continuer = true;
				NkAtomicBool annuler{false};
				const bool ok = NkIaDiscuter(
					r, NkString(), q, rep,
					[&](const NkString &t) {
						if (continuer && !sur(t)) {
							continuer = false;
							annuler.Store(true);
						}
					},
					&annuler);
				if (!ok && continuer) {
					erreur = NkString("Ollama (") + r.adresse + ") : " + rep.erreur;
					return false;
				}
				return true;
			}
	};

	/**
	 * @brief Moteur par commande : nos modèles (moteur = nkinfer aujourd'hui) calculés par un programme lancé à chaque
	 *        demande, d'après un gabarit à trous ({invite}, {sortie}, {poids}, {modele}...).
	 * @ingroup ConverseModule
	 * @note Explication longue (gabarit, trous, formats « texte » et « questions ») :
	 *       Docs/reference/fr/NKConverse/NkIaMoteurCommande.md.
	 */
	class NkIaMoteurCommande final : public NkIaMoteur {
		public:
			NkString moteur = NkString("nkinfer");
			NkString gabarit;
			NkString format;

			/**
			 * @brief Lit un réglage du moteur : la variable NK_IA_MOTEUR_<MOTEUR>[_<SUFFIXE>], sinon
			 *        « moteur.<moteur>[.<suffixe>] » du magasin.
			 * @param suffixe le suffixe du réglage (vide pour le gabarit lui-même).
			 * @return la valeur, ou une chaîne vide.
			 */
			NkString Reglage(const char *suffixe) const {
				NkString e("NK_IA_MOTEUR_");
				for (NkString::SizeType i = 0; i < moteur.Length(); ++i) {
					const char c = moteur[i];
					e.Append((c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c);
				}
				NkString r("moteur.");
				r.Append(moteur);
				if (*suffixe) {
					e.Append("_");
					e.Append(suffixe);
					r.Append(".");
					r.Append(suffixe);
				}
				const char *v = env::GetEnvVar(e.CStr());
				if (v && *v)
					return NkString(v);
				return NkIaReglageMagasin(r.CStr());
			}
			/**
			 * @brief Le gabarit de la commande : le champ gabarit, sinon le réglage du moteur.
			 * @return le gabarit, ou une chaîne vide.
			 */
			NkString Gabarit() const {
				return gabarit.Empty() ? Reglage("") : gabarit;
			}
			/**
			 * @brief Le format d'échange avec la commande : « texte » (par défaut) ou « questions » (NKBoltTrain
			 *        --repondre).
			 * @return le format.
			 */
			NkString Format() const {
				if (!format.Empty())
					return format;
				const NkString f = Reglage("FORMAT");
				return f.Empty() ? NkString("texte") : f;
			}
			const char *Nom() const override {
				return "commande";
			}
			bool Sait(const NkIaModele &m) const override {
				return m.moteur == moteur && !Gabarit().Empty();
			}

			/**
			 * @brief L'invite au format de NKBoltTrain --repondre, sur une ligne.
			 * L'échange d'avant (question, réponse) précède la dernière question, séparé par « => ».
			 * @param d la demande.
			 * @return la ligne à envoyer.
			 */
			static NkString Questions(const NkIaDemandeService &d) {
				using namespace servicedetail;
				NkString q;
				// L'échange d'avant (question, réponse) s'il existe : « q => r => q ».
				usize u = d.messages.Size();
				while (u > 0 && d.messages[u - 1].role != "user")
					--u;
				if (u >= 3 && d.messages[u - 2].role == "assistant" && d.messages[u - 3].role == "user") {
					q.Append(SurUneLigne(d.messages[u - 3].contenu));
					q.Append(" => ");
					q.Append(SurUneLigne(d.messages[u - 2].contenu));
					q.Append(" => ");
				}
				q.Append(SurUneLigne(Dernier(d, "user")));
				return NkString("1 | fr | discuter | ") + q + "\n";
			}
			/**
			 * @brief Lit la réponse de NKBoltTrain (« 1 | <réponse> », sauts de ligne échappés en « \n ») ; seule la
			 *        première ligne compte.
			 * @param sortie la sortie de la commande.
			 * @return la réponse, ou une chaîne vide si la sortie n'a pas cette forme.
			 */
			static NkString LireQuestions(const NkString &sortie) {
				const NkString::SizeType b = sortie.Find("| ");
				if (b == NkString::npos)
					return NkString();
				NkString o;
				for (NkString::SizeType i = b + 2; i < sortie.Length(); ++i) {
					const char c = sortie[i];
					if (c == '\\' && i + 1 < sortie.Length() && sortie[i + 1] == 'n') {
						o.Append('\n');
						++i;
					} else if (c == '\n' || c == '\r') {
						break; // une seule réponse demandée : la première ligne
					} else {
						o.Append(c);
					}
				}
				o.Trim();
				return o;
			}
			/**
			 * @brief La conversation en texte (format « texte ») : le message seul s'il n'y en a qu'un, sinon « rôle
			 *        : contenu » par message.
			 * @param d la demande.
			 * @return le texte à envoyer.
			 */
			static NkString Transcription(const NkIaDemandeService &d) {
				if (d.messages.Size() == 1)
					return d.messages[0].contenu;
				NkString t;
				for (usize i = 0; i < d.messages.Size(); ++i) {
					t.Append(d.messages[i].role);
					t.Append(" : ");
					t.Append(d.messages[i].contenu);
					t.Append("\n\n");
				}
				return t;
			}

			bool Generer(const NkIaModele &m, const NkIaDemandeService &d, const NkIaSurMorceau &sur,
						 NkString &erreur) override {
				using namespace servicedetail;
				NkString poids, adaptateur;
				if (const NkIaFichierModele *f = m.Fichier("poids"))
					poids = f->resolu;
				if (m.format == "adaptateur") {
					if (const NkIaFichierModele *a = m.Fichier("adaptateur"))
						adaptateur = a->resolu;
					NkVector<NkIaModele> ms;
					NkIaChercherModeles(ms);
					const int32 b = NkIaTrouverModele(ms, m.base.CStr());
					if (b < 0 || !ms[static_cast<usize>(b)].complet) {
						erreur = NkString("la base « ") + m.base + " » de " + m.NomComplet() + " est absente ou incomplète";
						return false;
					}
					if (const NkIaFichierModele *bp = ms[static_cast<usize>(b)].Fichier("poids"))
						poids = bp->resolu;
				}
				NkString g = Gabarit();
				if (g.Empty()) {
					erreur = NkString("aucune commande pour le moteur « ") + moteur + " » (moteur." + moteur +
							 " = ... dans reglages.txt)";
					return false;
				}
				Remplir(g, "{poids}", poids);
				Remplir(g, "{adaptateur}", adaptateur);
				Remplir(g, "{modele}", m.NomComplet());
				Remplir(g, "{tokens}", Entier(d.tokens > 0 ? d.tokens : 256));
				Remplir(g, "{contexte}", Entier(d.contexte > 0 ? d.contexte : (m.contexte > 0 ? m.contexte : 4096)));
				const bool questions = Format() == "questions";
				NkConverseRequest req;
				req.prompt = questions ? Questions(d) : Transcription(d);
				NkConverseBackendProcessus p;
				p.nom = NkString("nkia-") + moteur;
				p.gabarit = g;
				p.invitePath = transportdetail::FichierTemporaire("nkia_invite.txt");
				p.sortiePath = transportdetail::FichierTemporaire("nkia_sortie.txt");
				NkConverseReply out;
				const bool ok = p.Complete(req, out);
				NkFile::Delete(p.invitePath.CStr());
				NkFile::Delete(p.sortiePath.CStr());
				if (!ok) {
					erreur = out.error;
					return false;
				}
				const NkString texte = questions ? LireQuestions(out.text) : out.text;
				if (texte.Empty()) {
					erreur = NkString("le moteur « ") + moteur + " » a rendu une réponse vide";
					return false;
				}
				(void)sur(texte);
				return true;
			}
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LE SERVICE
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Le service local de nos modèles (« NKIa servir ») : il parle le protocole d'Ollama sur 127.0.0.1.
	 * Chaque modèle complet du magasin est calculé par le premier moteur qui le sait. Le service écrit service.txt
	 * (adresse, pid) au démarrage et guette service.stop.
	 * @ingroup ConverseModule
	 */
	class NkIaService {
		public:
			/** @brief Les moteurs, dans l'ordre, NON possédés : le premier qui sait un modèle le calcule. */
			NkVector<NkIaMoteur *> moteurs;
			/** @brief Vrai : service.txt est écrit dans le magasin de l'utilisateur, et service.stop y est guetté. */
			bool ecrireFichier = true;
			NkString version = NkString("0.1.0");

			NkIaService() = default;
			NkIaService(const NkIaService &) = delete;
			NkIaService &operator=(const NkIaService &) = delete;
			~NkIaService() {
				Arreter();
			}

			/**
			 * @brief Démarre l'écoute et le fil du service.
			 * @param port le port d'écoute ; 0 : le premier libre de 39480 à 39520 (pour les bancs).
			 * @param erreur reçoit la raison d'un refus.
			 * @return false si un autre service vivant a écrit service.txt, ou si le port est pris.
			 */
			bool Demarrer(uint16 port, NkString &erreur) {
				Arreter();
				if (ecrireFichier) {
					NkString a;
					uint32 pid = 0u;
					if (NkIaLireFichierService(a, pid) && pid != 0u && pid != NkIaPidCourant() && NkIaProcessusVivant(pid)) {
						erreur = NkString("un service tourne déjà : ") + a + " (pid " + servicedetail::Entier(pid) +
								 ") ; « NKIa arreter » l'arrête";
						return false;
					}
				}
				(void)net::NkSocket::PlatformInit();
				const uint32 premier = port ? port : 39480u;
				const uint32 dernier = port ? port : 39520u;
				for (uint32 p = premier; p <= dernier; ++p) {
					if (mEcoute.Create(net::NkAddress::Loopback(static_cast<uint16>(p)), net::NkSocket::Type::NK_TCP) !=
						net::NkNetResult::NK_NET_OK)
						continue;
					if (mEcoute.Listen(16u) != net::NkNetResult::NK_NET_OK) {
						mEcoute.Close();
						continue;
					}
					(void)mEcoute.SetNonBlocking(true);
					mPort = static_cast<uint16>(p);
					break;
				}
				if (mPort == 0u) {
					erreur = port ? NkString("le port ") + servicedetail::Entier(port) + " de 127.0.0.1 est pris"
								  : NkString("aucun port libre sur 127.0.0.1");
					return false;
				}
				if (ecrireFichier) {
					const NkString u = NkIaMagasinUtilisateur();
					if (!NkDirectory::Exists(u.CStr()))
						(void)NkDirectory::CreateRecursive(u.CStr());
					const NkString stop = magasindetail::Joindre(u, "service.stop");
					if (NkFile::Exists(stop.CStr()))
						NkFile::Delete(stop.CStr());
					const NkString t = NkString("# Écrit par NKIa servir à son démarrage, effacé à son arrêt.\nadresse = ") +
									   Adresse() + "\npid = " + servicedetail::Entier(NkIaPidCourant()) + "\n";
					if (!NkFile::WriteAllText(NkIaFichierService().CStr(), t.CStr())) {
						erreur = NkString("service.txt non écrit dans ") + u;
						mEcoute.Close();
						mPort = 0u;
						return false;
					}
				}
				mStop.Store(false);
				mArretDemande.Store(false);
				mFil = new threading::NkThread([this](void *) { Boucle(); });
				return true;
			}

			/**
			 * @brief Arrête l'écoute, attend les demandes en cours (elles s'arrêtent au morceau suivant), efface service.txt
			 * (s'il est le sien) et service.stop.
			 */
			void Arreter() {
				mStop.Store(true);
				if (mFil) {
					mFil->Join();
					delete mFil;
					mFil = nullptr;
				}
				Ramasser(true);
				mEcoute.Close();
				if (mPort != 0u && ecrireFichier && !servicedetail::Muter("service-garde-fichier")) {
					NkString a;
					uint32 pid = 0u;
					if (NkIaLireFichierService(a, pid) && pid == NkIaPidCourant() && a == Adresse())
						NkFile::Delete(NkIaFichierService().CStr());
					const NkString stop = magasindetail::Joindre(NkIaMagasinUtilisateur(), "service.stop");
					if (NkFile::Exists(stop.CStr()))
						NkFile::Delete(stop.CStr());
				}
				mPort = 0u;
			}

			/**
			 * @brief Dit si le service tourne.
			 * @return true entre Demarrer et Arreter.
			 */
			bool Tourne() const {
				return mFil != nullptr;
			}
			/**
			 * @brief Le port d'écoute.
			 * @return le port, ou 0 si le service est arrêté.
			 */
			uint16 Port() const {
				return mPort;
			}
			/**
			 * @brief L'adresse du service : « http://127.0.0.1:<port> ».
			 * @return l'adresse.
			 */
			NkString Adresse() const {
				return NkString("http://127.0.0.1:") + servicedetail::Entier(mPort);
			}
			/**
			 * @brief Dit si le fichier service.stop a été vu (« NKIa arreter ») ; le propriétaire appelle alors
			 *        Arreter().
			 * @return true si l'arrêt est demandé.
			 */
			bool ArretDemande() const {
				return mArretDemande.Load();
			}
			/**
			 * @brief Le nombre de conversations calculées (generate et chat).
			 * @return le compte.
			 */
			uint32 Conversations() const {
				return mConversations.Load();
			}
			/**
			 * @brief Les modèles que ce service sait calculer : complets dans le magasin, et sus par un moteur.
			 * @param out vidé, puis reçoit les modèles.
			 */
			void Modeles(NkVector<NkIaModele> &out) const {
				out.Clear();
				NkVector<NkIaModele> ms;
				NkIaChercherModeles(ms);
				for (usize i = 0; i < ms.Size(); ++i)
					if (ms[i].complet && Moteur(ms[i]))
						out.PushBack(ms[i]);
			}
			/**
			 * @brief Le moteur qui calcule un modèle : le premier de la liste qui le sait.
			 * @param m le modèle.
			 * @return le moteur, ou nullptr si aucun ne le sait.
			 */
			NkIaMoteur *Moteur(const NkIaModele &m) const {
				for (usize i = 0; i < moteurs.Size(); ++i)
					if (moteurs[i] && moteurs[i]->Sait(m))
						return moteurs[i];
				return nullptr;
			}

		private:
			struct Connexion {
					net::NkSocket s;
					threading::NkThread *fil = nullptr;
					NkAtomicBool fini{false};
			};

			net::NkSocket mEcoute;
			uint16 mPort = 0u;
			threading::NkThread *mFil = nullptr;
			NkAtomicBool mStop{false};
			NkAtomicBool mArretDemande{false};
			NkAtomicUInt32 mConversations{0u};
			threading::NkMutex mCalcul; ///< un seul calcul à la fois (une carte graphique)
			NkVector<Connexion *> mConnexions;

			void Ramasser(bool tous) {
				for (usize i = mConnexions.Size(); i > 0; --i) {
					Connexion *c = mConnexions[i - 1];
					if (!tous && !c->fini.Load())
						continue;
					if (c->fil) {
						c->fil->Join();
						delete c->fil;
					}
					delete c;
					mConnexions.Erase(mConnexions.Begin() + (i - 1));
				}
			}

			void Boucle() {
				Connexion *c = new Connexion();
				uint32 tours = 0u;
				while (!mStop.Load()) {
					net::NkAddress de;
					if (mEcoute.Accept(c->s, de) == net::NkNetResult::NK_NET_OK && c->s.IsValid()) {
						(void)c->s.SetNonBlocking(false);
						Connexion *x = c;
						x->fil = new threading::NkThread([this, x](void *) {
							Servir(x->s);
							x->s.Close();
							x->fini.Store(true);
						});
						mConnexions.PushBack(x);
						c = new Connexion();
						continue;
					}
					Ramasser(false);
					if (ecrireFichier && (++tours % 50u) == 0u) {
						const NkString stop = magasindetail::Joindre(NkIaMagasinUtilisateur(), "service.stop");
						if (NkFile::Exists(stop.CStr()))
							mArretDemande.Store(true);
					}
					NkChrono::Sleep(static_cast<int64>(5));
				}
				delete c;
			}

			// ── HTTP ──
			static bool Envoyer(net::NkSocket &s, const NkString &t) {
				return t.Empty() || s.Send(t.CStr(), static_cast<uint32>(t.Length())) == net::NkNetResult::NK_NET_OK;
			}
			static void Repondre(net::NkSocket &s, uint32 statut, const char *type, const NkString &corps) {
				char b[256];
				snprintf(b, sizeof(b), "HTTP/1.1 %u %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n\r\n",
						 static_cast<unsigned>(statut),
						 statut == 200u ? "OK" : (statut == 404u ? "Not Found" : (statut == 400u ? "Bad Request" : "Error")),
						 type, static_cast<unsigned>(corps.Length()));
				(void)Envoyer(s, NkString(b));
				(void)Envoyer(s, corps);
			}
			static void Erreur(net::NkSocket &s, uint32 statut, const NkString &message) {
				NkString j("{\"error\":");
				NkJsonChaine(message, j);
				j.Append("}");
				Repondre(s, statut, "application/json; charset=utf-8", j);
			}
			static bool DebutFlux(net::NkSocket &s) {
				return Envoyer(s, NkString("HTTP/1.1 200 OK\r\nContent-Type: application/x-ndjson\r\nTransfer-Encoding: "
										   "chunked\r\nConnection: close\r\n\r\n"));
			}
			static bool Morceau(net::NkSocket &s, const NkString &d) {
				char b[24];
				snprintf(b, sizeof(b), "%X\r\n", static_cast<unsigned>(d.Length()));
				NkString m(b);
				m.Append(d);
				m.Append("\r\n");
				return Envoyer(s, m);
			}
			static void FinFlux(net::NkSocket &s) {
				(void)Envoyer(s, NkString("0\r\n\r\n"));
			}
			static NkString Entete(const NkString &entetes, const char *nom) {
				NkString bas = entetes;
				bas.ToLower();
				NkString cle("\r\n");
				cle.Append(nom);
				cle.Append(":");
				const NkString::SizeType i = bas.Find(cle.CStr());
				if (i == NkString::npos)
					return NkString();
				const NkString::SizeType a = i + cle.Length();
				const NkString::SizeType f = entetes.Find("\r\n", a);
				NkString v = entetes.SubStr(a, (f == NkString::npos ? entetes.Length() : f) - a);
				v.Trim();
				return v;
			}

			// ── LE JSON D'OLLAMA ──
			static void Details(const NkIaModele &m, NkString &j) {
				j.Append("{\"parent_model\":");
				NkJsonChaine(m.base, j);
				j.Append(",\"format\":");
				NkJsonChaine(m.format == "adaptateur" ? NkString("gguf") : m.format, j);
				j.Append(",\"family\":");
				NkJsonChaine(m.architecture, j);
				j.Append(",\"families\":[");
				NkJsonChaine(m.architecture, j);
				j.Append("],\"parameter_size\":\"\",\"quantization_level\":\"\"}");
			}
			static int64 Taille(const NkIaModele &m) {
				int64 s = 0;
				for (usize i = 0; i < m.fichiers.Size(); ++i)
					s += m.fichiers[i].taille;
				return s;
			}
			/** @brief Une ligne du flux, ou la réponse entière (`fin`). */
			static NkString Ligne(bool chat, const NkString &modele, const NkString &contenu, bool fin, uint32 morceaux,
								  int64 ns) {
				NkString l("{\"model\":");
				NkJsonChaine(modele, l);
				l.Append(",\"created_at\":");
				NkJsonChaine(servicedetail::Maintenant(), l);
				if (chat) {
					l.Append(",\"message\":{\"role\":\"assistant\",\"content\":");
					NkJsonChaine(contenu, l);
					l.Append("}");
				} else {
					l.Append(",\"response\":");
					NkJsonChaine(contenu, l);
				}
				if (!fin) {
					l.Append(",\"done\":false}");
					return l;
				}
				l.Append(",\"done\":true,\"done_reason\":\"stop\",\"total_duration\":");
				l.Append(servicedetail::Entier(ns));
				l.Append(",\"prompt_eval_count\":0,\"eval_count\":");
				l.Append(servicedetail::Entier(morceaux));
				l.Append("}");
				return l;
			}

			void Tags(net::NkSocket &s) const {
				NkVector<NkIaModele> ms;
				Modeles(ms);
				NkString j("{\"models\":[");
				const NkString quand = servicedetail::Maintenant();
				for (usize i = 0; i < ms.Size(); ++i) {
					const NkIaModele &m = ms[i];
					if (i)
						j.Append(',');
					j.Append("{\"name\":");
					NkJsonChaine(m.NomComplet(), j);
					j.Append(",\"model\":");
					NkJsonChaine(m.NomComplet(), j);
					j.Append(",\"modified_at\":");
					NkJsonChaine(quand, j);
					j.Append(",\"size\":");
					j.Append(servicedetail::Entier(Taille(m)));
					j.Append(",\"digest\":");
					const NkIaFichierModele *f = m.Fichier(m.format == "adaptateur" ? "adaptateur" : "poids");
					NkJsonChaine(f ? f->empreinte : NkString(), j);
					j.Append(",\"details\":");
					Details(m, j);
					j.Append("}");
				}
				j.Append("]}");
				Repondre(s, 200u, "application/json; charset=utf-8", j);
			}

			/**
			 * @brief Le modèle demandé : -1 et la réponse 404 (le texte d'Ollama, que NkIaDiscuter reconnaît) s'il
			 *        manque.
			 */
			int32 Trouver(net::NkSocket &s, const NkString &nom, NkVector<NkIaModele> &ms) const {
				NkIaChercherModeles(ms);
				const int32 i = NkIaTrouverModele(ms, nom.CStr());
				if (i >= 0 && ms[static_cast<usize>(i)].complet && Moteur(ms[static_cast<usize>(i)]))
					return i;
				NkString e = NkString("model \"") + nom + "\" not found, try pulling it first";
				if (i >= 0 && !ms[static_cast<usize>(i)].complet)
					e = e + " (NKIa : incomplet, " + ms[static_cast<usize>(i)].motif + ")";
				else if (i >= 0)
					e = e + " (NKIa : aucun moteur ne sait le calculer ; moteur = " + ms[static_cast<usize>(i)].moteur + ")";
				Erreur(s, 404u, e);
				return -1;
			}

			void Show(net::NkSocket &s, const NkJsonDoc &d) const {
				NkString nom = d.TexteDe(d.Racine(), "model");
				if (nom.Empty())
					nom = d.TexteDe(d.Racine(), "name");
				NkVector<NkIaModele> ms;
				const int32 i = Trouver(s, nom, ms);
				if (i < 0)
					return;
				const NkIaModele &m = ms[static_cast<usize>(i)];
				NkString j("{\"license\":");
				NkJsonChaine(m.licence, j);
				j.Append(",\"modelfile\":");
				NkJsonChaine(NkIaEcrireManifeste(m), j);
				j.Append(",\"parameters\":\"\",\"template\":\"\",\"details\":");
				Details(m, j);
				j.Append(",\"model_info\":{\"general.architecture\":");
				NkJsonChaine(m.architecture, j);
				j.Append("},\"capabilities\":[\"completion\"]}");
				Repondre(s, 200u, "application/json; charset=utf-8", j);
			}

			void Calculer(net::NkSocket &s, const NkJsonDoc &doc, bool chat) {
				const int32 r = doc.Racine();
				NkIaDemandeService d;
				d.modele = doc.TexteDe(r, "model");
				NkVector<NkIaModele> ms;
				const int32 i = Trouver(s, d.modele, ms);
				if (i < 0)
					return;
				const NkIaModele &m = ms[static_cast<usize>(i)];
				if (chat) {
					const int32 outils = doc.Membre(r, "tools");
					if (doc.EstTableau(outils) && doc.Taille(outils) > 0u) {
						// Le texte exact d'Ollama : l'hôte repasse alors aux outils décrits en texte.
						Erreur(s, 400u, NkString("registry.ollama.ai/library/") + d.modele + " does not support tools");
						return;
					}
					const int32 msgs = doc.Membre(r, "messages");
					for (uint32 k = 0; k < doc.Taille(msgs); ++k) {
						const int32 x = doc.Element(msgs, k);
						NkIaMessageService e;
						e.role = doc.TexteDe(x, "role", "user");
						e.contenu = doc.TexteDe(x, "content");
						d.messages.PushBack(e);
					}
				} else {
					const NkString sys = doc.TexteDe(r, "system"), prompt = doc.TexteDe(r, "prompt");
					if (!sys.Empty()) {
						NkIaMessageService e;
						e.role = NkString("system");
						e.contenu = sys;
						d.messages.PushBack(e);
					}
					if (!prompt.Empty()) {
						NkIaMessageService e;
						e.role = NkString("user");
						e.contenu = prompt;
						d.messages.PushBack(e);
					}
				}
				const int32 opt = doc.Membre(r, "options");
				d.tokens = static_cast<int32>(doc.Nombre(doc.Membre(opt, "num_predict"), 0.0));
				d.contexte = static_cast<int32>(doc.Nombre(doc.Membre(opt, "num_ctx"), 0.0));
				d.temperature = static_cast<float32>(doc.Nombre(doc.Membre(opt, "temperature"), -1.0));
				const bool flux = doc.Booleen(doc.Membre(r, "stream"), true);
				if (servicedetail::Dernier(d, "user").Empty()) {
					// Ollama : une demande vide CHARGE le modèle et rend « done » (done_reason « load »).
					NkString l = Ligne(chat, d.modele, NkString(), true, 0u, 0);
					const NkString::SizeType p = l.Find("\"stop\"");
					if (p != NkString::npos)
						l.Replace(p, 6, "\"load\"");
					if (flux) {
						(void)DebutFlux(s);
						(void)Morceau(s, l + "\n");
						FinFlux(s);
					} else {
						Repondre(s, 200u, "application/json; charset=utf-8", l);
					}
					return;
				}
				NkIaMoteur *mo = Moteur(m);
				NkString tout, err;
				uint32 n = 0u;
				bool entame = false, coupe = false;
				threading::NkLockGuard verrou(mCalcul);
				NkChrono h;
				const bool ok = mo->Generer(
					m, d,
					[&](const NkString &t) -> bool {
						if (mStop.Load())
							return false;
						++n;
						tout.Append(t);
						if (!flux)
							return true;
						if (!entame)
							entame = DebutFlux(s);
						if (!Morceau(s, Ligne(chat, d.modele, t, false, 0u, 0) + "\n")) {
							coupe = true;
							return false;
						}
						return true;
					},
					err);
				(void)mConversations.FetchAdd(1u);
				const int64 ns = static_cast<int64>(h.Elapsed().ToSeconds() * 1.0e9);
				if (!ok) {
					if (!entame) {
						Erreur(s, 500u, NkString("NKIa (moteur ") + mo->Nom() + ") : " + err);
						return;
					}
					NkString e("{\"error\":");
					NkJsonChaine(err, e);
					e.Append("}\n");
					(void)Morceau(s, e);
					FinFlux(s);
					return;
				}
				if (coupe)
					return;
				if (flux) {
					if (!entame)
						(void)DebutFlux(s);
					(void)Morceau(s, Ligne(chat, d.modele, NkString(), true, n, ns) + "\n");
					FinFlux(s);
				} else {
					Repondre(s, 200u, "application/json; charset=utf-8", Ligne(chat, d.modele, tout, true, n, ns));
				}
			}

			void Servir(net::NkSocket &s) {
				// ── LIRE la requête : les en-têtes, puis Content-Length octets (64 Mio au plus) ──
				NkString brut;
				char buf[8192];
				NkString::SizeType finEntetes = NkString::npos;
				uint32 longueur = 0u;
				NkChrono horloge;
				for (;;) {
					uint32 n = 0u;
					if (s.Recv(buf, sizeof(buf), n) != net::NkNetResult::NK_NET_OK || n == 0u)
						break;
					brut.Append(buf, static_cast<NkString::SizeType>(n));
					if (finEntetes == NkString::npos) {
						const NkString::SizeType p = brut.Find("\r\n\r\n");
						if (p != NkString::npos) {
							finEntetes = p + 4u;
							longueur = static_cast<uint32>(atoi(Entete(NkString("\r\n") + brut.SubStr(0, p + 2), "content-length").CStr()));
						}
					}
					if (finEntetes != NkString::npos && brut.Length() - finEntetes >= longueur)
						break;
					if (horloge.Elapsed().ToSeconds() > 10.0 || brut.Length() > 64u * 1024u * 1024u)
						break;
				}
				if (finEntetes == NkString::npos)
					return;
				const NkString corps = brut.SubStr(finEntetes);
				const NkString::SizeType sp1 = brut.Find(' ');
				const NkString::SizeType sp2 = brut.Find(' ', sp1 + 1);
				if (sp1 == NkString::npos || sp2 == NkString::npos)
					return;
				const NkString methode = brut.SubStr(0, sp1);
				NkString chemin = brut.SubStr(sp1 + 1, sp2 - sp1 - 1);
				const NkString::SizeType q = chemin.Find('?');
				if (q != NkString::npos)
					chemin = chemin.SubStr(0, q);

				if ((methode == "GET" || methode == "HEAD") && chemin == "/") {
					Repondre(s, 200u, "text/plain; charset=utf-8", NkString("NKIa is running"));
					return;
				}
				if (methode == "GET" && chemin == "/api/version") {
					NkString j("{\"version\":");
					NkJsonChaine(version, j);
					j.Append(",\"service\":\"NKIa\"}");
					Repondre(s, 200u, "application/json; charset=utf-8", j);
					return;
				}
				if (methode == "GET" && chemin == "/api/tags") {
					Tags(s);
					return;
				}
				if (methode == "GET" && chemin == "/api/ps") {
					Repondre(s, 200u, "application/json; charset=utf-8", NkString("{\"models\":[]}"));
					return;
				}
				const bool show = methode == "POST" && chemin == "/api/show";
				const bool chat = methode == "POST" && chemin == "/api/chat";
				const bool generate = methode == "POST" && chemin == "/api/generate";
				if (!show && !chat && !generate) {
					Repondre(s, 404u, "text/plain; charset=utf-8", NkString("404 page not found"));
					return;
				}
				NkJsonDoc d;
				NkString err;
				if (!d.Lire(corps, &err) || !d.EstObjet(d.Racine())) {
					Erreur(s, 400u, NkString("invalid JSON body: ") + err);
					return;
				}
				if (show)
					Show(s, d);
				else
					Calculer(s, d, chat);
			}
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LANCER LE SERVICE (la première application qui en a besoin)
	// ═══════════════════════════════════════════════════════════════════════
	/**
	 * @brief Lance « NKIa servir » détaché (sans console, il survit à l'application) s'il ne tourne pas, puis attend
	 *        son adresse.
	 * @param erreur reçoit la raison d'un échec.
	 * @param attenteMs l'attente maximale de service.txt, en millisecondes.
	 * @return l'adresse du service, ou une chaîne vide si NKIa est introuvable ou muet.
	 */
	inline NkString NkIaLancerService(NkString &erreur, uint32 attenteMs = 5000u) {
		NkString a = NkIaServiceAdresse();
		if (!a.Empty())
			return a;
		const NkString nkia = NkIaCommandeNKIa();
		if (nkia.Empty()) {
			erreur = NkString("la commande NKIa est introuvable (NK_IA_COMMANDE, ou NKIa à côté de l'application)");
			return NkString();
		}
#if defined(_WIN32)
		const NkString ligne = NkString("\"") + nkia + "\" servir";
		const int n = MultiByteToWideChar(CP_UTF8, 0, ligne.CStr(), -1, nullptr, 0);
		if (n <= 0) {
			erreur = NkString("ligne de commande illisible");
			return NkString();
		}
		wchar_t *w = new wchar_t[static_cast<usize>(n)];
		(void)MultiByteToWideChar(CP_UTF8, 0, ligne.CStr(), -1, w, n);
		STARTUPINFOW si;
		PROCESS_INFORMATION pi;
		memset(&si, 0, sizeof(si));
		si.cb = sizeof(si);
		memset(&pi, 0, sizeof(pi));
		const BOOL ok = CreateProcessW(nullptr, w, nullptr, nullptr, FALSE,
									   CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP, nullptr, nullptr, &si, &pi);
		delete[] w;
		if (!ok) {
			erreur = NkString("NKIa servir n'a pas pu être lancé : ") + ligne;
			return NkString();
		}
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
#else
		const NkString ligne = NkString("\"") + nkia + "\" servir > /dev/null 2>&1 &";
		if (system(ligne.CStr()) != 0) {
			erreur = NkString("NKIa servir n'a pas pu être lancé : ") + ligne;
			return NkString();
		}
#endif
		NkChrono h;
		while (h.Elapsed().ToSeconds() * 1000.0 < static_cast<double>(attenteMs)) {
			a = NkIaServiceAdresse();
			if (!a.Empty())
				return a;
			NkChrono::Sleep(static_cast<int64>(50));
		}
		erreur = NkString("NKIa servir lancé, mais service.txt n'est pas apparu");
		return NkString();
	}

} // namespace nkentseu::converse
