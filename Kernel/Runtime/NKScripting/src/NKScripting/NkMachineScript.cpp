// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkMachineScript : voir NkMachineScript.h.
#include "NKScripting/NkMachineScript.h"

#include "NKScripting/Lua/NkMachineLua.h"
#include "NKScripting/Python/NkMachinePocketPy.h" // (02/12/2026, scripts-communs-6)
#include "NKScripting/CSharp/NkMachineMono.h"	  // (02/12/2026, scripts-communs-6)
#include "NKScripting/AngelScript/NkMachineAngelScript.h" // (02/12/2026, scripts-communs-7)
#include "NKContainers/String/NkStringView.h" // (07/12/2026, ukblob-langages-8) AccepterNatives : la contre-epreuve
#include "NKCore/Text/NkSnprintf.h"			  // (07/12/2026, ukblob-langages-8) le refus nomme
#include "NKPlatform/NkEnv.h"				  // (07/12/2026, ukblob-langages-8) NK_WS_MUTATION

namespace nkentseu {
	namespace scripting {

		NkValeur NkValeur::Reel(float64 v) noexcept {
			NkValeur r;
			r.genre = NkGenreValeur::NK_REEL;
			r.x = v;
			return r;
		}
		NkValeur NkValeur::Entier(int64 v) noexcept {
			NkValeur r;
			r.genre = NkGenreValeur::NK_ENTIER;
			r.x = static_cast<float64>(v);
			r.entite = static_cast<uint64>(v);
			return r;
		}
		NkValeur NkValeur::Booleen(bool v) noexcept {
			NkValeur r;
			r.genre = NkGenreValeur::NK_BOOLEEN;
			r.x = v ? 1.0 : 0.0;
			return r;
		}
		NkValeur NkValeur::Texte(const char *t) noexcept {
			NkValeur r;
			r.genre = NkGenreValeur::NK_TEXTE;
			r.texte = t != nullptr ? t : "";
			return r;
		}
		NkValeur NkValeur::Entite(uint64 e) noexcept {
			NkValeur r;
			r.genre = NkGenreValeur::NK_ENTITE;
			r.entite = e;
			r.x = static_cast<float64>(e);
			return r;
		}
		NkValeur NkValeur::Vec2(float64 vx, float64 vy) noexcept {
			NkValeur r;
			r.genre = NkGenreValeur::NK_VEC2;
			r.x = vx;
			r.y = vy;
			return r;
		}

		void NkMachineScript::NoterErreur(const char *texte) noexcept {
			uint32 i = 0u;
			for (; texte != nullptr && texte[i] != '\0' && i + 1u < kTailleErreur; ++i) {
				mErreur[i] = texte[i];
			}
			mErreur[i] = '\0';
		}

		// (10/12/2026, nkora-lua-7) Voir NkMachineScript.h (AppelerAvecValeur).
		NkValeur NkMachineScript::GarderRendu(const NkValeur &v) noexcept {
			const char *mutation = env::GetEnvVar("NK_WS_MUTATION");
			if (mutation != nullptr && NkStringView(mutation) == NkStringView("av_valeur_muette")) {
				return NkValeur();
			}
			NkValeur r = v;
			if (r.genre == NkGenreValeur::NK_TEXTE) {
				mTexteRendu = NkString(r.texte != nullptr ? r.texte : "");
				r.texte = mTexteRendu.CStr();
			} else {
				r.texte = nullptr;
			}
			return r;
		}

		// (07/12/2026, ukblob-langages-8) Voir NkMachineScript.h.
		bool NkMachineScript::AccepterNatives(const char *module, const NkNative *natives, uint32 nombre,
											  uint32 dejaPosees) noexcept {
			const char *mutation = env::GetEnvVar("NK_WS_MUTATION");
			if (mutation != nullptr && NkStringView(mutation) == NkStringView("natives_plafond_muet")) {
				return true;
			}
			// NK_WS_MUTATION=natives_plafond_50 : le plafond ramene a 50 (la table d'Unkeny en a plus) ; le banc voit le
			// refus traverser tout le chemin (machine refusee, script refuse au registre, « ne peut pas tourner »).
			const uint32 plafond =
				mutation != nullptr && NkStringView(mutation) == NkStringView("natives_plafond_50") ? 50u : kMaxNatives;
			uint32 valides = dejaPosees;
			const char *premiere = nullptr;
			for (uint32 i = 0u; natives != nullptr && i < nombre; ++i) {
				if (natives[i].nom == nullptr || natives[i].fonction == nullptr) {
					continue;
				}
				++valides;
				if (valides == plafond + 1u) {
					premiere = natives[i].nom;
				}
			}
			if (valides <= plafond) {
				return true;
			}
			char texte[kTailleErreur] = {};
			(void)NkSnprintf(texte, sizeof(texte),
					   "plafond des natives depasse : %u natives pour %u places (NkMachineScript::kMaxNatives) ; « %s.%s » et "
					   "les %u suivantes n'existeraient pas : aucune n'est posee, agrandir kMaxNatives",
					   static_cast<unsigned>(valides), static_cast<unsigned>(plafond), module != nullptr ? module : "?",
					   premiere != nullptr ? premiere : "?", static_cast<unsigned>(valides - plafond - 1u));
			NoterErreur(texte);
			return false;
		}

		namespace {
			bool Egal(const char *a, const char *b) noexcept {
				if (a == nullptr || b == nullptr) {
					return false;
				}
				uint32 i = 0u;
				for (; a[i] != '\0' && a[i] == b[i]; ++i) {
				}
				return a[i] == b[i];
			}
			bool CommencePar(const char *t, const char *debut) noexcept {
				uint32 i = 0u;
				for (; debut[i] != '\0'; ++i) {
					if (t[i] != debut[i]) {
						return false;
					}
				}
				return true;
			}
			bool FinitPar(const char *t, const char *fin) noexcept {
				uint32 nt = 0u;
				uint32 nf = 0u;
				while (t[nt] != '\0') {
					++nt;
				}
				while (fin[nf] != '\0') {
					++nf;
				}
				return nt >= nf && Egal(t + (nt - nf), fin);
			}
		} // namespace

		const char *NkLangageDuNom(const char *nom) noexcept {
			if (nom == nullptr) {
				return nullptr;
			}
			static const char *const langages[] = {"lua", "py", "as", "cs"};
			static const char *const prefixes[] = {"lua:", "py:", "as:", "cs:"};
			static const char *const extensions[] = {".lua", ".py", ".as", ".cs"};
			for (uint32 i = 0u; i < 4u; ++i) {
				if (CommencePar(nom, prefixes[i]) || FinitPar(nom, extensions[i])) {
					return langages[i];
				}
			}
			return nullptr;
		}

		// (02/12/2026, scripts-communs-11) L'HÉRITAGE ENTRE FICHIERS. Sans la libc : un balayage du texte.
		namespace {
			bool LettreDeNom(char c) noexcept {
				return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
			}
			bool Blanc(char c) noexcept {
				return c == ' ' || c == '\t' || c == '\r' || c == '\n';
			}
		} // namespace

		bool NkParentDeClasse(const char *source, const char *classe, const char *langage, char *parent, uint32 taille) noexcept {
			if (parent != nullptr && taille > 0u) {
				parent[0] = '\0';
			}
			if (source == nullptr || classe == nullptr || classe[0] == '\0' || langage == nullptr || parent == nullptr || taille < 2u) {
				return false;
			}
			const bool python = Egal(langage, "py");
			if (!python && !Egal(langage, "cs") && !Egal(langage, "as")) {
				return false; // Lua : le parent est une métatable posée par le script, pas une déclaration
			}
			for (const char *p = source; *p != '\0'; ++p) {
				// « class » : un mot entier
				if (p[0] != 'c' || p[1] != 'l' || p[2] != 'a' || p[3] != 's' || p[4] != 's' || (p > source && LettreDeNom(p[-1])) ||
					!Blanc(p[5])) {
					continue;
				}
				const char *q = p + 5;
				while (Blanc(*q)) {
					++q;
				}
				uint32 n = 0u;
				while (classe[n] != '\0' && q[n] == classe[n]) {
					++n;
				}
				if (classe[n] != '\0' || LettreDeNom(q[n])) {
					continue; // une autre classe (ou un nom plus long : « PorteBase » pour « Porte »)
				}
				q += n;
				while (Blanc(*q)) {
					++q;
				}
				if (*q != (python ? '(' : ':') || (!python && q[1] == ':')) {
					return false; // la classe est là, sans parent écrit
				}
				++q;
				while (Blanc(*q)) {
					++q;
				}
				uint32 k = 0u;
				bool qualifie = false;
				while (LettreDeNom(*q) || *q == '.' || *q == ':') {
					qualifie = qualifie || *q == '.' || *q == ':';
					if (k + 1u >= taille) {
						parent[0] = '\0';
						return false; // trop long : on ne devine pas
					}
					parent[k++] = *q++;
				}
				parent[k] = '\0';
				if (k == 0u || qualifie || Egal(parent, "Script")) {
					parent[0] = '\0';
					return false; // la base du moteur (Unkeny.Script, Unkeny::Script), pas un script du jeu
				}
				return true;
			}
			return false;
		}

		void NkClasseDeSection(const char *section, char *classe, uint32 taille) noexcept {
			if (classe == nullptr || taille == 0u) {
				return;
			}
			classe[0] = '\0';
			if (section == nullptr) {
				return;
			}
			const char *debut = section;
			for (const char *p = section; *p != '\0'; ++p) {
				if (*p == '/' || *p == '\\' || *p == ':') {
					debut = p + 1;
				}
			}
			uint32 n = 0u;
			for (; debut[n] != '\0' && debut[n] != '.' && n + 1u < taille; ++n) {
				classe[n] = debut[n];
			}
			classe[n] = '\0';
		}

		NkMachineScript *NkCreerMachine(const char *langage) noexcept {
			if (langage == nullptr) {
				return nullptr;
			}
			const char *l = langage[0] == '.' ? langage + 1 : langage;
			if (Egal(l, "lua")) {
				return NkCreerMachineLua();
			}
			// (02/12/2026, scripts-communs-6) « py » : la machine PocketPy.
			if (Egal(l, "py")) {
				return NkCreerMachinePocketPy();
			}
			// (02/12/2026, scripts-communs-6) « cs » : la machine Mono (chargée à l'exécution ; sans Mono, Prete() est
			// faux et l'erreur le dit).
			if (Egal(l, "cs")) {
				return NkCreerMachineMono();
			}
			// (02/12/2026, scripts-communs-7) « as » : la machine AngelScript (reprise de l'hôte de Noge).
			// Avant : « (01/12/2026) « as » : la machine AngelScript vient ensuite ; un nom de ces langages est connu
			// (NkLangageDuNom) et refusé en le disant. »
			if (Egal(l, "as")) {
				return NkCreerMachineAngelScript();
			}
			return nullptr;
		}

		void NkDetruireMachine(NkMachineScript *machine) noexcept {
			delete machine;
		}

	} // namespace scripting
} // namespace nkentseu
