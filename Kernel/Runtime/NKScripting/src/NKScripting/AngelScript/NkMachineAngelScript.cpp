// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkMachineAngelScript : voir NkMachineAngelScript.h. AngelScript reste tiers (Externals/Libs/NKAngelScript).
#include "NKScripting/AngelScript/NkMachineAngelScript.h"
#include "NKScripting/AngelScript/NkAsConteneurs.h" // (06/12/2026, ukblob-langages-5) array<T>, s[i], substr, find

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKMemory/NkAllocator.h"
#include "NKMemory/NkFunction.h"
#include "NKMemory/NkUtils.h"
#include "NKPlatform/NkEnv.h"

#include <angelscript.h>

namespace nkentseu {
	namespace scripting {

		// ── Le socle, REPRIS de l'hôte de Noge (NkHoteAngelScript.cpp l. 114-213, 1024-1049, scripts-2) ──────────
		namespace {

			void MinGenerique(asIScriptGeneric *g) {
				const float a = g->GetArgFloat(0);
				const float b = g->GetArgFloat(1);
				g->SetReturnFloat(a < b ? a : b);
			}

			void MaxGenerique(asIScriptGeneric *g) {
				const float a = g->GetArgFloat(0);
				const float b = g->GetArgFloat(1);
				g->SetReturnFloat(a > b ? a : b);
			}

			// string = NkString (notre conteneur ; aucun std::string).
			void ChaineConstruire(asIScriptGeneric *g) {
				memory::NkConstruct<NkString>(static_cast<NkString *>(g->GetObject()));
			}

			void ChaineCopier(asIScriptGeneric *g) {
				memory::NkConstruct<NkString>(static_cast<NkString *>(g->GetObject()),
											  *static_cast<const NkString *>(g->GetArgAddress(0)));
			}

			void ChaineDetruire(asIScriptGeneric *g) {
				static_cast<NkString *>(g->GetObject())->~NkString();
			}

			void ChaineAffecter(asIScriptGeneric *g) {
				NkString *s = static_cast<NkString *>(g->GetObject());
				*s = *static_cast<const NkString *>(g->GetArgAddress(0));
				g->SetReturnAddress(s);
			}

			void ChaineAjouterAffecter(asIScriptGeneric *g) {
				NkString *s = static_cast<NkString *>(g->GetObject());
				*s += *static_cast<const NkString *>(g->GetArgAddress(0));
				g->SetReturnAddress(s);
			}

			void ChaineEgale(asIScriptGeneric *g) {
				const NkString &a = *static_cast<const NkString *>(g->GetObject());
				const NkString &b = *static_cast<const NkString *>(g->GetArgAddress(0));
				g->SetReturnByte(a == b ? 1u : 0u);
			}

			void ChaineConcatener(asIScriptGeneric *g) {
				NkString r(*static_cast<const NkString *>(g->GetObject()));
				r += *static_cast<const NkString *>(g->GetArgAddress(0));
				g->SetReturnObject(&r);
			}

			void ChaineConcatenerEntier(asIScriptGeneric *g) {
				NkString r(*static_cast<const NkString *>(g->GetObject()));
				char tampon[24] = {};
				(void)NkSnprintf(tampon, sizeof(tampon), "%d", static_cast<int>(g->GetArgDWord(0)));
				r += tampon;
				g->SetReturnObject(&r);
			}

			void ChaineConcatenerReel(asIScriptGeneric *g) {
				NkString r(*static_cast<const NkString *>(g->GetObject()));
				char tampon[48] = {};
				(void)NkSnprintf(tampon, sizeof(tampon), "%g", static_cast<double>(g->GetArgFloat(0)));
				r += tampon;
				g->SetReturnObject(&r);
			}

			void ChaineLongueur(asIScriptGeneric *g) {
				g->SetReturnDWord(static_cast<asDWORD>(static_cast<const NkString *>(g->GetObject())->Length()));
			}

			// Les chaînes littérales du script : une NkString par constante, allouée par NKMemory.
			class FabriqueDeChaines final : public asIStringFactory {
				public:
					const void *GetStringConstant(const char *data, asUINT length) override {
						return memory::NkGetDefaultAllocator().New<NkString>(data, static_cast<usize>(length));
					}

					int ReleaseStringConstant(const void *str) override {
						if (str == nullptr) {
							return asERROR;
						}
						memory::NkGetDefaultAllocator().Delete(const_cast<NkString *>(static_cast<const NkString *>(str)));
						return asSUCCESS;
					}

					int GetRawStringData(const void *str, char *data, asUINT *length) const override {
						if (str == nullptr) {
							return asERROR;
						}
						const NkString &s = *static_cast<const NkString *>(str);
						if (length != nullptr) {
							*length = static_cast<asUINT>(s.Length());
						}
						if (data != nullptr) {
							::nkentseu::memory::NkMemCopy(data, s.CStr(), s.Length());
						}
						return asSUCCESS;
					}
			};
			FabriqueDeChaines gFabriqueDeChaines;

			// Les mots réservés d'AngelScript (repris de NkHoteAngelScript.cpp l. 942-960) : un nom refusé rend TOUTE
			// la configuration invalide (asCScriptEngine::ConfigError), donc une native ainsi nommée est sautée avant.
			bool MotReserveAs(const char *s) noexcept {
				static const char *const kMots[] = {
					"and",		"auto",	   "bool",		"break",  "case",	"cast",		 "catch",	 "class",	"const",
					"continue", "default", "do",		"double", "else",	"enum",		 "external", "false",	"float",
					"for",		"funcdef", "if",		"import", "in",		"inout",	 "int",		 "int8",	"int16",
					"int32",	"int64",   "interface", "is",	  "mixin",	"namespace", "not",		 "null",	"or",
					"out",		"private", "protected", "return", "switch", "true",		 "try",		 "typedef", "uint",
					"uint8",	"uint16",  "uint32",	"uint64", "void",	"while",	 "xor"};
				for (const char *mot : kMots) {
					uint32 i = 0u;
					while (mot[i] != '\0' && mot[i] == s[i]) {
						++i;
					}
					if (mot[i] == '\0' && s[i] == '\0') {
						return true;
					}
				}
				return false;
			}

			/// (02/12/2026, scripts-communs-8) Contre-épreuve NK_WS_MUTATION=sc8_as_socle, lue une fois : le socle ne pose
			/// plus la fabrique des chaînes (un script qui écrit une chaîne littérale ne compile plus).
			bool MutationSocleAs() noexcept {
				static int lu = -1;
				if (lu < 0) {
					const char *v = env::GetEnvVar("NK_WS_MUTATION");
					const char *const nom = "sc8_as_socle";
					uint32 i = 0u;
					for (; v != nullptr && v[i] != '\0' && v[i] == nom[i]; ++i) {
					}
					lu = (v != nullptr && v[i] == '\0' && nom[i] == '\0') ? 1 : 0;
				}
				return lu == 1;
			}

			/// (06/12/2026, ukblob-langages-5) Vrai si NK_WS_MUTATION vaut `nom` (lu à chaque appel : rare, au chargement).
			bool MutationNommee(const char *nom) noexcept {
				const char *v = env::GetEnvVar("NK_WS_MUTATION");
				return v != nullptr && NkStringView(v) == NkStringView(nom);
			}

		} // namespace

		bool NkAsEnregistrerSocle(asIScriptEngine *m) noexcept {
			if (m == nullptr) {
				return false;
			}
			bool ok = true;
			const auto r = [&ok](int code) {
				if (code < 0) {
					ok = false;
				}
			};
			r(m->SetDefaultNamespace(""));
			r(m->RegisterGlobalFunction("float min(float, float)", asFUNCTION(MinGenerique), asCALL_GENERIC));
			r(m->RegisterGlobalFunction("float max(float, float)", asFUNCTION(MaxGenerique), asCALL_GENERIC));
			r(m->RegisterObjectType("string", static_cast<int>(sizeof(NkString)), asOBJ_VALUE | asOBJ_APP_CLASS_CDAK));
			r(m->RegisterObjectBehaviour("string", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(ChaineConstruire),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("string", asBEHAVE_CONSTRUCT, "void f(const string &in)", asFUNCTION(ChaineCopier),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("string", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(ChaineDetruire), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string &opAssign(const string &in)", asFUNCTION(ChaineAffecter),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string &opAddAssign(const string &in)", asFUNCTION(ChaineAjouterAffecter),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "bool opEquals(const string &in) const", asFUNCTION(ChaineEgale),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string opAdd(const string &in) const", asFUNCTION(ChaineConcatener),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string opAdd(int) const", asFUNCTION(ChaineConcatenerEntier), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string opAdd(float) const", asFUNCTION(ChaineConcatenerReel), asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "uint length() const", asFUNCTION(ChaineLongueur), asCALL_GENERIC));
			if (!MutationSocleAs()) {
				r(m->RegisterStringFactory("string", &gFabriqueDeChaines));
			}
			// (06/12/2026, ukblob-langages-5) Le tableau array<T> (T[]) et les méthodes de texte, sur NkVector et NkString
			// (NkAsConteneurs ; jamais les modules d'extension d'AngelScript, qui sont en std::). Contre-épreuve :
			// NK_WS_MUTATION=as_sans_conteneurs -> les sondes SondeTableau / SondeChaineIndex / SondeChaineSub ne
			// compilent plus.
			if (ok && !MutationNommee("as_sans_conteneurs")) {
				r(NkAsEnregistrerConteneurs(m) ? 0 : -1);
			}
			return ok;
		}

		// ── La machine ───────────────────────────────────────────────────────────────────────────────────────────
		namespace {

			/// La pile d'un contexte, en octets : une récursion sans fin lève « Stack overflow » au lieu d'épuiser la
			/// mémoire (AngelScript, sans borne par défaut).
			constexpr asPWORD kPileMax = static_cast<asPWORD>(1u) << 20u;
			constexpr uint32 kMaxParams = 8u;

			bool Egal(const char *a, const char *b) noexcept {
				if (a == nullptr || b == nullptr) {
					return false;
				}
				uint32 i = 0u;
				for (; a[i] != '\0' && a[i] == b[i]; ++i) {
				}
				return a[i] == b[i];
			}

			/// Un identifiant d'AngelScript, et pas un mot réservé.
			bool NomValide(const char *s) noexcept {
				if (s == nullptr || s[0] == '\0' || MotReserveAs(s)) {
					return false;
				}
				for (uint32 i = 0u; s[i] != '\0'; ++i) {
					const char c = s[i];
					const bool lettre = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
					if (!lettre && !(i > 0u && c >= '0' && c <= '9')) {
						return false;
					}
				}
				return true;
			}

			/// Les contre-épreuves (NK_WS_MUTATION), lues une fois : 1 = sc7_as_imbrique (un appel imbriqué n'empile
			/// plus l'état du contexte) ; 2 = sc7_as_generation (une instance libérée se relit) ; 3 = sc7_as_pile_max
			/// (la pile n'est plus bornée).
			int MutationAs() noexcept {
				static int lu = -1;
				if (lu < 0) {
					lu = 0;
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *const noms[] = {"sc7_as_imbrique", "sc7_as_generation", "sc7_as_pile_max"};
					for (int k = 0; k < 3 && m != nullptr; ++k) {
						lu = Egal(m, noms[k]) ? k + 1 : lu;
					}
				}
				return lu;
			}

			/// `Unkeny::Valeur` : ce qu'une native rend au script. Elle POSSÈDE son texte (NkValeur ne le garde que le
			/// temps d'un appel ; un script, lui, garde sa valeur).
			struct ValeurAs {
					float64 x = 0.0;
					float64 y = 0.0;
					uint64 entite = 0u;
					uint32 genre = 0u;
					NkString texte;
			};

			ValeurAs VersAs(const NkValeur &v) noexcept {
				ValeurAs a;
				a.genre = static_cast<uint32>(v.genre);
				a.x = v.x;
				a.y = v.y;
				a.entite = v.entite;
				if (v.genre == NkGenreValeur::NK_TEXTE && v.texte != nullptr) {
					a.texte = NkString(v.texte);
				}
				return a;
			}

			NkValeur VersNk(const ValeurAs &a) noexcept {
				NkValeur v;
				v.genre = a.genre <= static_cast<uint32>(NkGenreValeur::NK_VEC2) ? static_cast<NkGenreValeur>(static_cast<uint8>(a.genre))
																				  : NkGenreValeur::NK_RIEN;
				v.x = a.x;
				v.y = a.y;
				v.entite = a.entite;
				v.texte = v.genre == NkGenreValeur::NK_TEXTE ? a.texte.CStr() : nullptr;
				return v;
			}

			/// Un entier : l'entité si c'en est une, sinon la partie entière du nombre.
			int64 EntierDe(const NkValeur &v) noexcept {
				return v.genre == NkGenreValeur::NK_ENTITE ? static_cast<int64>(v.entite) : static_cast<int64>(v.x);
			}

			uint32 Decalage(const void *base, const void *membre) noexcept {
				return static_cast<uint32>(static_cast<const uint8 *>(membre) - static_cast<const uint8 *>(base));
			}

			const ValeurAs &Soi(asIScriptGeneric *g) noexcept {
				return *static_cast<const ValeurAs *>(g->GetObject());
			}

			void ValeurConstruire(asIScriptGeneric *g) {
				memory::NkConstruct<ValeurAs>(static_cast<ValeurAs *>(g->GetObject()));
			}
			void ValeurCopier(asIScriptGeneric *g) {
				memory::NkConstruct<ValeurAs>(static_cast<ValeurAs *>(g->GetObject()),
											  *static_cast<const ValeurAs *>(g->GetArgAddress(0)));
			}
			void ValeurDetruire(asIScriptGeneric *g) {
				static_cast<ValeurAs *>(g->GetObject())->~ValeurAs();
			}
			void ValeurAffecter(asIScriptGeneric *g) {
				ValeurAs *v = static_cast<ValeurAs *>(g->GetObject());
				*v = *static_cast<const ValeurAs *>(g->GetArgAddress(0));
				g->SetReturnAddress(v);
			}
			void ValeurEnDouble(asIScriptGeneric *g) {
				g->SetReturnDouble(Soi(g).x);
			}
			void ValeurEnFloat(asIScriptGeneric *g) {
				g->SetReturnFloat(static_cast<float>(Soi(g).x));
			}
			void ValeurEnInt64(asIScriptGeneric *g) {
				g->SetReturnQWord(static_cast<asQWORD>(EntierDe(VersNk(Soi(g)))));
			}
			void ValeurEnInt(asIScriptGeneric *g) {
				g->SetReturnDWord(static_cast<asDWORD>(static_cast<int32>(EntierDe(VersNk(Soi(g))))));
			}
			void ValeurEnBool(asIScriptGeneric *g) {
				g->SetReturnByte(VersNk(Soi(g)).EstVrai() ? 1u : 0u);
			}
			void ValeurEnTexte(asIScriptGeneric *g) {
				const NkValeur v = VersNk(Soi(g));
				NkString t;
				char b[48] = {};
				switch (v.genre) {
					case NkGenreValeur::NK_TEXTE:
						t = NkString(v.texte != nullptr ? v.texte : "");
						break;
					case NkGenreValeur::NK_REEL:
						(void)NkSnprintf(b, sizeof(b), "%g", v.x);
						t = NkString(b);
						break;
					case NkGenreValeur::NK_ENTIER:
					case NkGenreValeur::NK_ENTITE:
						(void)NkSnprintf(b, sizeof(b), "%lld", static_cast<long long>(EntierDe(v)));
						t = NkString(b);
						break;
					case NkGenreValeur::NK_BOOLEEN:
						t = NkString(v.x != 0.0 ? "true" : "false");
						break;
					default:
						break;
				}
				g->SetReturnObject(&t);
			}

			/// (07/12/2026, ukblob-langages-7) LES OPÉRATEURS ENTRE DEUX VALEURS. AngelScript refuse tout opérateur binaire
			/// entre deux objets qui ne le surchargent pas, même quand chacun se convertit en nombre (as_compiler.cpp :
			/// « No matching operator that takes the types 'Unkeny::Valeur' and 'Unkeny::Valeur' ») : « GetX(a) - GetX(b) »
			/// ou « FindByName("A") == FindByName("B") » ne compilaient pas, alors que C#, Lua et Python les acceptent. Les
			/// nombres se calculent en double (comme opImplConv double) ; l'égalité compare deux entités par leur
			/// identifiant, deux textes par leur contenu, le reste par x et y. && et || ne se surchargent pas en AngelScript :
			/// voir l'indice de NoterMessage. Contre-épreuve : NK_WS_MUTATION=as_valeur_sans_operateurs.
			const ValeurAs &Autre(asIScriptGeneric *g) noexcept {
				return *static_cast<const ValeurAs *>(g->GetArgAddress(0));
			}
			void ValeurPlus(asIScriptGeneric *g) {
				g->SetReturnDouble(Soi(g).x + Autre(g).x);
			}
			void ValeurMoins(asIScriptGeneric *g) {
				g->SetReturnDouble(Soi(g).x - Autre(g).x);
			}
			void ValeurFois(asIScriptGeneric *g) {
				g->SetReturnDouble(Soi(g).x * Autre(g).x);
			}
			void ValeurDivise(asIScriptGeneric *g) {
				g->SetReturnDouble(Soi(g).x / Autre(g).x);
			}
			void ValeurEgale(asIScriptGeneric *g) {
				const ValeurAs &a = Soi(g);
				const ValeurAs &b = Autre(g);
				const uint32 entite = static_cast<uint32>(NkGenreValeur::NK_ENTITE);
				const uint32 texte = static_cast<uint32>(NkGenreValeur::NK_TEXTE);
				bool egal = false;
				if (a.genre == entite || b.genre == entite) {
					egal = a.genre == b.genre && a.entite == b.entite;
				} else if (a.genre == texte || b.genre == texte) {
					egal = a.genre == b.genre && a.texte == b.texte;
				} else {
					egal = a.x == b.x && a.y == b.y;
				}
				g->SetReturnByte(egal ? 1u : 0u);
			}
			void ValeurComparer(asIScriptGeneric *g) {
				const float64 a = Soi(g).x, b = Autre(g).x;
				const int32 c = a < b ? -1 : (a > b ? 1 : 0);
				g->SetReturnDWord(static_cast<asDWORD>(c));
			}

			class NkMachineAngelScript;
			void MessageAs(const asSMessageInfo *msg, void *machine);
			void NativeAs(asIScriptGeneric *g);

			class NkMachineAngelScript final : public NkMachineScript {
				public:
					NkMachineAngelScript() noexcept {
						mMoteur = asCreateScriptEngine();
						if (mMoteur == nullptr) {
							NoterErreur("asCreateScriptEngine a échoué");
							return;
						}
						mMoteur->SetUserData(this);
						(void)mMoteur->SetMessageCallback(asFUNCTION(MessageAs), this, asCALL_CDECL);
						if (MutationAs() != 3) {
							(void)mMoteur->SetEngineProperty(asEP_MAX_STACK_SIZE, kPileMax);
						}
						if (!NkAsEnregistrerSocle(mMoteur)) {
							NoterErreur("le socle AngelScript (string, min, max) est refusé");
							mMoteur->ShutDownAndRelease();
							mMoteur = nullptr;
							return;
						}
						mIdChaine = mMoteur->GetTypeIdByDecl("string");
						mContexte = mMoteur->CreateContext();
						if (mContexte == nullptr) {
							NoterErreur("CreateContext a échoué");
						}
					}

					~NkMachineAngelScript() noexcept override {
						for (usize k = 0u; k < mCases.Size(); ++k) {
							asIScriptObject *o = mCases[k].objet;
							mCases[k].objet = nullptr;
							if (o != nullptr) {
								o->Release();
							}
						}
						if (mContexte != nullptr) {
							mContexte->Release();
							mContexte = nullptr;
						}
						if (mMoteur != nullptr) {
							mMoteur->ShutDownAndRelease();
							mMoteur = nullptr;
						}
					}

					const char *Langage() const noexcept override {
						return "as";
					}
					bool Prete() const noexcept override {
						return mMoteur != nullptr && mContexte != nullptr;
					}

					bool PoserNatives(const char *module, const char *declarer, const NkNative *natives,
									  uint32 nombre) noexcept override {
						if (!Prete() || !NomValide(module)) {
							NoterErreur("machine AngelScript absente, ou nom de module invalide");
							return false;
						}
						if (!AccepterNatives(module, natives, nombre, mNbNatives)) {
							return false; // (07/12/2026, ukblob-langages-8) le plafond, nomme (DerniereErreur)
						}
						mErreur[0] = '\0';
						bool ok = mMoteur->SetDefaultNamespace(module) >= 0;
						if (ok && mIdValeur < 0) {
							ok = EnregistrerValeur();
							(void)NkSnprintf(mEspace, sizeof(mEspace), "%s", module);
							char decl[96] = {};
							(void)NkSnprintf(decl, sizeof(decl), "%s::Valeur", module);
							mIdValeur = ok ? mMoteur->GetTypeIdByDecl(decl) : -1;
							ok = ok && mIdValeur >= 0;
						}
						for (uint32 i = 0u; ok && i < nombre && mNbNatives < kMaxNatives; ++i) {
							if (natives[i].fonction == nullptr || !NomValide(natives[i].nom)) {
								continue; // un nom refusé par AngelScript invaliderait toute la configuration
							}
							mNatives[mNbNatives] = natives[i];
							char decl[192] = {};
							(void)NkSnprintf(decl, sizeof(decl), "%s::Valeur %s(const ?&in ...)", mEspace, natives[i].nom);
							if (mMoteur->RegisterGlobalFunction(decl, asFUNCTION(NativeAs), asCALL_GENERIC, &mNatives[mNbNatives]) >= 0) {
								++mNbNatives;
							}
						}
						(void)mMoteur->SetDefaultNamespace("");
						if (ok && NomValide(declarer)) {
							mPrelude = NkString::Format("namespace %s { shared interface %s {} }\n", module, declarer);
						}
						return ok;
					}

					bool Charger(const char *nomSection, const char *source) noexcept override {
						mErreur[0] = '\0';
						if (!Prete() || source == nullptr) {
							NoterErreur("machine AngelScript absente ou source nulle");
							return false;
						}
						const char *section = nomSection != nullptr ? nomSection : "script";
						// (06/12/2026, ukblob-langages-5 ; décision du coordinateur : « tous les .as d'un projet se
						// compilent en UN SEUL module par projet, donc l'état est partagé entre fichiers, comme le C# d'un
						// projet »). Avant, chaque fichier était SON module (ChargerParFichier, gardé tel quel) : une
						// globale d'UKOutils.as n'était pas vue de Niveau.as, et un héritier en tenait une COPIE.
						// Contre-épreuve : NK_WS_MUTATION=as_module_par_fichier -> le chemin d'avant (les options, la file
						// des clics et le niveau en cours d'UKBlob ne se partagent plus : le parcours des clics échoue).
						if (MutationNommee("as_module_par_fichier")) {
							return ChargerParFichier(section, source);
						}
						return ChargerDansLeProjet(section, source);
					}

					/// (ukblob-langages-5) Le fichier `section` rejoint LE MODULE DU PROJET (la machine sert un projet ;
					/// les fichiers d'un autre projet y entreraient aussi). Tout le projet se recompile : une classe
					/// d'AngelScript ne voit que son module. Un fichier déjà compilé tel quel n'est pas recompilé. Un échec
					/// laisse servir le module d'avant ; le fichier ATTEND alors (il utilise peut-être un fichier qui vient
					/// après : l'hôte le relance quand un autre se charge) et la première erreur est rendue.
					/// Limite : un fichier retiré du projet reste dans le module jusqu'au prochain démarrage.
					bool ChargerDansLeProjet(const char *section, const char *source) noexcept {
						const NkString nomS(section);
						const NkString texte(source);
						const usize deja = Indice(mSectionsProjet, nomS);
						if (deja < mSectionsProjet.Size() && mSourcesProjet[deja] == texte && !mModules.Empty()) {
							(void)Retirer(mSectionsAttente, mSourcesAttente, nomS);
							return true;
						}
						NkVector<NkString> sections = mSectionsProjet;
						NkVector<NkString> sources = mSourcesProjet;
						Poser(sections, sources, nomS, texte);
						// 1. le projet, ce fichier et ceux qui attendent : un fichier qui attendait celui-ci compile avec lui
						if (!mSectionsAttente.Empty()) {
							NkVector<NkString> s1 = sections;
							NkVector<NkString> t1 = sources;
							for (usize k = 0u; k < mSectionsAttente.Size(); ++k) {
								if (mSectionsAttente[k] != nomS) {
									Poser(s1, t1, mSectionsAttente[k], mSourcesAttente[k]);
								}
							}
							if (Construire(s1, t1, section)) {
								mSectionsAttente.Clear();
								mSourcesAttente.Clear();
								return true;
							}
						}
						// 2. le projet et ce fichier
						if (Construire(sections, sources, section)) {
							(void)Retirer(mSectionsAttente, mSourcesAttente, nomS);
							return true;
						}
						Poser(mSectionsAttente, mSourcesAttente, nomS, texte);
						return false;
					}

					/// Compile `sections` en UN module neuf. Réussi : il remplace le module du projet (les instances
					/// vivantes gardent le code de leur module, comme après un rechargement). Raté : le module d'avant
					/// reste, mErreur dit la première erreur.
					bool Construire(const NkVector<NkString> &sections, const NkVector<NkString> &sources,
									const char *section) noexcept {
						mErreur[0] = '\0';
						char nom[32] = {};
						(void)NkSnprintf(nom, sizeof(nom), "nkas_%u", static_cast<unsigned int>(mProchainModule++));
						asIScriptModule *mod = mMoteur->GetModule(nom, asGM_ALWAYS_CREATE);
						if (mod == nullptr) {
							NoterErreur("GetModule a échoué");
							return false;
						}
						bool ajoute = mPrelude.Empty() || mod->AddScriptSection("nk_prelude", mPrelude.CStr()) >= 0;
						for (usize k = 0u; ajoute && k < sections.Size(); ++k) {
							ajoute = mod->AddScriptSection(sections[k].CStr(), sources[k].CStr()) >= 0;
						}
						const int r = ajoute ? mod->Build() : asERROR;
						if (r < 0) {
							if (mErreur[0] == '\0') {
								(void)NkSnprintf(mErreur, kTailleErreur, "%s : la compilation AngelScript a échoué (code %d)", section, r);
							}
							mod->Discard();
							return false;
						}
						for (usize k = 0u; k < mModules.Size(); ++k) {
							mModules[k].module->Discard();
						}
						mModules.Clear();
						ModuleAs m;
						m.module = mod;
						m.section = NkString("(projet)");
						m.sections = sections;
						m.sources = sources;
						mModules.PushBack(m);
						mSectionsProjet = sections;
						mSourcesProjet = sources;
						return true;
					}

					static usize Indice(const NkVector<NkString> &noms, const NkString &nom) noexcept {
						for (usize k = 0u; k < noms.Size(); ++k) {
							if (noms[k] == nom) {
								return k;
							}
						}
						return noms.Size();
					}
					/// Remplace la source de `nom` (même rang), ou l'ajoute à la fin.
					static void Poser(NkVector<NkString> &noms, NkVector<NkString> &textes, const NkString &nom,
									  const NkString &texte) noexcept {
						const usize k = Indice(noms, nom);
						if (k < noms.Size()) {
							textes[k] = texte;
							return;
						}
						noms.PushBack(nom);
						textes.PushBack(texte);
					}
					static bool Retirer(NkVector<NkString> &noms, NkVector<NkString> &textes, const NkString &nom) noexcept {
						const usize k = Indice(noms, nom);
						if (k >= noms.Size()) {
							return false;
						}
						noms.Erase(noms.Begin() + k);
						textes.Erase(textes.Begin() + k);
						return true;
					}

					/// Le chemin d'avant le 06/12/2026 (un module par fichier, l'héritier recevant les sections de sa base),
					/// gardé pour la contre-épreuve as_module_par_fichier.
					bool ChargerParFichier(const char *section, const char *source) noexcept {
						char nom[32] = {};
						(void)NkSnprintf(nom, sizeof(nom), "nkas_%u", static_cast<unsigned int>(mProchainModule++));
						// (02/12/2026, scripts-communs-11) L'HÉRITAGE ENTRE FICHIERS : « class Niveau : NiveauBase » dont la
						// base vit dans un AUTRE module (son fichier). Le module de l'héritier reçoit d'abord les sections du
						// module de la base (la base, et ses propres parentes), puis la sienne. La base doit être chargée
						// avant (l'hôte s'en charge : NkScriptsTexte). Contre-épreuve : NK_WS_MUTATION=sc11_as_sans_parent
						// (le module de l'héritier seul) -> la compilation échoue (« G06_NiveauBase » inconnue), (her1) et
						// le G06 AngelScript ROUGES.
						char classe[64];
						char parent[64];
						NkClasseDeSection(section, classe, sizeof(classe));
						const ModuleAs *mp = nullptr;
						if (!MutationSansParent() && NkParentDeClasse(source, classe, "as", parent, sizeof(parent))) {
							mp = ModuleDeClasse(parent);
						}
						asIScriptModule *mod = mMoteur->GetModule(nom, asGM_ALWAYS_CREATE);
						if (mod == nullptr) {
							NoterErreur("GetModule a échoué");
							return false;
						}
						bool ajoute = mPrelude.Empty() || mod->AddScriptSection("nk_prelude", mPrelude.CStr()) >= 0;
						for (usize k = 0u; ajoute && mp != nullptr && k < mp->sections.Size(); ++k) {
							ajoute = mod->AddScriptSection(mp->sections[k].CStr(), mp->sources[k].CStr()) >= 0;
						}
						ajoute = ajoute && mod->AddScriptSection(section, source) >= 0;
						const int r = ajoute ? mod->Build() : asERROR;
						if (r < 0) {
							if (mErreur[0] == '\0') {
								(void)NkSnprintf(mErreur, kTailleErreur, "%s : la compilation AngelScript a échoué (code %d)", section, r);
							}
							mod->Discard();
							return false;
						}
						// (scripts-communs-11) les sections héritées, copiées tant que `mp` est sûr
						NkVector<NkString> heritees;
						NkVector<NkString> sourcesHeritees;
						if (mp != nullptr) {
							heritees = mp->sections;
							sourcesHeritees = mp->sources;
						}
						// Le module précédent de la même section est remplacé (retiré du moteur) : ses instances vivantes
						// gardent leur code ; les nouvelles prennent celui-ci. Les autres modules gardent leur rang.
						for (usize k = 0u; k < mModules.Size(); ++k) {
							if (mModules[k].section == section) {
								mModules[k].module->Discard();
								for (usize j = k + 1u; j < mModules.Size(); ++j) {
									mModules[j - 1u] = mModules[j];
								}
								mModules.PopBack();
								break;
							}
						}
						ModuleAs m;
						m.module = mod;
						m.section = NkString(section);
						// (scripts-communs-11) les sections héritées (copiées AVANT le retrait d'un module de même section :
						// mp peut pointer dans mModules), puis la sienne
						if (mp != nullptr) {
							m.sections = heritees;
							m.sources = sourcesHeritees;
						}
						m.sections.PushBack(NkString(section));
						m.sources.PushBack(NkString(source));
						mModules.PushBack(m);
						return true;
					}

					static bool MutationSansParent() noexcept {
						static int lu = -1;
						if (lu < 0) {
							const char *m = env::GetEnvVar("NK_WS_MUTATION");
							lu = (m != nullptr && NkStringView(m) == NkStringView("sc11_as_sans_parent")) ? 1 : 0;
						}
						return lu == 1;
					}

					bool ConnaitClasse(const char *classe) const noexcept override {
						return Prete() && classe != nullptr && TypeDe(classe) != nullptr;
					}
					/// (02/12/2026, scripts-communs-12) La ligne de la fonction AngelScript qui appelle la native en cours.
					int32 LigneCourante() const noexcept override {
						asIScriptContext *ctx = asGetActiveContext();
						if (ctx == nullptr) {
							return 0;
						}
						const int ligne = ctx->GetLineNumber(0);
						return ligne > 0 ? static_cast<int32>(ligne) : 0;
					}

					void *Creer(const char *classe) noexcept override {
						asITypeInfo *t = (Prete() && classe != nullptr) ? TypeDe(classe) : nullptr;
						if (t == nullptr) {
							NoterErreur("classe AngelScript inconnue (class Nom : Unkeny::Script la déclare)");
							return nullptr;
						}
						asIScriptFunction *fabrique = nullptr;
						for (asUINT i = 0u; i < t->GetFactoryCount() && fabrique == nullptr; ++i) {
							asIScriptFunction *f = t->GetFactoryByIndex(i);
							fabrique = (f != nullptr && f->GetParamCount() == 0u) ? f : nullptr;
						}
						if (fabrique == nullptr) {
							NoterErreur("classe AngelScript sans constructeur sans paramètre");
							return nullptr;
						}
						bool imbrique = false;
						if (!Ouvrir(fabrique, imbrique)) {
							return nullptr;
						}
						const int r = mContexte->Execute();
						asIScriptObject *o = nullptr;
						if (r == asEXECUTION_FINISHED) {
							o = *static_cast<asIScriptObject **>(mContexte->GetAddressOfReturnValue());
							if (o != nullptr) {
								o->AddRef();
							}
						} else {
							NoterExecution(r, fabrique);
						}
						Fermer(imbrique);
						if (o == nullptr) {
							return nullptr;
						}
						// Une CASE à génération (l'objet est rangé APRÈS l'exécution : un constructeur qui crée d'autres
						// instances a pu agrandir le tableau).
						uint32 k = 0u;
						if (!mLibres.Empty()) {
							k = mLibres.Back();
							mLibres.PopBack();
						} else {
							k = static_cast<uint32>(mCases.Size());
							mCases.PushBack(CaseAs());
						}
						mCases[k].objet = o;
						mCases[k].generation = mCases[k].generation + 1u;
						const uint64 masque = (static_cast<uint64>(1u) << kBitsCase) - 1u;
						const uint64 cle = ((static_cast<uint64>(mCases[k].generation) & masque) << kBitsCase) | static_cast<uint64>(k + 1u);
						return reinterpret_cast<void *>(static_cast<uintptr>(cle));
					}

					void Liberer(void *instance) noexcept override {
						CaseAs *c = Case(instance);
						if (c == nullptr) {
							return;
						}
						asIScriptObject *o = c->objet;
						c->objet = nullptr;
						mLibres.PushBack(static_cast<uint32>(c - &mCases[0]));
						o->Release(); // en dernier : un destructeur de script peut créer des instances (le tableau bouge)
					}

					NkAppel Appeler(void *instance, const char *methode, const NkValeur *args,
									uint32 nombre) noexcept override {
						return AppelerInterne(instance, methode, args, nombre, nullptr);
					}
					/// (10/12/2026, nkora-lua-7) La valeur rendue : lue par GetAddressOfReturnValue AVANT Fermer (qui rend
					/// le contexte), selon le type de retour de la méthode (void : NK_RIEN).
					NkAppel AppelerAvecValeur(void *instance, const char *methode, const NkValeur *args, uint32 nombre,
											  NkValeur &sortie) noexcept override {
						sortie = NkValeur();
						return AppelerInterne(instance, methode, args, nombre, &sortie);
					}
					/// (nkora-lua-7) Le corps d'Appeler (inchangé), et `sortie` : nul, rien n'est lu (comme avant).
					NkAppel AppelerInterne(void *instance, const char *methode, const NkValeur *args, uint32 nombre,
										   NkValeur *sortie) noexcept {
						CaseAs *c = Prete() ? Case(instance) : nullptr;
						if (c == nullptr || methode == nullptr) {
							return NkAppel::NK_ABSENTE;
						}
						asIScriptObject *o = c->objet;
						asIScriptFunction *f = Methode(o->GetObjectType(), methode);
						if (f == nullptr) {
							return NkAppel::NK_ABSENTE;
						}
						const asUINT np = f->GetParamCount();
						if (np > kMaxParams) {
							(void)NkSnprintf(mErreur, kTailleErreur, "%s : plus de %u paramètres", methode, static_cast<unsigned int>(kMaxParams));
							return NkAppel::NK_ERREUR;
						}
						bool imbrique = false;
						if (!Ouvrir(f, imbrique)) {
							return NkAppel::NK_ERREUR;
						}
						o->AddRef(); // vivant pendant l'appel, même si le script se fait libérer
						NkString chaines[kMaxParams];
						ValeurAs valeurs[kMaxParams];
						uint64 prims[kMaxParams] = {};
						bool ok = mContexte->SetObject(o) >= 0;
						asUINT mauvais = 0u;
						for (asUINT i = 0u; i < np && ok; ++i) {
							ok = PoserArg(f, i, i < nombre && args != nullptr ? args[i] : NkValeur(), chaines[i], valeurs[i], prims[i]);
							mauvais = ok ? mauvais : i;
						}
						NkAppel resultat = NkAppel::NK_FAITE;
						if (!ok) {
							(void)NkSnprintf(mErreur, kTailleErreur,
											 "%s : le paramètre %u n'est pas d'un type pris en charge (bool, entiers, réels, string, Valeur)",
											 methode, static_cast<unsigned int>(mauvais));
							resultat = NkAppel::NK_ERREUR;
						} else {
							const int r = mContexte->Execute();
							if (r != asEXECUTION_FINISHED) {
								NoterExecution(r, f);
								resultat = NkAppel::NK_ERREUR;
							} else if (sortie != nullptr) {
								// (nkora-lua-7) Une référence rendue : l'adresse lue est celle du pointeur vers la valeur.
								asDWORD drapeaux = 0u;
								const int tid = f->GetReturnTypeId(&drapeaux);
								void *p = tid != asTYPEID_VOID ? mContexte->GetAddressOfReturnValue() : nullptr;
								if (p != nullptr && (drapeaux & asTM_INOUTREF) != 0u) {
									p = *static_cast<void **>(p);
								}
								if (p != nullptr && (tid & asTYPEID_OBJHANDLE) == 0) {
									*sortie = GarderRendu(Lire(tid, p));
								}
							}
						}
						Fermer(imbrique);
						o->Release();
						return resultat;
					}

					/// Une native appelée par le script (NativeAs).
					void Native(const NkNative &f, asIScriptGeneric *g) noexcept {
						static constexpr uint32 kMaxArgs = 16u;
						NkValeur vals[kMaxArgs];
						const int argc = g->GetArgCount();
						const uint32 nb = argc < 0 ? 0u : (static_cast<uint32>(argc) < kMaxArgs ? static_cast<uint32>(argc) : kMaxArgs);
						for (uint32 i = 0u; i < nb; ++i) {
							vals[i] = Lire(g->GetArgTypeId(i), g->GetArgAddress(i));
						}
						NkValeur r;
						if (!f.fonction(f.donnees, vals, nb, r)) {
							// Pas de valeur rendue : sur une exception, AngelScript ne détruit pas la valeur de retour.
							char t[kTailleErreur] = {};
							(void)NkSnprintf(t, sizeof(t), "%s : %s", f.nom, r.texte != nullptr ? r.texte : "refus");
							asIScriptContext *ctx = asGetActiveContext();
							if (ctx != nullptr) {
								(void)ctx->SetException(t);
							}
							return;
						}
						ValeurAs v = VersAs(r);
						(void)g->SetReturnObject(&v);
					}

					/// La première erreur d'une compilation (la plus utile), avec son fichier et sa ligne.
					void NoterMessage(const char *section, int ligne, int colonne, const char *message) noexcept {
						if (mErreur[0] == '\0') {
							// (07/12/2026, ukblob-langages-7) L'INDICE : « a && b » entre deux résultats de natives (deux
							// Unkeny::Valeur) ne compile pas, et le message d'AngelScript ne dit pas quoi écrire. && || ^^ ne se
							// surchargent pas : on dit la forme qui marche. Contre-épreuve : NK_WS_MUTATION=as_sans_indice.
							const NkString m(message != nullptr ? message : "");
							const bool deuxValeurs = m.Contains("No matching operator") && m.Contains("::Valeur' and '") &&
													 m.Contains("::Valeur' found") && !MutationNommee("as_sans_indice");
							(void)NkSnprintf(mErreur, kTailleErreur, "%s (%d, %d) : %s%s", section != nullptr ? section : "?", ligne,
											 colonne, m.CStr(),
											 deuxValeurs ? " (deux valeurs rendues par des natives : seuls + - * / == != < > <= >= les lient"
														   " en AngelScript ; écris bool(a) && bool(b), ou range-les d'abord dans des variables typées)"
														 : "");
						}
					}

					int64 Profondeur() const noexcept {
						if (!Prete()) {
							return -1;
						}
						asUINT n = 0u;
						(void)mContexte->IsNested(&n);
						return static_cast<int64>(n) + (mContexte->GetState() == asEXECUTION_ACTIVE ? 1 : 0);
					}

				private:
					struct CaseAs {
							asIScriptObject *objet = nullptr;
							uint32 generation = 0u;
					};
					struct ModuleAs {
							asIScriptModule *module = nullptr;
							NkString section;
							// (02/12/2026, scripts-communs-11) L'HÉRITAGE : les sections du module, la sienne EN DERNIER
							// (avant elle, celles de sa classe parente, et de la parente de celle-ci...). Un héritier les
							// reprend toutes : une classe d'AngelScript ne voit que les classes de son propre module.
							NkVector<NkString> sections;
							NkVector<NkString> sources;
					};
					/// La clé d'une instance : (génération << kBitsCase) | (case + 1). Sur 32 bits, 16 bits chacun.
					static constexpr uint32 kBitsCase = sizeof(uintptr) >= 8u ? 32u : 16u;

					/// La case vivante d'une instance ; nul : nulle, inconnue, ou libérée (génération dépassée).
					CaseAs *Case(void *instance) noexcept {
						const uint64 cle = static_cast<uint64>(reinterpret_cast<uintptr>(instance));
						const uint64 masque = (static_cast<uint64>(1u) << kBitsCase) - 1u;
						const uint64 k = cle & masque;
						const uint64 g = (cle >> kBitsCase) & masque;
						if (k == 0u || k > static_cast<uint64>(mCases.Size())) {
							return nullptr;
						}
						CaseAs &c = mCases[static_cast<usize>(k - 1u)];
						const bool memeGeneration = (static_cast<uint64>(c.generation) & masque) == g;
						return (c.objet != nullptr && (memeGeneration || MutationAs() == 2)) ? &c : nullptr;
					}

					/// La classe `classe` du module le plus récent qui la déclare (classe de script, avec une fabrique).
					asITypeInfo *TypeDe(const char *classe) const noexcept {
						for (usize i = mModules.Size(); i > 0u; --i) {
							asIScriptModule *mod = mModules[i - 1u].module;
							asITypeInfo *t = mod != nullptr ? mod->GetTypeInfoByName(classe) : nullptr;
							if (t != nullptr && (t->GetFlags() & asOBJ_SCRIPT_OBJECT) != 0u && t->GetFactoryCount() > 0u) {
								return t;
							}
						}
						return nullptr;
					}

					/// (scripts-communs-11) Le module dont la PROPRE section déclare la classe `classe` (le fichier de la
					/// base : « Contenu/Scripts/G06_NiveauBase.as » pour « G06_NiveauBase »), le plus récent ; sinon un
					/// module qui la déclare (une copie chez un héritier, ou un fichier qui en déclare plusieurs).
					const ModuleAs *ModuleDeClasse(const char *classe) const noexcept {
						const ModuleAs *repli = nullptr;
						for (usize i = mModules.Size(); i > 0u; --i) {
							const ModuleAs &m = mModules[i - 1u];
							asITypeInfo *t = m.module != nullptr ? m.module->GetTypeInfoByName(classe) : nullptr;
							if (t == nullptr || (t->GetFlags() & asOBJ_SCRIPT_OBJECT) == 0u) {
								continue;
							}
							char propre[64];
							NkClasseDeSection(m.section.CStr(), propre, sizeof(propre));
							if (NkStringView(propre) == NkStringView(classe)) {
								return &m;
							}
							repli = repli != nullptr ? repli : &m;
						}
						return repli;
					}

					/// La première méthode de ce nom (virtuelle : le contexte trouve la vraie par l'objet).
					static asIScriptFunction *Methode(asITypeInfo *t, const char *nom) noexcept {
						for (asUINT i = 0u; t != nullptr && i < t->GetMethodCount(); ++i) {
							asIScriptFunction *f = t->GetMethodByIndex(i, true);
							if (f != nullptr && Egal(f->GetName(), nom)) {
								return f;
							}
						}
						return nullptr;
					}

					/// Prépare `f` dans le contexte ; s'il exécute déjà (une native qui rappelle la machine : réentrance),
					/// son état est empilé (PushState) et sera rendu par Fermer.
					bool Ouvrir(asIScriptFunction *f, bool &imbrique) noexcept {
						imbrique = mContexte->GetState() == asEXECUTION_ACTIVE;
						const bool empiler = imbrique && MutationAs() != 1;
						if (empiler && mContexte->PushState() < 0) {
							NoterErreur("appel imbriqué refusé (PushState : trop d'appels imbriqués)");
							return false;
						}
						if (mContexte->Prepare(f) < 0) {
							NoterErreur("Prepare a échoué (le contexte AngelScript est occupé)");
							if (empiler) {
								(void)mContexte->PopState();
							}
							return false;
						}
						return true;
					}
					void Fermer(bool imbrique) noexcept {
						if (imbrique) {
							(void)mContexte->PopState();
						} else {
							(void)mContexte->Unprepare();
						}
					}

					void NoterExecution(int r, asIScriptFunction *f) noexcept {
						char decl[160] = {};
						(void)NkSnprintf(decl, sizeof(decl), "%s", f != nullptr ? f->GetDeclaration(true, true, false) : "?");
						if (r == asEXECUTION_EXCEPTION) {
							const char *section = nullptr;
							int colonne = 0;
							const int ligne = mContexte->GetExceptionLineNumber(&colonne, &section);
							const char *texte = mContexte->GetExceptionString();
							(void)NkSnprintf(mErreur, kTailleErreur, "%s (%d, %d) : %s (dans %s)", section != nullptr ? section : "?",
											 ligne, colonne, texte != nullptr ? texte : "exception", decl);
						} else {
							(void)NkSnprintf(mErreur, kTailleErreur, "l'appel de %s a échoué (état %d)", decl, r);
						}
					}

					/// Une valeur du moteur, lue de ce que le script passe à une native (`const ?&in`).
					NkValeur Lire(int tid, const void *p) const noexcept {
						if (p == nullptr) {
							return NkValeur();
						}
						switch (tid) {
							case asTYPEID_BOOL:
								return NkValeur::Booleen(*static_cast<const uint8 *>(p) != 0u);
							case asTYPEID_INT8:
								return NkValeur::Entier(*static_cast<const int8 *>(p));
							case asTYPEID_INT16:
								return NkValeur::Entier(*static_cast<const int16 *>(p));
							case asTYPEID_INT32:
								return NkValeur::Entier(*static_cast<const int32 *>(p));
							case asTYPEID_INT64:
								return NkValeur::Entier(*static_cast<const int64 *>(p));
							case asTYPEID_UINT8:
								return NkValeur::Entier(*static_cast<const uint8 *>(p));
							case asTYPEID_UINT16:
								return NkValeur::Entier(*static_cast<const uint16 *>(p));
							case asTYPEID_UINT32:
								return NkValeur::Entier(*static_cast<const uint32 *>(p));
							case asTYPEID_UINT64:
								return NkValeur::Entier(static_cast<int64>(*static_cast<const uint64 *>(p)));
							case asTYPEID_FLOAT:
								return NkValeur::Reel(static_cast<float64>(*static_cast<const float32 *>(p)));
							case asTYPEID_DOUBLE:
								return NkValeur::Reel(*static_cast<const float64 *>(p));
							default:
								break;
						}
						if (tid == mIdChaine) {
							return NkValeur::Texte(static_cast<const NkString *>(p)->CStr());
						}
						if (tid == mIdValeur) {
							return VersNk(*static_cast<const ValeurAs *>(p));
						}
						return NkValeur(); // handles, objets de script, énumérations : rien
					}

					/// Le paramètre `i` de `f`, converti à son type (par valeur ou par référence).
					bool PoserArg(asIScriptFunction *f, asUINT i, const NkValeur &v, NkString &chaine, ValeurAs &valeur,
								  uint64 &prim) noexcept {
						int tid = 0;
						asDWORD drapeaux = 0u;
						if (f->GetParam(i, &tid, &drapeaux) < 0) {
							return false;
						}
						const bool ref = (drapeaux & asTM_INOUTREF) != 0u;
						const int64 n = EntierDe(v);
						switch (tid) {
							case asTYPEID_BOOL:
								return Primitif<uint8>(i, static_cast<uint8>(v.EstVrai() ? 1u : 0u), ref, prim);
							case asTYPEID_INT8:
								return Primitif<int8>(i, static_cast<int8>(n), ref, prim);
							case asTYPEID_UINT8:
								return Primitif<uint8>(i, static_cast<uint8>(n), ref, prim);
							case asTYPEID_INT16:
								return Primitif<int16>(i, static_cast<int16>(n), ref, prim);
							case asTYPEID_UINT16:
								return Primitif<uint16>(i, static_cast<uint16>(n), ref, prim);
							case asTYPEID_INT32:
								return Primitif<int32>(i, static_cast<int32>(n), ref, prim);
							case asTYPEID_UINT32:
								return Primitif<uint32>(i, static_cast<uint32>(n), ref, prim);
							case asTYPEID_INT64:
								return Primitif<int64>(i, n, ref, prim);
							case asTYPEID_UINT64:
								return Primitif<uint64>(i, static_cast<uint64>(n), ref, prim);
							case asTYPEID_FLOAT:
								return Primitif<float32>(i, static_cast<float32>(v.x), ref, prim);
							case asTYPEID_DOUBLE:
								return Primitif<float64>(i, v.x, ref, prim);
							default:
								break;
						}
						if (tid == mIdChaine) {
							chaine = NkString(v.genre == NkGenreValeur::NK_TEXTE && v.texte != nullptr ? v.texte : "");
							return (ref ? mContexte->SetArgAddress(i, &chaine) : mContexte->SetArgObject(i, &chaine)) >= 0;
						}
						if (tid == mIdValeur) {
							valeur = VersAs(v);
							return (ref ? mContexte->SetArgAddress(i, &valeur) : mContexte->SetArgObject(i, &valeur)) >= 0;
						}
						if ((tid & asTYPEID_OBJHANDLE) != 0) {
							return mContexte->SetArgObject(i, nullptr) >= 0; // un handle : nul
						}
						return false;
					}

					/// Un paramètre primitif : par valeur selon sa taille, ou par référence (rangé dans `prim`, octet par
					/// octet : le bon boutisme sur toute machine).
					template <typename T>
					bool Primitif(asUINT i, T valeur, bool ref, uint64 &prim) noexcept {
						if (ref) {
							prim = 0u;
							(void)memory::NkMemCopy(&prim, &valeur, sizeof(T));
							return mContexte->SetArgAddress(i, &prim) >= 0;
						}
						uint64 bits = 0u;
						(void)memory::NkMemCopy(&bits, &valeur, sizeof(T));
						switch (sizeof(T)) {
							case 1u:
								return mContexte->SetArgByte(i, static_cast<asBYTE>(bits & 0xFFu)) >= 0;
							case 2u:
								return mContexte->SetArgWord(i, static_cast<asWORD>(bits & 0xFFFFu)) >= 0;
							case 4u:
								return mContexte->SetArgDWord(i, static_cast<asDWORD>(bits & 0xFFFFFFFFu)) >= 0;
							default:
								return mContexte->SetArgQWord(i, static_cast<asQWORD>(bits)) >= 0;
						}
					}

					bool EnregistrerValeur() noexcept {
						bool ok = true;
						const auto r = [&ok](int code) {
							if (code < 0) {
								ok = false;
							}
						};
						asIScriptEngine *m = mMoteur;
						r(m->RegisterObjectType("Valeur", static_cast<int>(sizeof(ValeurAs)), asOBJ_VALUE | asOBJ_APP_CLASS_CDAK));
						r(m->RegisterObjectBehaviour("Valeur", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(ValeurConstruire),
													 asCALL_GENERIC));
						r(m->RegisterObjectBehaviour("Valeur", asBEHAVE_CONSTRUCT, "void f(const Valeur &in)",
													 asFUNCTION(ValeurCopier), asCALL_GENERIC));
						r(m->RegisterObjectBehaviour("Valeur", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(ValeurDetruire),
													 asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "Valeur &opAssign(const Valeur &in)", asFUNCTION(ValeurAffecter),
												  asCALL_GENERIC));
						const ValeurAs modele;
						r(m->RegisterObjectProperty("Valeur", "double x", static_cast<int>(Decalage(&modele, &modele.x))));
						r(m->RegisterObjectProperty("Valeur", "double y", static_cast<int>(Decalage(&modele, &modele.y))));
						// (06/12/2026, ukblob-langages-5) le genre (0 rien, 1 réel, 2 entier, 3 booléen, 4 texte, 5 entité,
						// 6 vec2), comme `genre` en C# : GetFieldBool / GetFieldVec2 disent ainsi si le champ a été lu.
						r(m->RegisterObjectProperty("Valeur", "const uint genre", static_cast<int>(Decalage(&modele, &modele.genre))));
						r(m->RegisterObjectMethod("Valeur", "double opImplConv() const", asFUNCTION(ValeurEnDouble), asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "float opImplConv() const", asFUNCTION(ValeurEnFloat), asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "int64 opImplConv() const", asFUNCTION(ValeurEnInt64), asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "int opImplConv() const", asFUNCTION(ValeurEnInt), asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "bool opImplConv() const", asFUNCTION(ValeurEnBool), asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "string opImplConv() const", asFUNCTION(ValeurEnTexte), asCALL_GENERIC));
						// (07/12/2026, ukblob-langages-7) les opérateurs entre deux valeurs (voir ValeurPlus).
						if (!MutationNommee("as_valeur_sans_operateurs")) {
							r(m->RegisterObjectMethod("Valeur", "double opAdd(const Valeur &in) const", asFUNCTION(ValeurPlus), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "double opSub(const Valeur &in) const", asFUNCTION(ValeurMoins), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "double opMul(const Valeur &in) const", asFUNCTION(ValeurFois), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "double opDiv(const Valeur &in) const", asFUNCTION(ValeurDivise), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "bool opEquals(const Valeur &in) const", asFUNCTION(ValeurEgale), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "int opCmp(const Valeur &in) const", asFUNCTION(ValeurComparer), asCALL_GENERIC));
						}
						return ok;
					}

					asIScriptEngine *mMoteur = nullptr;
					asIScriptContext *mContexte = nullptr;
					int mIdChaine = -1;
					int mIdValeur = -1;
					char mEspace[64] = {};
					NkString mPrelude;
					uint32 mProchainModule = 0u;
					NkVector<ModuleAs> mModules;
					// (06/12/2026, ukblob-langages-5) LE MODULE DU PROJET : ses fichiers (sections) et leurs sources, dans
					// l'ordre de leur premier chargement ; puis ceux qui attendent (leur compilation a échoué).
					NkVector<NkString> mSectionsProjet;
					NkVector<NkString> mSourcesProjet;
					NkVector<NkString> mSectionsAttente;
					NkVector<NkString> mSourcesAttente;
					NkVector<CaseAs> mCases;
					NkVector<uint32> mLibres;
					NkNative mNatives[kMaxNatives];
					uint32 mNbNatives = 0u;
			};

			void MessageAs(const asSMessageInfo *msg, void *machine) {
				if (msg != nullptr && machine != nullptr && msg->type == asMSGTYPE_ERROR) {
					static_cast<NkMachineAngelScript *>(machine)->NoterMessage(msg->section, msg->row, msg->col, msg->message);
				}
			}

			void NativeAs(asIScriptGeneric *g) {
				const NkNative *n = static_cast<const NkNative *>(g->GetAuxiliary());
				NkMachineAngelScript *m = static_cast<NkMachineAngelScript *>(g->GetEngine()->GetUserData());
				if (n == nullptr || m == nullptr) {
					asIScriptContext *ctx = asGetActiveContext();
					if (ctx != nullptr) {
						(void)ctx->SetException("native appelée hors de sa machine");
					}
					return;
				}
				m->Native(*n, g);
			}

		} // namespace

		NkMachineScript *NkCreerMachineAngelScript() noexcept {
			return new NkMachineAngelScript();
		}

		int64 NkAsProfondeur(NkMachineScript *machine) noexcept {
			if (machine == nullptr) {
				return -1;
			}
			const char *l = machine->Langage();
			if (l == nullptr || l[0] != 'a' || l[1] != 's' || l[2] != '\0') {
				return -1;
			}
			return static_cast<NkMachineAngelScript *>(machine)->Profondeur();
		}

	} // namespace scripting
} // namespace nkentseu
