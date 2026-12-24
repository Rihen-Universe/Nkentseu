// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkScriptMachine : voir NkScriptMachine.h.
#include "NKScripting/NkScriptMachine.h"

#include "NKScripting/Lua/NkLuaMachine.h"
#include "NKScripting/Python/NkPocketPyMachine.h" // (02/12/2026, scripts-communs-6)
#include "NKScripting/CSharp/NkMonoMachine.h"	  // (02/12/2026, scripts-communs-6)
#include "NKScripting/AngelScript/NkAngelScriptMachine.h" // (02/12/2026, scripts-communs-7)
#include "NKContainers/String/NkStringView.h" // (07/12/2026, ukblob-langages-8) AcceptNatives : la contre-epreuve
#include "NKCore/Text/NkSnprintf.h"			  // (07/12/2026, ukblob-langages-8) le refus nomme
#include "NKPlatform/NkEnv.h"				  // (07/12/2026, ukblob-langages-8) NK_WS_MUTATION

namespace nkentseu {
	namespace scripting {

		NkValue NkValue::Real(float64 v) noexcept {
			NkValue r;
			r.kind = NkValueKind::NK_ValueKind_Real;
			r.x = v;
			return r;
		}
		NkValue NkValue::Integer(int64 v) noexcept {
			NkValue r;
			r.kind = NkValueKind::NK_ValueKind_Integer;
			r.x = static_cast<float64>(v);
			r.entity = static_cast<uint64>(v);
			return r;
		}
		NkValue NkValue::Boolean(bool v) noexcept {
			NkValue r;
			r.kind = NkValueKind::NK_ValueKind_Boolean;
			r.x = v ? 1.0 : 0.0;
			return r;
		}
		NkValue NkValue::Text(const char *t) noexcept {
			NkValue r;
			r.kind = NkValueKind::NK_ValueKind_Text;
			r.text = t != nullptr ? t : "";
			return r;
		}
		NkValue NkValue::Entity(uint64 e) noexcept {
			NkValue r;
			r.kind = NkValueKind::NK_ValueKind_Entity;
			r.entity = e;
			r.x = static_cast<float64>(e);
			return r;
		}
		NkValue NkValue::Vec2(float64 vx, float64 vy) noexcept {
			NkValue r;
			r.kind = NkValueKind::NK_ValueKind_Vec_2;
			r.x = vx;
			r.y = vy;
			return r;
		}

		void NkScriptMachine::SetError(const char *text) noexcept {
			uint32 i = 0u;
			for (; text != nullptr && text[i] != '\0' && i + 1u < kErrorSize; ++i) {
				mError[i] = text[i];
			}
			mError[i] = '\0';
		}

		// (10/12/2026, nkora-lua-7) Voir NkScriptMachine.h (CallWithValue).
		NkValue NkScriptMachine::KeepReturnedValue(const NkValue &v) noexcept {
			const char *mutation = env::GetEnvVar("NK_WS_MUTATION");
			if (mutation != nullptr && NkStringView(mutation) == NkStringView("av_valeur_muette")) {
				return NkValue();
			}
			NkValue r = v;
			if (r.kind == NkValueKind::NK_ValueKind_Text) {
				mReturnedText = NkString(r.text != nullptr ? r.text : "");
				r.text = mReturnedText.CStr();
			} else {
				r.text = nullptr;
			}
			return r;
		}

		// (07/12/2026, ukblob-langages-8) Voir NkScriptMachine.h.
		bool NkScriptMachine::AcceptNatives(const char *module, const NkNative *natives, uint32 count,
											  uint32 alreadySet) noexcept {
			const char *mutation = env::GetEnvVar("NK_WS_MUTATION");
			if (mutation != nullptr && NkStringView(mutation) == NkStringView("natives_plafond_muet")) {
				return true;
			}
			// NK_WS_MUTATION=natives_plafond_50 : le plafond ramene a 50 (la table d'Unkeny en a plus) ; le banc voit le
			// refus traverser tout le chemin (machine refusee, script refuse au registre, « ne peut pas tourner »).
			const uint32 cap =
				mutation != nullptr && NkStringView(mutation) == NkStringView("natives_plafond_50") ? 50u : kMaxNatives;
			uint32 valid = alreadySet;
			const char *first = nullptr;
			for (uint32 i = 0u; natives != nullptr && i < count; ++i) {
				if (natives[i].name == nullptr || natives[i].function == nullptr) {
					continue;
				}
				++valid;
				if (valid == cap + 1u) {
					first = natives[i].name;
				}
			}
			if (valid <= cap) {
				return true;
			}
			char text[kErrorSize] = {};
			(void)NkSnprintf(text, sizeof(text),
					   "plafond des natives depasse : %u natives pour %u places (NkMachineScript::kMaxNatives) ; « %s.%s » et "
					   "les %u suivantes n'existeraient pas : aucune n'est posee, agrandir kMaxNatives",
					   static_cast<unsigned>(valid), static_cast<unsigned>(cap), module != nullptr ? module : "?",
					   first != nullptr ? first : "?", static_cast<unsigned>(valid - cap - 1u));
			SetError(text);
			return false;
		}

		namespace {
			bool Equal(const char *a, const char *b) noexcept {
				if (a == nullptr || b == nullptr) {
					return false;
				}
				uint32 i = 0u;
				for (; a[i] != '\0' && a[i] == b[i]; ++i) {
				}
				return a[i] == b[i];
			}
			bool StartsWith(const char *t, const char *start) noexcept {
				uint32 i = 0u;
				for (; start[i] != '\0'; ++i) {
					if (t[i] != start[i]) {
						return false;
					}
				}
				return true;
			}
			bool EndsWith(const char *t, const char *end) noexcept {
				uint32 nt = 0u;
				uint32 nf = 0u;
				while (t[nt] != '\0') {
					++nt;
				}
				while (end[nf] != '\0') {
					++nf;
				}
				return nt >= nf && Equal(t + (nt - nf), end);
			}
		} // namespace

		const char *NkLanguageFromName(const char *name) noexcept {
			if (name == nullptr) {
				return nullptr;
			}
			static const char *const languages[] = {"lua", "py", "as", "cs"};
			static const char *const prefixes[] = {"lua:", "py:", "as:", "cs:"};
			static const char *const extensions[] = {".lua", ".py", ".as", ".cs"};
			for (uint32 i = 0u; i < 4u; ++i) {
				if (StartsWith(name, prefixes[i]) || EndsWith(name, extensions[i])) {
					return languages[i];
				}
			}
			return nullptr;
		}

		// (02/12/2026, scripts-communs-11) L'HÉRITAGE ENTRE FICHIERS. Sans la libc : un balayage du texte.
		namespace {
			bool IsNameLetter(char c) noexcept {
				return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
			}
			bool Blank(char c) noexcept {
				return c == ' ' || c == '\t' || c == '\r' || c == '\n';
			}
		} // namespace

		bool NkClassParent(const char *source, const char *className, const char *language, char *parent, uint32 size) noexcept {
			if (parent != nullptr && size > 0u) {
				parent[0] = '\0';
			}
			if (source == nullptr || className == nullptr || className[0] == '\0' || language == nullptr || parent == nullptr || size < 2u) {
				return false;
			}
			const bool python = Equal(language, "py");
			if (!python && !Equal(language, "cs") && !Equal(language, "as")) {
				return false; // Lua : le parent est une métatable posée par le script, pas une déclaration
			}
			for (const char *p = source; *p != '\0'; ++p) {
				// « class » : un mot entier
				if (p[0] != 'c' || p[1] != 'l' || p[2] != 'a' || p[3] != 's' || p[4] != 's' || (p > source && IsNameLetter(p[-1])) ||
					!Blank(p[5])) {
					continue;
				}
				const char *q = p + 5;
				while (Blank(*q)) {
					++q;
				}
				uint32 n = 0u;
				while (className[n] != '\0' && q[n] == className[n]) {
					++n;
				}
				if (className[n] != '\0' || IsNameLetter(q[n])) {
					continue; // une autre classe (ou un nom plus long : « PorteBase » pour « Porte »)
				}
				q += n;
				while (Blank(*q)) {
					++q;
				}
				if (*q != (python ? '(' : ':') || (!python && q[1] == ':')) {
					return false; // la classe est là, sans parent écrit
				}
				++q;
				while (Blank(*q)) {
					++q;
				}
				uint32 k = 0u;
				bool qualified = false;
				while (IsNameLetter(*q) || *q == '.' || *q == ':') {
					qualified = qualified || *q == '.' || *q == ':';
					if (k + 1u >= size) {
						parent[0] = '\0';
						return false; // trop long : on ne devine pas
					}
					parent[k++] = *q++;
				}
				parent[k] = '\0';
				if (k == 0u || qualified || Equal(parent, "Script")) {
					parent[0] = '\0';
					return false; // la base du moteur (Unkeny.Script, Unkeny::Script), pas un script du jeu
				}
				return true;
			}
			return false;
		}

		void NkSectionClassName(const char *section, char *className, uint32 size) noexcept {
			if (className == nullptr || size == 0u) {
				return;
			}
			className[0] = '\0';
			if (section == nullptr) {
				return;
			}
			const char *start = section;
			for (const char *p = section; *p != '\0'; ++p) {
				if (*p == '/' || *p == '\\' || *p == ':') {
					start = p + 1;
				}
			}
			uint32 n = 0u;
			for (; start[n] != '\0' && start[n] != '.' && n + 1u < size; ++n) {
				className[n] = start[n];
			}
			className[n] = '\0';
		}

		NkScriptMachine *NkCreateMachine(const char *language) noexcept {
			if (language == nullptr) {
				return nullptr;
			}
			const char *l = language[0] == '.' ? language + 1 : language;
			if (Equal(l, "lua")) {
				return NkCreateLuaMachine();
			}
			// (02/12/2026, scripts-communs-6) « py » : la machine PocketPy.
			if (Equal(l, "py")) {
				return NkCreatePocketPyMachine();
			}
			// (02/12/2026, scripts-communs-6) « cs » : la machine Mono (chargée à l'exécution ; sans Mono, IsReady() est
			// faux et l'erreur le dit).
			if (Equal(l, "cs")) {
				return NkCreateMonoMachine();
			}
			// (02/12/2026, scripts-communs-7) « as » : la machine AngelScript (reprise de l'hôte de Noge).
			// Avant : « (01/12/2026) « as » : la machine AngelScript vient ensuite ; un nom de ces langages est connu
			// (NkLanguageFromName) et refusé en le disant. »
			if (Equal(l, "as")) {
				return NkCreateAngelScriptMachine();
			}
			return nullptr;
		}

		void NkDestroyMachine(NkScriptMachine *machine) noexcept {
			delete machine;
		}

	} // namespace scripting
} // namespace nkentseu
