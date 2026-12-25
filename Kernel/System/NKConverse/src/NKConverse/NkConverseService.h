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
//                          reglages.txt, ou NK_IA_MOTEUR_NKINFER), lancée à chaque demande (NKBoltTrain --repondre) ;
//                          (19/12/2026, ilyana-moteur-1) OU RÉSIDENTE (`moteur.nkinfer.resident = `, NKBoltTrain
//                          --servir) : lancée une fois, elle GARDE le modèle chargé tant que le service vit.
//     Un seul calcul à la fois (une carte graphique) ; les listes répondent pendant un calcul.
//
// Contre-épreuves (NK_IA_MAGASIN_MUTATION) : service-garde-fichier (le fichier reste à l'arrêt), flux-entier (la
// réponse d'essai en un seul morceau), pid-ignore (un pid mort passe pour vivant), sans-repli (pas de repli NKIa sans
// service), resident-relance (le moteur résident relancé à chaque demande), resident-sans-reprise (un moteur résident
// mort sans répondre n'est pas relancé), resident-debut-de-ligne (« NKR » cherché en tête de ligne seulement) ; chacune
// doit faire rougir tests/test_service.cpp. (25/12/2026, ilyana-outils-1) resident-tue-relance (un moteur TUÉ entre deux
// demandes est relancé en silence au lieu d'une erreur nommée) : doit faire rougir tests/test_resident_tue.cpp.
// -----------------------------------------------------------------------------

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

	/// Le port de notre service (Ollama : 11434 ; nous : 11488).
	constexpr uint16 NK_IA_SERVICE_PORT = 11488u;

	// ═══════════════════════════════════════════════════════════════════════
	//  LA DEMANDE, telle que le service la passe au moteur
	// ═══════════════════════════════════════════════════════════════════════
	struct NkIaMessageService {
			NkString role; ///< system | user | assistant | tool
			NkString contenu;
	};
	struct NkIaDemandeService {
			NkString modele; ///< le nom DEMANDÉ (« ilyana », « ilyana:latest »)
			NkVector<NkIaMessageService> messages;
			int32 tokens = 0;	///< options.num_predict ; 0 = celui du moteur
			int32 contexte = 0; ///< options.num_ctx ; 0 = celui du modèle
			float32 temperature = -1.f; ///< options.temperature ; < 0 = celle du moteur
	};
	/// Reçoit chaque morceau de la réponse ; rend FAUX pour arrêter (le client est parti, le service s'arrête).
	using NkIaSurMorceau = nkentseu::NkFunction<bool(const NkString &)>;

	/// LE MOTEUR : qui calcule. Le service ne sait rien de la carte, des poids ni des gabarits.
	class NkIaMoteur {
		public:
			virtual ~NkIaMoteur() = default;
			virtual const char *Nom() const = 0;
			/// Vrai : ce moteur sait calculer ce modèle (son `moteur = `, un réglage présent...).
			virtual bool Sait(const NkIaModele &m) const = 0;
			/// Calcule la réponse, morceau par morceau. Faux + `erreur` nommée si rien n'a pu être calculé.
			virtual bool Generer(const NkIaModele &m, const NkIaDemandeService &d, const NkIaSurMorceau &sur,
								 NkString &erreur) = 0;
	};

	namespace servicedetail {
		/// Les contre-épreuves : la même variable que le magasin (NK_IA_MAGASIN_MUTATION).
		inline bool Muter(const char *nom) {
			return magasindetail::Mutation(nom);
		}
		/// Le dernier message de `role`, vide s'il n'y en a pas.
		inline NkString Dernier(const NkIaDemandeService &d, const char *role) {
			for (usize i = d.messages.Size(); i > 0; --i)
				if (d.messages[i - 1].role == role)
					return d.messages[i - 1].contenu;
			return NkString();
		}
		inline NkString Entier(int64 v) {
			char b[32];
			snprintf(b, sizeof(b), "%lld", static_cast<long long>(v));
			return NkString(b);
		}
		/// Remplace chaque `trou` par `val`.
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
		/// Une ligne de texte : les retours deviennent des espaces, la barre « | » (séparateur de NKBoltTrain) un « / ».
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
		/// L'heure UTC au format d'Ollama (« created_at »).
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
	/// LE MOTEUR D'ESSAI : une réponse FIXE (« Réponse d'essai de <modèle>, sans modèle chargé. »), un morceau par mot,
	/// pour que le flux se voie. Aucun poids lu, aucune carte. C'est un INSTRUMENT de banc, pas un bouchon de confort :
	/// il prouve toute la chaîne (service, protocole, flux, repli) de façon reproductible. Condition de retrait : aucune.
	class NkIaMoteurEssai final : public NkIaMoteur {
		public:
			NkAtomicUInt32 appels{0u};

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

	/// LE RELAIS VERS OLLAMA : un modèle du magasin d'Ollama (moteur = ollama) est calculé par Ollama lui-même, par le
	/// client de production (NkIaDiscuter). Adresse : `adresse`, sinon NK_IA_OLLAMA, sinon http://127.0.0.1:11434.
	class NkIaMoteurOllama final : public NkIaMoteur {
		public:
			NkString adresse;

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

	/// (19/12/2026, ilyana-moteur-1) LE PROCESSUS RÉSIDENT : une commande lancée UNE fois, reliée par deux tuyaux (son
	/// entrée et sa sortie standard), gardée tant que son propriétaire vit. Le propriétaire meurt (ou Arreter) : l'entrée
	/// du moteur se ferme et il s'arrête de lui-même ; l'objet job « tuer à la fermeture » le garantit même si le service
	/// est tué. Seuls les deux bouts de tuyau passent à l'enfant (jamais les sockets du service). Windows seulement :
	/// ailleurs Demarrer refuse, et la commande d'une demande sert comme avant.
	class NkIaProcessusResident {
		public:
			NkIaProcessusResident() = default;
			~NkIaProcessusResident() {
				Arreter();
			}
			NkIaProcessusResident(const NkIaProcessusResident &) = delete;
			NkIaProcessusResident &operator=(const NkIaProcessusResident &) = delete;

			/// La ligne de commande du processus en marche (vide s'il n'y en a pas).
			const NkString &Ligne() const {
				return mLigne;
			}
			/// Combien de fois un processus a été lancé (les bancs : une seule fois pour plusieurs demandes).
			uint32 Lancements() const {
				return mLancements;
			}
			bool Vivant() const {
#if defined(_WIN32)
				return mProcessus && WaitForSingleObject(mProcessus, 0) == WAIT_TIMEOUT;
#else
				return false;
#endif
			}
			/// (25/12/2026, ilyana-outils-1) Vrai si le processus lancé par Demarrer s'est arrêté SEUL depuis (tué, planté,
			/// ou --inactif), sans qu'Arreter l'ait demandé ; `code` reçoit son code de sortie (0 : arrêt voulu, --inactif).
			/// `attenteMs` : combien attendre sa fin (un processus qui tenait la carte finit lentement après sa mort).
			bool ExitedOnItsOwn(uint32 &code, uint32 attenteMs = 0u) const {
				code = 0u;
#if defined(_WIN32)
				DWORD c = 0;
				if (!mProcessus || WaitForSingleObject(mProcessus, attenteMs) != WAIT_OBJECT_0 || !GetExitCodeProcess(mProcessus, &c))
					return false;
				code = static_cast<uint32>(c);
				return true;
#else
				return false;
#endif
			}
			bool Demarrer(const NkString &ligne, NkString &erreur) {
				Arreter();
#if defined(_WIN32)
				SECURITY_ATTRIBUTES sa;
				memset(&sa, 0, sizeof(sa));
				sa.nLength = sizeof(sa);
				sa.bInheritHandle = TRUE;
				HANDLE entreeEnfant = nullptr, entree = nullptr, sortie = nullptr, sortieEnfant = nullptr;
				if (!CreatePipe(&entreeEnfant, &entree, &sa, 0) || !CreatePipe(&sortie, &sortieEnfant, &sa, 0)) {
					Fermer(entreeEnfant);
					Fermer(entree);
					erreur = NkString("tuyaux du moteur résident refusés par le système");
					return false;
				}
				(void)SetHandleInformation(entree, HANDLE_FLAG_INHERIT, 0); // nos bouts restent à nous
				(void)SetHandleInformation(sortie, HANDLE_FLAG_INHERIT, 0);
				// Seuls les deux bouts de l'enfant passent : la liste d'héritage (sinon toute poignée héritable du service,
				// ses sockets compris, vivrait aussi dans l'enfant).
				HANDLE herites[2] = {entreeEnfant, sortieEnfant};
				SIZE_T taille = 0;
				(void)InitializeProcThreadAttributeList(nullptr, 1, 0, &taille);
				uint8 *attributs = new uint8[taille > 0 ? taille : 1];
				LPPROC_THREAD_ATTRIBUTE_LIST liste = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributs);
				bool ok = InitializeProcThreadAttributeList(liste, 1, 0, &taille) != 0;
				ok = ok && UpdateProcThreadAttribute(liste, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, herites, sizeof(herites), nullptr,
													 nullptr) != 0;
				const int n = MultiByteToWideChar(CP_UTF8, 0, ligne.CStr(), -1, nullptr, 0);
				wchar_t *w = new wchar_t[static_cast<usize>(n > 0 ? n : 1)];
				w[0] = 0;
				if (n > 0)
					(void)MultiByteToWideChar(CP_UTF8, 0, ligne.CStr(), -1, w, n);
				STARTUPINFOEXW si;
				PROCESS_INFORMATION pi;
				memset(&si, 0, sizeof(si));
				memset(&pi, 0, sizeof(pi));
				si.StartupInfo.cb = sizeof(si);
				si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
				si.StartupInfo.hStdInput = entreeEnfant;
				si.StartupInfo.hStdOutput = sortieEnfant;
				si.StartupInfo.hStdError = sortieEnfant;
				si.lpAttributeList = liste;
				// Suspendu le temps d'entrer dans le job : aucun instant où il pourrait survivre au service.
				ok = ok && n > 0 &&
					 CreateProcessW(nullptr, w, nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT,
									nullptr, nullptr, &si.StartupInfo, &pi) != 0;
				DeleteProcThreadAttributeList(liste);
				delete[] attributs;
				delete[] w;
				Fermer(entreeEnfant);
				Fermer(sortieEnfant);
				if (!ok) {
					Fermer(entree);
					Fermer(sortie);
					erreur = NkString("le moteur résident n'a pas pu être lancé : ") + ligne;
					return false;
				}
				mJob = CreateJobObjectW(nullptr, nullptr);
				if (mJob) {
					JOBOBJECT_EXTENDED_LIMIT_INFORMATION li;
					memset(&li, 0, sizeof(li));
					li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
					(void)SetInformationJobObject(mJob, JobObjectExtendedLimitInformation, &li, sizeof(li));
					(void)AssignProcessToJobObject(mJob, pi.hProcess);
				}
				(void)ResumeThread(pi.hThread);
				CloseHandle(pi.hThread);
				mProcessus = pi.hProcess;
				mEntree = entree;
				mSortie = sortie;
				mLigne = ligne;
				mDebut = mFin = 0;
				++mLancements;
				return true;
#else
				(void)ligne;
				erreur = NkString("moteur résident : Windows seulement pour l'instant");
				return false;
#endif
			}
			/// Écrit `texte` sur l'entrée du processus ; faux s'il ne la lit plus.
			bool Ecrire(const NkString &texte) {
#if defined(_WIN32)
				const char *p = texte.CStr();
				DWORD reste = static_cast<DWORD>(texte.Length());
				while (mEntree && reste > 0) {
					DWORD ecrits = 0;
					if (!WriteFile(mEntree, p, reste, &ecrits, nullptr) || ecrits == 0)
						return false;
					p += ecrits;
					reste -= ecrits;
				}
				return mEntree != nullptr;
#else
				(void)texte;
				return false;
#endif
			}
			/// Une ligne de sa sortie, sans son retour ; faux s'il s'est arrêté.
			bool LireLigne(NkString &ligne) {
				ligne = NkString();
#if defined(_WIN32)
				for (;;) {
					if (mDebut >= mFin) {
						DWORD lus = 0;
						if (!mSortie || !ReadFile(mSortie, mTampon, static_cast<DWORD>(sizeof(mTampon)), &lus, nullptr) || lus == 0)
							return false;
						mDebut = 0;
						mFin = static_cast<int32>(lus);
					}
					const char c = mTampon[mDebut++];
					if (c == '\n')
						return true;
					if (c != '\r')
						ligne.Append(c);
				}
#else
				return false;
#endif
			}
			/// Ferme son entrée (il s'arrête de lui-même), l'attend dix secondes, sinon l'arrête ; le job ferme le reste.
			void Arreter() {
#if defined(_WIN32)
				Fermer(mEntree);
				if (mProcessus) {
					if (WaitForSingleObject(mProcessus, 10000) == WAIT_TIMEOUT)
						(void)TerminateProcess(mProcessus, 1); // c'est NOTRE enfant : lancé par Demarrer
					Fermer(mProcessus);
				}
				Fermer(mSortie);
				Fermer(mJob);
#endif
				mLigne = NkString();
				mDebut = mFin = 0;
			}

		private:
#if defined(_WIN32)
			static void Fermer(HANDLE &h) {
				if (h)
					CloseHandle(h);
				h = nullptr;
			}
			HANDLE mProcessus = nullptr, mJob = nullptr, mEntree = nullptr, mSortie = nullptr;
#endif
			NkString mLigne;
			char mTampon[4096] = {};
			int32 mDebut = 0, mFin = 0;
			uint32 mLancements = 0;
	};

	/// LA COMMANDE : nos modèles (moteur = nkinfer aujourd'hui) calculés par un programme lancé à chaque demande.
	/// Le gabarit : `gabarit`, sinon NK_IA_MOTEUR_<MOTEUR>, sinon `moteur.<moteur> = ` de reglages.txt. Ses trous :
	///   {invite} (le fichier écrit pour lui), {sortie} (le fichier qu'il écrit), {poids} (les poids ; ceux de la BASE
	///   pour un adaptateur), {adaptateur}, {modele}, {tokens}, {contexte}.
	/// Le format de l'invite : `format`, sinon NK_IA_MOTEUR_<MOTEUR>_FORMAT, sinon `moteur.<moteur>.format = ` :
	///   « texte »     (défaut) l'invite est la conversation en texte, la sortie la réponse entière (NK_PROCESSUS) ;
	///   « questions » NKBoltTrain --repondre : l'invite « 1 | fr | discuter | <question> » (l'échange d'avant en
	///                 « q => r => q »), la sortie « 1 | <réponse> » (« \n » échappés).
	/// (19/12/2026, ilyana-moteur-1) LE MODE RÉSIDENT (format « questions » seulement) : `resident`, sinon
	///   NK_IA_MOTEUR_<MOTEUR>_RESIDENT, sinon `moteur.<moteur>.resident = ` : une commande (trous {poids}, {adaptateur},
	///   {modele}, {contexte}) lancée UNE fois (NKBoltTrain --servir), qui garde le modèle chargé tant que le service vit.
	///   Chaque demande lui part en une ligne « @<tokens> 1 | fr | discuter | ... » ; elle rend « NKR 1| <réponse> » ou
	///   « NKE <raison> ». Un autre modèle demandé : l'ancien moteur s'arrête, le nouveau démarre.
	class NkIaMoteurCommande final : public NkIaMoteur {
		public:
			NkString moteur = NkString("nkinfer");
			NkString gabarit;
			NkString format;
			NkString resident;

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
					// (19/12/2026, ilyana-moteur-1) La clé de reglages.txt en minuscules (« moteur.nkinfer.format = », comme
					// le dit la documentation) : « FORMAT » tel quel ne trouvait jamais la ligne, et le format retombait sur
					// « texte ».
					for (const char *s = suffixe; *s; ++s)
						r.Append((*s >= 'A' && *s <= 'Z') ? static_cast<char>(*s - 'A' + 'a') : *s);
				}
				const char *v = env::GetEnvVar(e.CStr());
				if (v && *v)
					return NkString(v);
				return NkIaReglageMagasin(r.CStr());
			}
			NkString Gabarit() const {
				return gabarit.Empty() ? Reglage("") : gabarit;
			}
			NkString Format() const {
				if (!format.Empty())
					return format;
				const NkString f = Reglage("FORMAT");
				return f.Empty() ? NkString("texte") : f;
			}
			/// La commande du moteur résident, vide sans mode résident (ou hors du format « questions »).
			NkString Resident() const {
				if (Format() != "questions")
					return NkString();
				return resident.Empty() ? Reglage("RESIDENT") : resident;
			}
			/// Le processus résident (les bancs : combien de lancements, est-il vivant).
			const NkIaProcessusResident &Processus() const {
				return mResident;
			}
			const char *Nom() const override {
				return "commande";
			}
			bool Sait(const NkIaModele &m) const override {
				return m.moteur == moteur && (!Gabarit().Empty() || !Resident().Empty());
			}

			/// L'invite au format de NKBoltTrain --repondre : une ligne, quatre champs.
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
			/// La réponse de NKBoltTrain : « 1 | <réponse> », les retours échappés en « \n ».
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
			/// La conversation en texte (format « texte »).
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
				const NkString contexte = Entier(d.contexte > 0 ? d.contexte : (m.contexte > 0 ? m.contexte : 4096));
				NkString r = Resident();
				if (!r.Empty()) {
					Remplir(r, "{poids}", poids);
					Remplir(r, "{adaptateur}", adaptateur);
					Remplir(r, "{modele}", m.NomComplet());
					Remplir(r, "{contexte}", contexte);
					return GenererResident(r, d, sur, erreur);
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
				Remplir(g, "{contexte}", contexte);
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

		private:
			NkIaProcessusResident mResident;

			/// Une demande au moteur résident `ligne` (lancé s'il ne vit pas, relancé si la commande a changé). Le moteur
			/// peut s'être arrêté de lui-même (--inactif : il rend la carte) juste avant la demande : s'il meurt sans rien
			/// répondre, il est relancé UNE fois et la demande lui est redonnée.
			bool GenererResident(const NkString &ligne, const NkIaDemandeService &d, const NkIaSurMorceau &sur, NkString &erreur) {
				using namespace servicedetail;
				if (Muter("resident-relance")) // contre-épreuve : un lancement par demande, comme avant
					mResident.Arreter();
				const NkString demande = NkString("@") + Entier(d.tokens > 0 ? d.tokens : 256) + " " + Questions(d);
				const int32 essais = Muter("resident-sans-reprise") ? 1 : 2; // contre-épreuve : aucune reprise
				// (25/12/2026, ilyana-outils-1) LE MOTEUR TUÉ ENTRE DEUX DEMANDES. Arrêté seul avec un code NON NUL (tué,
				// planté), il n'est plus relancé en silence : CETTE demande reçoit une erreur nommée, tout de suite, et la
				// suivante le relance. Le code 0 (--inactif : il a rendu la carte) garde la relance silencieuse d'avant.
				// Contre-épreuve : resident-tue-relance (la relance silencieuse, aussi pour un moteur tué).
				uint32 code = 0u;
				if (ligne == mResident.Ligne() && mResident.ExitedOnItsOwn(code) && code != 0u && !Muter("resident-tue-relance")) {
					mResident.Arreter();
					erreur = NkString("le moteur résident « ") + moteur + " » s'est arrêté (code " + Entier(static_cast<int64>(code)) +
							 ") depuis la demande précédente : tué ou planté ; il sera relancé à la prochaine demande";
					return false;
				}
				for (int32 essai = 0; essai < essais; ++essai) {
					if ((!mResident.Vivant() || mResident.Ligne() != ligne) && !mResident.Demarrer(ligne, erreur))
						return false;
					NkString l;
					const bool ecrit = mResident.Ecrire(demande);
					while (ecrit && mResident.LireLigne(l)) {
						// Cherchées DANS la ligne : le journal du moteur passe par un autre tampon et peut laisser un début
						// de ligne devant (vu le 19/12 : « [INF] [defréponse : ... »).
						NkString::SizeType r = l.Find("NKR "), e = l.Find("NKE ");
						if (Muter("resident-debut-de-ligne")) { // contre-épreuve : en tête de ligne seulement
							r = l.StartsWith("NKR ") ? 0 : NkString::npos;
							e = l.StartsWith("NKE ") ? 0 : NkString::npos;
						}
						if (r != NkString::npos) {
							const NkString texte = LireQuestions(l.SubStr(r + 4));
							if (texte.Empty()) {
								erreur = NkString("le moteur « ") + moteur + " » a rendu une réponse vide";
								return false;
							}
							(void)sur(texte);
							return true;
						}
						if (e != NkString::npos) {
							erreur = NkString("le moteur résident « ") + moteur + " » : " + l.SubStr(e + 4);
							if (!mResident.Vivant())
								mResident.Arreter();
							return false;
						}
						// toute autre ligne est son journal (chargement, temps) : ignorée
					}
					// (25/12/2026, ilyana-outils-1) MORT PENDANT LA DEMANDE. Un moteur tué juste avant (il tenait la carte et
					// finissait encore) meurt ici, sans répondre : avec un code non nul, c'est la même erreur nommée qu'en
					// tête ; la relance silencieuse reste pour le code 0 (--inactif). Mesuré au banc réel du 25/12 05:02 :
					// tué 1 s avant la question, il avait été relancé en silence.
					uint32 fin = 0u;
					if (mResident.ExitedOnItsOwn(fin, 3000u) && fin != 0u && !Muter("resident-tue-relance")) {
						mResident.Arreter();
						erreur = NkString("le moteur résident « ") + moteur + " » s'est arrêté (code " + Entier(static_cast<int64>(fin)) +
								 ") pendant la demande : tué ou planté ; il sera relancé à la prochaine demande";
						return false;
					}
					mResident.Arreter(); // mort sans répondre : relancé au tour suivant
				}
				erreur = NkString("le moteur résident « ") + moteur + " » s'est arrêté avant de répondre : " + ligne;
				return false;
			}
	};

	// ═══════════════════════════════════════════════════════════════════════
	//  LE SERVICE
	// ═══════════════════════════════════════════════════════════════════════
	class NkIaService {
		public:
			/// Les moteurs, dans l'ordre, NON possédés : le premier qui sait un modèle le calcule.
			NkVector<NkIaMoteur *> moteurs;
			/// Vrai : service.txt est écrit dans le magasin de l'utilisateur, et service.stop y est guetté.
			bool ecrireFichier = true;
			NkString version = NkString("0.1.0");

			NkIaService() = default;
			NkIaService(const NkIaService &) = delete;
			NkIaService &operator=(const NkIaService &) = delete;
			~NkIaService() {
				Arreter();
			}

			/// Écoute sur 127.0.0.1:`port` (0 : le premier port libre à partir de 39480, pour les bancs). Refuse si un
			/// autre service vivant a écrit service.txt, ou si le port est pris.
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

			/// Arrête l'écoute, attend les demandes en cours (elles s'arrêtent au morceau suivant), efface service.txt
			/// (s'il est le sien) et service.stop.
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

			bool Tourne() const {
				return mFil != nullptr;
			}
			uint16 Port() const {
				return mPort;
			}
			NkString Adresse() const {
				return NkString("http://127.0.0.1:") + servicedetail::Entier(mPort);
			}
			/// Vrai quand service.stop a été vu (`NKIa arreter`) : le propriétaire appelle alors Arreter().
			bool ArretDemande() const {
				return mArretDemande.Load();
			}
			/// Le nombre de conversations calculées (generate et chat).
			uint32 Conversations() const {
				return mConversations.Load();
			}
			/// Les modèles que ce service sait calculer : complets ET su par un moteur.
			void Modeles(NkVector<NkIaModele> &out) const {
				out.Clear();
				NkVector<NkIaModele> ms;
				NkIaChercherModeles(ms);
				for (usize i = 0; i < ms.Size(); ++i)
					if (ms[i].complet && Moteur(ms[i]))
						out.PushBack(ms[i]);
			}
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
			/// Une ligne du flux, ou la réponse entière (`fin`).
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

			/// Le modèle demandé : -1 et la réponse 404 (le texte d'Ollama, que NkIaDiscuter reconnaît) s'il manque.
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
	/// Lance `NKIa servir` DÉTACHÉ (sans console, il survit à l'application) s'il ne tourne pas, puis attend qu'il ait
	/// écrit service.txt (`attenteMs` au plus). Rend l'adresse du service, VIDE si NKIa est introuvable ou muet.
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
