// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkAngelScriptMachine : voir NkAngelScriptMachine.h. AngelScript reste tiers (Externals/Libs/NKAngelScript).
#include "NKScripting/AngelScript/NkAngelScriptMachine.h"
#include "NKScripting/AngelScript/NkAsContainers.h" // (06/12/2026) array<T>, s[i], substr, find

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

			void GenericMin(asIScriptGeneric *g) {
				const float a = g->GetArgFloat(0);
				const float b = g->GetArgFloat(1);
				g->SetReturnFloat(a < b ? a : b);
			}

			void GenericMax(asIScriptGeneric *g) {
				const float a = g->GetArgFloat(0);
				const float b = g->GetArgFloat(1);
				g->SetReturnFloat(a > b ? a : b);
			}

			// string = NkString (notre conteneur ; aucun std::string).
			void StringConstruct(asIScriptGeneric *g) {
				memory::NkConstruct<NkString>(static_cast<NkString *>(g->GetObject()));
			}

			void StringCopy(asIScriptGeneric *g) {
				memory::NkConstruct<NkString>(static_cast<NkString *>(g->GetObject()),
											  *static_cast<const NkString *>(g->GetArgAddress(0)));
			}

			void StringDestroy(asIScriptGeneric *g) {
				static_cast<NkString *>(g->GetObject())->~NkString();
			}

			void StringAssign(asIScriptGeneric *g) {
				NkString *s = static_cast<NkString *>(g->GetObject());
				*s = *static_cast<const NkString *>(g->GetArgAddress(0));
				g->SetReturnAddress(s);
			}

			void StringAddAssign(asIScriptGeneric *g) {
				NkString *s = static_cast<NkString *>(g->GetObject());
				*s += *static_cast<const NkString *>(g->GetArgAddress(0));
				g->SetReturnAddress(s);
			}

			void StringEquals(asIScriptGeneric *g) {
				const NkString &a = *static_cast<const NkString *>(g->GetObject());
				const NkString &b = *static_cast<const NkString *>(g->GetArgAddress(0));
				g->SetReturnByte(a == b ? 1u : 0u);
			}

			void StringConcat(asIScriptGeneric *g) {
				NkString r(*static_cast<const NkString *>(g->GetObject()));
				r += *static_cast<const NkString *>(g->GetArgAddress(0));
				g->SetReturnObject(&r);
			}

			void StringConcatInteger(asIScriptGeneric *g) {
				NkString r(*static_cast<const NkString *>(g->GetObject()));
				char buffer[24] = {};
				(void)NkSnprintf(buffer, sizeof(buffer), "%d", static_cast<int>(g->GetArgDWord(0)));
				r += buffer;
				g->SetReturnObject(&r);
			}

			void StringConcatReal(asIScriptGeneric *g) {
				NkString r(*static_cast<const NkString *>(g->GetObject()));
				char buffer[48] = {};
				(void)NkSnprintf(buffer, sizeof(buffer), "%g", static_cast<double>(g->GetArgFloat(0)));
				r += buffer;
				g->SetReturnObject(&r);
			}

			void StringLength(asIScriptGeneric *g) {
				g->SetReturnDWord(static_cast<asDWORD>(static_cast<const NkString *>(g->GetObject())->Length()));
			}

			// Les chaînes littérales du script : une NkString par constante, allouée par NKMemory.
			class NkStringFactory final : public asIStringFactory {
				public:
					const void *GetStringConstant(const char *data, asUINT length) override {
						return memory::NkGetDefaultAllocator().New<NkString>(data, static_cast<usize>(length));
					}

					int ReleaseStringConstant(const void *str) override {
						if (str == nullptr) {
							return asERROR;
						}
						memory::NkGetDefaultAllocator().Delete(
							const_cast<NkString *>(static_cast<const NkString *>(str)));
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

			NkStringFactory gStringFactory;

			// Les mots réservés d'AngelScript (repris de NkHoteAngelScript.cpp l. 942-960) : un nom refusé rend TOUTE
			// la configuration invalide (asCScriptEngine::ConfigError), donc une native ainsi nommée est sautée avant.
			bool IsAsReservedWord(const char *s) noexcept {
				static const char *const kWords[] = {
					"and",		"auto",	   "bool",		"break",  "case",	"cast",		 "catch",	 "class",	"const",
					"continue", "default", "do",		"double", "else",	"enum",		 "external", "false",	"float",
					"for",		"funcdef", "if",		"import", "in",		"inout",	 "int",		 "int8",	"int16",
					"int32",	"int64",   "interface", "is",	  "mixin",	"namespace", "not",		 "null",	"or",
					"out",		"private", "protected", "return", "switch", "true",		 "try",		 "typedef", "uint",
					"uint8",	"uint16",  "uint32",	"uint64", "void",	"while",	 "xor"};
				for (const char *word : kWords) {
					uint32 i = 0u;
					while (word[i] != '\0' && word[i] == s[i]) {
						++i;
					}
					if (word[i] == '\0' && s[i] == '\0') {
						return true;
					}
				}
				return false;
			}

			/// (02/12/2026) Contre-épreuve NK_WS_MUTATION=sc8_as_socle, lue une fois : le socle ne pose
			/// plus la fabrique des chaînes (un script qui écrit une chaîne littérale ne compile plus).
			bool MutationAsCore() noexcept {
				static int read = -1;
				if (read < 0) {
					const char *v = env::GetEnvVar("NK_WS_MUTATION");
					const char *const name = "sc8_as_socle";
					uint32 i = 0u;
					for (; v != nullptr && v[i] != '\0' && v[i] == name[i]; ++i) {
					}
					read = (v != nullptr && v[i] == '\0' && name[i] == '\0') ? 1 : 0;
				}
				return read == 1;
			}

			/// (06/12/2026) Vrai si NK_WS_MUTATION vaut `nom` (lu à chaque appel : rare, au chargement).
			bool NamedMutation(const char *name) noexcept {
				const char *v = env::GetEnvVar("NK_WS_MUTATION");
				return v != nullptr && NkStringView(v) == NkStringView(name);
			}

		} // namespace

		bool NkAsRegisterCore(asIScriptEngine *m) noexcept {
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
			r(m->RegisterGlobalFunction("float min(float, float)", asFUNCTION(GenericMin), asCALL_GENERIC));
			r(m->RegisterGlobalFunction("float max(float, float)", asFUNCTION(GenericMax), asCALL_GENERIC));
			r(m->RegisterObjectType("string", static_cast<int>(sizeof(NkString)), asOBJ_VALUE | asOBJ_APP_CLASS_CDAK));
			r(m->RegisterObjectBehaviour("string", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(StringConstruct),
										 asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("string", asBEHAVE_CONSTRUCT, "void f(const string &in)",
										 asFUNCTION(StringCopy), asCALL_GENERIC));
			r(m->RegisterObjectBehaviour("string", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(StringDestroy),
										 asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string &opAssign(const string &in)", asFUNCTION(StringAssign),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string &opAddAssign(const string &in)", asFUNCTION(StringAddAssign),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "bool opEquals(const string &in) const", asFUNCTION(StringEquals),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string opAdd(const string &in) const", asFUNCTION(StringConcat),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string opAdd(int) const", asFUNCTION(StringConcatInteger),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "string opAdd(float) const", asFUNCTION(StringConcatReal),
									  asCALL_GENERIC));
			r(m->RegisterObjectMethod("string", "uint length() const", asFUNCTION(StringLength), asCALL_GENERIC));
			if (!MutationAsCore()) {
				r(m->RegisterStringFactory("string", &gStringFactory));
			}
			// (06/12/2026) Le tableau array<T> (T[]) et les méthodes de texte, sur NkVector et NkString
			// (NkAsConteneurs ; jamais les modules d'extension d'AngelScript, qui sont en std::). Contre-épreuve :
			// NK_WS_MUTATION=as_sans_conteneurs -> les sondes SondeTableau / SondeChaineIndex / SondeChaineSub ne
			// compilent plus.
			if (ok && !NamedMutation("as_sans_conteneurs")) {
				r(NkAsRegisterContainers(m) ? 0 : -1);
			}
			return ok;
		}

		// ── La machine ───────────────────────────────────────────────────────────────────────────────────────────
		namespace {

			/// La pile d'un contexte, en octets : une récursion sans fin lève « Stack overflow » au lieu d'épuiser la
			/// mémoire (AngelScript, sans borne par défaut).
			constexpr asPWORD kMaxStack = static_cast<asPWORD>(1u) << 20u;
			constexpr uint32 kMaxParams = 8u;

			bool Equal(const char *a, const char *b) noexcept {
				if (a == nullptr || b == nullptr) {
					return false;
				}
				uint32 i = 0u;
				for (; a[i] != '\0' && a[i] == b[i]; ++i) {
				}
				return a[i] == b[i];
			}

			/// Un identifiant d'AngelScript, et pas un mot réservé.
			bool IsValidName(const char *s) noexcept {
				if (s == nullptr || s[0] == '\0' || IsAsReservedWord(s)) {
					return false;
				}
				for (uint32 i = 0u; s[i] != '\0'; ++i) {
					const char c = s[i];
					const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
					if (!letter && !(i > 0u && c >= '0' && c <= '9')) {
						return false;
					}
				}
				return true;
			}

			/// Les contre-épreuves (NK_WS_MUTATION), lues une fois : 1 = sc7_as_imbrique (un appel imbriqué n'empile
			/// plus l'état du contexte) ; 2 = sc7_as_generation (une instance libérée se relit) ; 3 = sc7_as_pile_max
			/// (la pile n'est plus bornée).
			int MutationAs() noexcept {
				static int read = -1;
				if (read < 0) {
					read = 0;
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *const names[] = {"sc7_as_imbrique", "sc7_as_generation", "sc7_as_pile_max"};
					for (int k = 0; k < 3 && m != nullptr; ++k) {
						read = Equal(m, names[k]) ? k + 1 : read;
					}
				}
				return read;
			}

			/// `Unkeny::Valeur` : ce qu'une native rend au script. Elle POSSÈDE son texte (NkValue ne le garde que le
			/// temps d'un appel ; un script, lui, garde sa valeur).
			struct NkAsValue {
					float64 x = 0.0;
					float64 y = 0.0;
					uint64 entity = 0u;
					uint32 kind = 0u;
					NkString text;
			};

			NkAsValue ToAs(const NkValue &v) noexcept {
				NkAsValue a;
				a.kind = static_cast<uint32>(v.kind);
				a.x = v.x;
				a.y = v.y;
				a.entity = v.entity;
				if (v.kind == NkValueKind::NK_ValueKind_Text && v.text != nullptr) {
					a.text = NkString(v.text);
				}
				return a;
			}

			NkValue ToNk(const NkAsValue &a) noexcept {
				NkValue v;
				v.kind = a.kind <= static_cast<uint32>(NkValueKind::NK_ValueKind_Vec2)
							 ? static_cast<NkValueKind>(static_cast<uint8>(a.kind))
							 : NkValueKind::NK_ValueKind_None;
				v.x = a.x;
				v.y = a.y;
				v.entity = a.entity;
				v.text = v.kind == NkValueKind::NK_ValueKind_Text ? a.text.CStr() : nullptr;
				return v;
			}

			/// Un entier : l'entité si c'en est une, sinon la partie entière du nombre.
			int64 IntegerOf(const NkValue &v) noexcept {
				return v.kind == NkValueKind::NK_ValueKind_Entity ? static_cast<int64>(v.entity)
																  : static_cast<int64>(v.x);
			}

			uint32 Offset(const void *base, const void *member) noexcept {
				return static_cast<uint32>(static_cast<const uint8 *>(member) - static_cast<const uint8 *>(base));
			}

			const NkAsValue &Self(asIScriptGeneric *g) noexcept {
				return *static_cast<const NkAsValue *>(g->GetObject());
			}

			void ValueConstruct(asIScriptGeneric *g) {
				memory::NkConstruct<NkAsValue>(static_cast<NkAsValue *>(g->GetObject()));
			}

			void ValueCopy(asIScriptGeneric *g) {
				memory::NkConstruct<NkAsValue>(static_cast<NkAsValue *>(g->GetObject()),
											   *static_cast<const NkAsValue *>(g->GetArgAddress(0)));
			}

			void ValueDestroy(asIScriptGeneric *g) {
				static_cast<NkAsValue *>(g->GetObject())->~NkAsValue();
			}

			void ValueAssign(asIScriptGeneric *g) {
				NkAsValue *v = static_cast<NkAsValue *>(g->GetObject());
				*v = *static_cast<const NkAsValue *>(g->GetArgAddress(0));
				g->SetReturnAddress(v);
			}

			void ValueToDouble(asIScriptGeneric *g) {
				g->SetReturnDouble(Self(g).x);
			}

			void ValueToFloat(asIScriptGeneric *g) {
				g->SetReturnFloat(static_cast<float>(Self(g).x));
			}

			void ValueToInt64(asIScriptGeneric *g) {
				g->SetReturnQWord(static_cast<asQWORD>(IntegerOf(ToNk(Self(g)))));
			}

			void ValueToInt(asIScriptGeneric *g) {
				g->SetReturnDWord(static_cast<asDWORD>(static_cast<int32>(IntegerOf(ToNk(Self(g))))));
			}

			void ValueToBool(asIScriptGeneric *g) {
				g->SetReturnByte(ToNk(Self(g)).IsTrue() ? 1u : 0u);
			}

			void ValueToText(asIScriptGeneric *g) {
				const NkValue v = ToNk(Self(g));
				NkString t;
				char b[48] = {};
				switch (v.kind) {
					case NkValueKind::NK_ValueKind_Text:
						t = NkString(v.text != nullptr ? v.text : "");
						break;
					case NkValueKind::NK_ValueKind_Real:
						(void)NkSnprintf(b, sizeof(b), "%g", v.x);
						t = NkString(b);
						break;
					case NkValueKind::NK_ValueKind_Integer:
					case NkValueKind::NK_ValueKind_Entity:
						(void)NkSnprintf(b, sizeof(b), "%lld", static_cast<long long>(IntegerOf(v)));
						t = NkString(b);
						break;
					case NkValueKind::NK_ValueKind_Boolean:
						t = NkString(v.x != 0.0 ? "true" : "false");
						break;
					default:
						break;
				}
				g->SetReturnObject(&t);
			}

			/// (07/12/2026) LES OPÉRATEURS ENTRE DEUX VALEURS. AngelScript refuse tout opérateur binaire
			/// entre deux objets qui ne le surchargent pas, même quand chacun se convertit en nombre (as_compiler.cpp :
			/// « No matching operator that takes the types 'Unkeny::Valeur' and 'Unkeny::Valeur' ») : « GetX(a) -
			/// GetX(b) » ou « FindByName("A") == FindByName("B") » ne compilaient pas, alors que C#, Lua et Python les
			/// acceptent. Les nombres se calculent en double (comme opImplConv double) ; l'égalité compare deux entités
			/// par leur identifiant, deux textes par leur contenu, le reste par x et y. && et || ne se surchargent pas
			/// en AngelScript : voir l'indice de LogMessage. Contre-épreuve : NK_WS_MUTATION=as_valeur_sans_operateurs.
			const NkAsValue &Other(asIScriptGeneric *g) noexcept {
				return *static_cast<const NkAsValue *>(g->GetArgAddress(0));
			}

			void ValuePlus(asIScriptGeneric *g) {
				g->SetReturnDouble(Self(g).x + Other(g).x);
			}

			void ValueMinus(asIScriptGeneric *g) {
				g->SetReturnDouble(Self(g).x - Other(g).x);
			}

			void ValueTimes(asIScriptGeneric *g) {
				g->SetReturnDouble(Self(g).x * Other(g).x);
			}

			void ValueDivide(asIScriptGeneric *g) {
				g->SetReturnDouble(Self(g).x / Other(g).x);
			}

			void ValueEquals(asIScriptGeneric *g) {
				const NkAsValue &a = Self(g);
				const NkAsValue &b = Other(g);
				const uint32 entity = static_cast<uint32>(NkValueKind::NK_ValueKind_Entity);
				const uint32 text = static_cast<uint32>(NkValueKind::NK_ValueKind_Text);
				bool equal = false;
				if (a.kind == entity || b.kind == entity) {
					equal = a.kind == b.kind && a.entity == b.entity;
				} else if (a.kind == text || b.kind == text) {
					equal = a.kind == b.kind && a.text == b.text;
				} else {
					equal = a.x == b.x && a.y == b.y;
				}
				g->SetReturnByte(equal ? 1u : 0u);
			}

			void ValueCompare(asIScriptGeneric *g) {
				const float64 a = Self(g).x, b = Other(g).x;
				const int32 c = a < b ? -1 : (a > b ? 1 : 0);
				g->SetReturnDWord(static_cast<asDWORD>(c));
			}

			class NkAngelScriptMachine;
			void MessageAs(const asSMessageInfo *msg, void *machine);
			void NativeAs(asIScriptGeneric *g);

			class NkAngelScriptMachine final : public NkScriptMachine {
				public:
					NkAngelScriptMachine() noexcept {
						mEngine = asCreateScriptEngine();
						if (mEngine == nullptr) {
							SetError("asCreateScriptEngine a échoué");
							return;
						}
						mEngine->SetUserData(this);
						(void)mEngine->SetMessageCallback(asFUNCTION(MessageAs), this, asCALL_CDECL);
						if (MutationAs() != 3) {
							(void)mEngine->SetEngineProperty(asEP_MAX_STACK_SIZE, kMaxStack);
						}
						if (!NkAsRegisterCore(mEngine)) {
							SetError("le socle AngelScript (string, min, max) est refusé");
							mEngine->ShutDownAndRelease();
							mEngine = nullptr;
							return;
						}
						mStringTypeId = mEngine->GetTypeIdByDecl("string");
						mContext = mEngine->CreateContext();
						if (mContext == nullptr) {
							SetError("CreateContext a échoué");
						}
					}

					~NkAngelScriptMachine() noexcept override {
						for (usize k = 0u; k < mSlots.Size(); ++k) {
							asIScriptObject *o = mSlots[k].object;
							mSlots[k].object = nullptr;
							if (o != nullptr) {
								o->Release();
							}
						}
						if (mContext != nullptr) {
							mContext->Release();
							mContext = nullptr;
						}
						if (mEngine != nullptr) {
							mEngine->ShutDownAndRelease();
							mEngine = nullptr;
						}
					}

					const char *Language() const noexcept override {
						return "as";
					}

					bool IsReady() const noexcept override {
						return mEngine != nullptr && mContext != nullptr;
					}

					bool SetNatives(const char *module, const char *declare, const NkNative *natives,
									uint32 count) noexcept override {
						if (!IsReady() || !IsValidName(module)) {
							SetError("machine AngelScript absente, ou nom de module invalide");
							return false;
						}
						if (!AcceptNatives(module, natives, count, mNativeCount)) {
							return false; // (07/12/2026) le plafond, nomme (LastError)
						}
						mError[0] = '\0';
						bool ok = mEngine->SetDefaultNamespace(module) >= 0;
						if (ok && mValueTypeId < 0) {
							ok = RegisterValue();
							(void)NkSnprintf(mSpace, sizeof(mSpace), "%s", module);
							char decl[96] = {};
							(void)NkSnprintf(decl, sizeof(decl), "%s::Valeur", module);
							mValueTypeId = ok ? mEngine->GetTypeIdByDecl(decl) : -1;
							ok = ok && mValueTypeId >= 0;
						}
						for (uint32 i = 0u; ok && i < count && mNativeCount < kMaxNatives; ++i) {
							if (natives[i].function == nullptr || !IsValidName(natives[i].name)) {
								continue; // un nom refusé par AngelScript invaliderait toute la configuration
							}
							mNatives[mNativeCount] = natives[i];
							char decl[192] = {};
							(void)NkSnprintf(decl, sizeof(decl), "%s::Valeur %s(const ?&in ...)", mSpace,
											 natives[i].name);
							if (mEngine->RegisterGlobalFunction(decl, asFUNCTION(NativeAs), asCALL_GENERIC,
																&mNatives[mNativeCount]) >= 0) {
								++mNativeCount;
							}
						}
						(void)mEngine->SetDefaultNamespace("");
						if (ok && IsValidName(declare)) {
							mPrelude = NkString::Format("namespace %s { shared interface %s {} }\n", module, declare);
						}
						return ok;
					}

					bool Load(const char *nameSection, const char *source) noexcept override {
						mError[0] = '\0';
						if (!IsReady() || source == nullptr) {
							SetError("machine AngelScript absente ou source nulle");
							return false;
						}
						const char *section = nameSection != nullptr ? nameSection : "script";
						// (06/12/2026 ; décision : « tous les .as d'un projet se
						// compilent en UN SEUL module par projet, donc l'état est partagé entre fichiers, comme le C#
						// d'un projet »). Avant, chaque fichier était SON module (LoadFromFile, gardé tel quel) : une
						// globale d'UKOutils.as n'était pas vue de Niveau.as, et un héritier en tenait une COPIE.
						// Contre-épreuve : NK_WS_MUTATION=as_module_par_fichier -> le chemin d'avant (les options, la
						// file des clics et le niveau en cours d'UKBlob ne se partagent plus : le parcours des clics
						// échoue).
						if (NamedMutation("as_module_par_fichier")) {
							return LoadFromFile(section, source);
						}
						return LoadIntoProject(section, source);
					}

					/// Le fichier `section` rejoint LE MODULE DU PROJET (la machine sert un projet ;
					/// les fichiers d'un autre projet y entreraient aussi). Tout le projet se recompile : une classe
					/// d'AngelScript ne voit que son module. Un fichier déjà compilé tel quel n'est pas recompilé. Un
					/// échec laisse servir le module d'avant ; le fichier ATTEND alors (il utilise peut-être un fichier
					/// qui vient après : l'hôte le relance quand un autre se charge) et la première erreur est rendue.
					/// Limite : un fichier retiré du projet reste dans le module jusqu'au prochain démarrage.
					bool LoadIntoProject(const char *section, const char *source) noexcept {
						const NkString nameS(section);
						const NkString text(source);
						const usize already = Index(mProjectSections, nameS);
						if (already < mProjectSections.Size() && mProjectSources[already] == text &&
							!mModules.Empty()) {
							(void)Remove(mPendingSections, mPendingSources, nameS);
							return true;
						}
						NkVector<NkString> sections = mProjectSections;
						NkVector<NkString> sources = mProjectSources;
						Set(sections, sources, nameS, text);
						// 1. le projet, ce fichier et ceux qui attendent : un fichier qui attendait celui-ci compile
						// avec lui
						if (!mPendingSections.Empty()) {
							NkVector<NkString> s1 = sections;
							NkVector<NkString> t1 = sources;
							for (usize k = 0u; k < mPendingSections.Size(); ++k) {
								if (mPendingSections[k] != nameS) {
									Set(s1, t1, mPendingSections[k], mPendingSources[k]);
								}
							}
							if (Construct(s1, t1, section)) {
								mPendingSections.Clear();
								mPendingSources.Clear();
								return true;
							}
						}
						// 2. le projet et ce fichier
						if (Construct(sections, sources, section)) {
							(void)Remove(mPendingSections, mPendingSources, nameS);
							return true;
						}
						Set(mPendingSections, mPendingSources, nameS, text);
						return false;
					}

					/// Compile `sections` en UN module neuf. Réussi : il remplace le module du projet (les instances
					/// vivantes gardent le code de leur module, comme après un rechargement). Raté : le module d'avant
					/// reste, mError dit la première erreur.
					bool Construct(const NkVector<NkString> &sections, const NkVector<NkString> &sources,
								   const char *section) noexcept {
						mError[0] = '\0';
						char name[32] = {};
						(void)NkSnprintf(name, sizeof(name), "nkas_%u", static_cast<unsigned int>(mNextModule++));
						asIScriptModule *mod = mEngine->GetModule(name, asGM_ALWAYS_CREATE);
						if (mod == nullptr) {
							SetError("GetModule a échoué");
							return false;
						}
						bool added = mPrelude.Empty() || mod->AddScriptSection("nk_prelude", mPrelude.CStr()) >= 0;
						for (usize k = 0u; added && k < sections.Size(); ++k) {
							added = mod->AddScriptSection(sections[k].CStr(), sources[k].CStr()) >= 0;
						}
						const int r = added ? mod->Build() : asERROR;
						if (r < 0) {
							if (mError[0] == '\0') {
								(void)NkSnprintf(mError, kErrorSize,
												 "%s : la compilation AngelScript a échoué (code %d)", section, r);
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
						mProjectSections = sections;
						mProjectSources = sources;
						return true;
					}

					static usize Index(const NkVector<NkString> &names, const NkString &name) noexcept {
						for (usize k = 0u; k < names.Size(); ++k) {
							if (names[k] == name) {
								return k;
							}
						}
						return names.Size();
					}

					/// Remplace la source de `nom` (même rang), ou l'ajoute à la fin.
					static void Set(NkVector<NkString> &names, NkVector<NkString> &texts, const NkString &name,
									const NkString &text) noexcept {
						const usize k = Index(names, name);
						if (k < names.Size()) {
							texts[k] = text;
							return;
						}
						names.PushBack(name);
						texts.PushBack(text);
					}

					static bool Remove(NkVector<NkString> &names, NkVector<NkString> &texts,
									   const NkString &name) noexcept {
						const usize k = Index(names, name);
						if (k >= names.Size()) {
							return false;
						}
						names.Erase(names.Begin() + k);
						texts.Erase(texts.Begin() + k);
						return true;
					}

					/// Le chemin d'avant le 06/12/2026 (un module par fichier, l'héritier recevant les sections de sa
					/// base), gardé pour la contre-épreuve as_module_par_fichier.
					bool LoadFromFile(const char *section, const char *source) noexcept {
						char name[32] = {};
						(void)NkSnprintf(name, sizeof(name), "nkas_%u", static_cast<unsigned int>(mNextModule++));
						// (02/12/2026) L'HÉRITAGE ENTRE FICHIERS : « class Niveau : NiveauBase » dont la
						// base vit dans un AUTRE module (son fichier). Le module de l'héritier reçoit d'abord les
						// sections du module de la base (la base, et ses propres parentes), puis la sienne. La base
						// doit être chargée avant (l'hôte s'en charge : NkTextScripts). Contre-épreuve :
						// NK_WS_MUTATION=sc11_as_sans_parent (le module de l'héritier seul) -> la compilation échoue («
						// G06_NiveauBase » inconnue), (her1) et le G06 AngelScript ROUGES.
						char className[64];
						char parent[64];
						NkSectionClassName(section, className, sizeof(className));
						const ModuleAs *mp = nullptr;
						if (!MutationWithoutParent() &&
							NkClassParent(source, className, "as", parent, sizeof(parent))) {
							mp = ClassModule(parent);
						}
						asIScriptModule *mod = mEngine->GetModule(name, asGM_ALWAYS_CREATE);
						if (mod == nullptr) {
							SetError("GetModule a échoué");
							return false;
						}
						bool added = mPrelude.Empty() || mod->AddScriptSection("nk_prelude", mPrelude.CStr()) >= 0;
						for (usize k = 0u; added && mp != nullptr && k < mp->sections.Size(); ++k) {
							added = mod->AddScriptSection(mp->sections[k].CStr(), mp->sources[k].CStr()) >= 0;
						}
						added = added && mod->AddScriptSection(section, source) >= 0;
						const int r = added ? mod->Build() : asERROR;
						if (r < 0) {
							if (mError[0] == '\0') {
								(void)NkSnprintf(mError, kErrorSize,
												 "%s : la compilation AngelScript a échoué (code %d)", section, r);
							}
							mod->Discard();
							return false;
						}
						// les sections héritées, copiées tant que `mp` est sûr
						NkVector<NkString> inherited;
						NkVector<NkString> sourcesInherited;
						if (mp != nullptr) {
							inherited = mp->sections;
							sourcesInherited = mp->sources;
						}
						// Le module précédent de la même section est remplacé (retiré du moteur) : ses instances
						// vivantes gardent leur code ; les nouvelles prennent celui-ci. Les autres modules gardent leur
						// rang.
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
						// les sections héritées (copiées AVANT le retrait d'un module de même section :
						// mp peut pointer dans mModules), puis la sienne
						if (mp != nullptr) {
							m.sections = inherited;
							m.sources = sourcesInherited;
						}
						m.sections.PushBack(NkString(section));
						m.sources.PushBack(NkString(source));
						mModules.PushBack(m);
						return true;
					}

					static bool MutationWithoutParent() noexcept {
						static int read = -1;
						if (read < 0) {
							const char *m = env::GetEnvVar("NK_WS_MUTATION");
							read = (m != nullptr && NkStringView(m) == NkStringView("sc11_as_sans_parent")) ? 1 : 0;
						}
						return read == 1;
					}

					bool HasClass(const char *className) const noexcept override {
						return IsReady() && className != nullptr && TypeOf(className) != nullptr;
					}

					/// (02/12/2026) La ligne de la fonction AngelScript qui appelle la native en cours.
					int32 CurrentLine() const noexcept override {
						asIScriptContext *ctx = asGetActiveContext();
						if (ctx == nullptr) {
							return 0;
						}
						const int line = ctx->GetLineNumber(0);
						return line > 0 ? static_cast<int32>(line) : 0;
					}

					void *Create(const char *className) noexcept override {
						asITypeInfo *t = (IsReady() && className != nullptr) ? TypeOf(className) : nullptr;
						if (t == nullptr) {
							SetError("classe AngelScript inconnue (class Nom : Unkeny::Script la déclare)");
							return nullptr;
						}
						asIScriptFunction *factory = nullptr;
						for (asUINT i = 0u; i < t->GetFactoryCount() && factory == nullptr; ++i) {
							asIScriptFunction *f = t->GetFactoryByIndex(i);
							factory = (f != nullptr && f->GetParamCount() == 0u) ? f : nullptr;
						}
						if (factory == nullptr) {
							SetError("classe AngelScript sans constructeur sans paramètre");
							return nullptr;
						}
						bool nested = false;
						if (!Open(factory, nested)) {
							return nullptr;
						}
						const int r = mContext->Execute();
						asIScriptObject *o = nullptr;
						if (r == asEXECUTION_FINISHED) {
							o = *static_cast<asIScriptObject **>(mContext->GetAddressOfReturnValue());
							if (o != nullptr) {
								o->AddRef();
							}
						} else {
							LogExecution(r, factory);
						}
						Close(nested);
						if (o == nullptr) {
							return nullptr;
						}
						// Une CASE à génération (l'objet est rangé APRÈS l'exécution : un constructeur qui crée
						// d'autres instances a pu agrandir le tableau).
						uint32 k = 0u;
						if (!mFree.Empty()) {
							k = mFree.Back();
							mFree.PopBack();
						} else {
							k = static_cast<uint32>(mSlots.Size());
							mSlots.PushBack(AsSlot());
						}
						mSlots[k].object = o;
						mSlots[k].generation = mSlots[k].generation + 1u;
						const uint64 mask = (static_cast<uint64>(1u) << kSlotBits) - 1u;
						const uint64 key = ((static_cast<uint64>(mSlots[k].generation) & mask) << kSlotBits) |
										   static_cast<uint64>(k + 1u);
						return reinterpret_cast<void *>(static_cast<uintptr>(key));
					}

					void Release(void *instance) noexcept override {
						AsSlot *c = Slot(instance);
						if (c == nullptr) {
							return;
						}
						asIScriptObject *o = c->object;
						c->object = nullptr;
						mFree.PushBack(static_cast<uint32>(c - &mSlots[0]));
						o->Release(); // en dernier : un destructeur de script peut créer des instances (le tableau
									  // bouge)
					}

					NkCallResult Call(void *instance, const char *method, const NkValue *args,
									  uint32 count) noexcept override {
						return CallInternal(instance, method, args, count, nullptr);
					}

					/// (10/12/2026) La valeur rendue : lue par GetAddressOfReturnValue AVANT Fermer (qui rend
					/// le contexte), selon le type de retour de la méthode (void : NK_ValueKind_None).
					NkCallResult CallWithValue(void *instance, const char *method, const NkValue *args, uint32 count,
											   NkValue &output) noexcept override {
						output = NkValue();
						return CallInternal(instance, method, args, count, &output);
					}

					/// Le corps de Call (inchangé), et `output` : nul, rien n'est lu (comme avant).
					NkCallResult CallInternal(void *instance, const char *method, const NkValue *args, uint32 count,
											  NkValue *output) noexcept {
						AsSlot *c = IsReady() ? Slot(instance) : nullptr;
						if (c == nullptr || method == nullptr) {
							return NkCallResult::NK_CallResult_Missing;
						}
						asIScriptObject *o = c->object;
						asIScriptFunction *f = Method(o->GetObjectType(), method);
						if (f == nullptr) {
							return NkCallResult::NK_CallResult_Missing;
						}
						const asUINT np = f->GetParamCount();
						if (np > kMaxParams) {
							(void)NkSnprintf(mError, kErrorSize, "%s : plus de %u paramètres", method,
											 static_cast<unsigned int>(kMaxParams));
							return NkCallResult::NK_CallResult_Error;
						}
						bool nested = false;
						if (!Open(f, nested)) {
							return NkCallResult::NK_CallResult_Error;
						}
						o->AddRef(); // vivant pendant l'appel, même si le script se fait libérer
						NkString strings[kMaxParams];
						NkAsValue values[kMaxParams];
						uint64 prims[kMaxParams] = {};
						bool ok = mContext->SetObject(o) >= 0;
						asUINT wrong = 0u;
						for (asUINT i = 0u; i < np && ok; ++i) {
							ok = SetArg(f, i, i < count && args != nullptr ? args[i] : NkValue(), strings[i], values[i],
										prims[i]);
							wrong = ok ? wrong : i;
						}
						NkCallResult result = NkCallResult::NK_CallResult_Done;
						if (!ok) {
							(void)NkSnprintf(mError, kErrorSize,
											 "%s : le paramètre %u n'est pas d'un type pris en charge (bool, entiers, "
											 "réels, string, Valeur)",
											 method, static_cast<unsigned int>(wrong));
							result = NkCallResult::NK_CallResult_Error;
						} else {
							const int r = mContext->Execute();
							if (r != asEXECUTION_FINISHED) {
								LogExecution(r, f);
								result = NkCallResult::NK_CallResult_Error;
							} else if (output != nullptr) {
								// Une référence rendue : l'adresse lue est celle du pointeur vers la valeur.
								asDWORD flags = 0u;
								const int tid = f->GetReturnTypeId(&flags);
								void *p = tid != asTYPEID_VOID ? mContext->GetAddressOfReturnValue() : nullptr;
								if (p != nullptr && (flags & asTM_INOUTREF) != 0u) {
									p = *static_cast<void **>(p);
								}
								if (p != nullptr && (tid & asTYPEID_OBJHANDLE) == 0) {
									*output = KeepReturnedValue(Read(tid, p));
								}
							}
						}
						Close(nested);
						o->Release();
						return result;
					}

					/// Une native appelée par le script (NativeAs).
					void Native(const NkNative &f, asIScriptGeneric *g) noexcept {
						static constexpr uint32 kMaxArgs = 16u;
						NkValue vals[kMaxArgs];
						const int argc = g->GetArgCount();
						const uint32 count =
							argc < 0 ? 0u
									 : (static_cast<uint32>(argc) < kMaxArgs ? static_cast<uint32>(argc) : kMaxArgs);
						for (uint32 i = 0u; i < count; ++i) {
							vals[i] = Read(g->GetArgTypeId(i), g->GetArgAddress(i));
						}
						NkValue r;
						if (!f.function(f.data, vals, count, r)) {
							// Pas de valeur rendue : sur une exception, AngelScript ne détruit pas la valeur de retour.
							char t[kErrorSize] = {};
							(void)NkSnprintf(t, sizeof(t), "%s : %s", f.name, r.text != nullptr ? r.text : "refus");
							asIScriptContext *ctx = asGetActiveContext();
							if (ctx != nullptr) {
								(void)ctx->SetException(t);
							}
							return;
						}
						NkAsValue v = ToAs(r);
						(void)g->SetReturnObject(&v);
					}

					/// La première erreur d'une compilation (la plus utile), avec son fichier et sa ligne.
					void LogMessage(const char *section, int line, int column, const char *message) noexcept {
						if (mError[0] == '\0') {
							// (07/12/2026) L'INDICE : « a && b » entre deux résultats de natives (deux
							// Unkeny::Valeur) ne compile pas, et le message d'AngelScript ne dit pas quoi écrire. && ||
							// ^^ ne se surchargent pas : on dit la forme qui marche. Contre-épreuve :
							// NK_WS_MUTATION=as_sans_indice.
							const NkString m(message != nullptr ? message : "");
							const bool twoValues = m.Contains("No matching operator") &&
												   m.Contains("::Valeur' and '") && m.Contains("::Valeur' found") &&
												   !NamedMutation("as_sans_indice");
							(void)NkSnprintf(
								mError, kErrorSize, "%s (%d, %d) : %s%s", section != nullptr ? section : "?", line,
								column, m.CStr(),
								twoValues
									? " (deux valeurs rendues par des natives : seuls + - * / == != < > <= >= les lient"
									  " en AngelScript ; écris bool(a) && bool(b), ou range-les d'abord dans des "
									  "variables typées)"
									: "");
						}
					}

					int64 Depth() const noexcept {
						if (!IsReady()) {
							return -1;
						}
						asUINT n = 0u;
						(void)mContext->IsNested(&n);
						return static_cast<int64>(n) + (mContext->GetState() == asEXECUTION_ACTIVE ? 1 : 0);
					}

				private:
					struct AsSlot {
							asIScriptObject *object = nullptr;
							uint32 generation = 0u;
					};

					struct ModuleAs {
							asIScriptModule *module = nullptr;
							NkString section;
							// (02/12/2026) L'HÉRITAGE : les sections du module, la sienne EN DERNIER
							// (avant elle, celles de sa classe parente, et de la parente de celle-ci...). Un héritier
							// les reprend toutes : une classe d'AngelScript ne voit que les classes de son propre
							// module.
							NkVector<NkString> sections;
							NkVector<NkString> sources;
					};

					/// La clé d'une instance : (génération << kSlotBits) | (case + 1). Sur 32 bits, 16 bits chacun.
					static constexpr uint32 kSlotBits = sizeof(uintptr) >= 8u ? 32u : 16u;

					/// La case vivante d'une instance ; nul : nulle, inconnue, ou libérée (génération dépassée).
					AsSlot *Slot(void *instance) noexcept {
						const uint64 key = static_cast<uint64>(reinterpret_cast<uintptr>(instance));
						const uint64 mask = (static_cast<uint64>(1u) << kSlotBits) - 1u;
						const uint64 k = key & mask;
						const uint64 g = (key >> kSlotBits) & mask;
						if (k == 0u || k > static_cast<uint64>(mSlots.Size())) {
							return nullptr;
						}
						AsSlot &c = mSlots[static_cast<usize>(k - 1u)];
						const bool sameGeneration = (static_cast<uint64>(c.generation) & mask) == g;
						return (c.object != nullptr && (sameGeneration || MutationAs() == 2)) ? &c : nullptr;
					}

					/// La classe `classe` du module le plus récent qui la déclare (classe de script, avec une
					/// fabrique).
					asITypeInfo *TypeOf(const char *className) const noexcept {
						for (usize i = mModules.Size(); i > 0u; --i) {
							asIScriptModule *mod = mModules[i - 1u].module;
							asITypeInfo *t = mod != nullptr ? mod->GetTypeInfoByName(className) : nullptr;
							if (t != nullptr && (t->GetFlags() & asOBJ_SCRIPT_OBJECT) != 0u &&
								t->GetFactoryCount() > 0u) {
								return t;
							}
						}
						return nullptr;
					}

					/// Le module dont la PROPRE section déclare la classe `classe` (le fichier de la
					/// base : « Contenu/Scripts/G06_NiveauBase.as » pour « G06_NiveauBase »), le plus récent ; sinon un
					/// module qui la déclare (une copie chez un héritier, ou un fichier qui en déclare plusieurs).
					const ModuleAs *ClassModule(const char *className) const noexcept {
						const ModuleAs *fallback = nullptr;
						for (usize i = mModules.Size(); i > 0u; --i) {
							const ModuleAs &m = mModules[i - 1u];
							asITypeInfo *t = m.module != nullptr ? m.module->GetTypeInfoByName(className) : nullptr;
							if (t == nullptr || (t->GetFlags() & asOBJ_SCRIPT_OBJECT) == 0u) {
								continue;
							}
							char own[64];
							NkSectionClassName(m.section.CStr(), own, sizeof(own));
							if (NkStringView(own) == NkStringView(className)) {
								return &m;
							}
							fallback = fallback != nullptr ? fallback : &m;
						}
						return fallback;
					}

					/// La première méthode de ce nom (virtuelle : le contexte trouve la vraie par l'objet).
					static asIScriptFunction *Method(asITypeInfo *t, const char *name) noexcept {
						for (asUINT i = 0u; t != nullptr && i < t->GetMethodCount(); ++i) {
							asIScriptFunction *f = t->GetMethodByIndex(i, true);
							if (f != nullptr && Equal(f->GetName(), name)) {
								return f;
							}
						}
						return nullptr;
					}

					/// Prépare `f` dans le contexte ; s'il exécute déjà (une native qui rappelle la machine :
					/// réentrance), son état est empilé (PushState) et sera rendu par Fermer.
					bool Open(asIScriptFunction *f, bool &nested) noexcept {
						nested = mContext->GetState() == asEXECUTION_ACTIVE;
						const bool push = nested && MutationAs() != 1;
						if (push && mContext->PushState() < 0) {
							SetError("appel imbriqué refusé (PushState : trop d'appels imbriqués)");
							return false;
						}
						if (mContext->Prepare(f) < 0) {
							SetError("Prepare a échoué (le contexte AngelScript est occupé)");
							if (push) {
								(void)mContext->PopState();
							}
							return false;
						}
						return true;
					}

					void Close(bool nested) noexcept {
						if (nested) {
							(void)mContext->PopState();
						} else {
							(void)mContext->Unprepare();
						}
					}

					void LogExecution(int r, asIScriptFunction *f) noexcept {
						char decl[160] = {};
						(void)NkSnprintf(decl, sizeof(decl), "%s",
										 f != nullptr ? f->GetDeclaration(true, true, false) : "?");
						if (r == asEXECUTION_EXCEPTION) {
							const char *section = nullptr;
							int column = 0;
							const int line = mContext->GetExceptionLineNumber(&column, &section);
							const char *text = mContext->GetExceptionString();
							(void)NkSnprintf(mError, kErrorSize, "%s (%d, %d) : %s (dans %s)",
											 section != nullptr ? section : "?", line, column,
											 text != nullptr ? text : "exception", decl);
						} else {
							(void)NkSnprintf(mError, kErrorSize, "l'appel de %s a échoué (état %d)", decl, r);
						}
					}

					/// Une valeur du moteur, lue de ce que le script passe à une native (`const ?&in`).
					NkValue Read(int tid, const void *p) const noexcept {
						if (p == nullptr) {
							return NkValue();
						}
						switch (tid) {
							case asTYPEID_BOOL:
								return NkValue::Boolean(*static_cast<const uint8 *>(p) != 0u);
							case asTYPEID_INT8:
								return NkValue::Integer(*static_cast<const int8 *>(p));
							case asTYPEID_INT16:
								return NkValue::Integer(*static_cast<const int16 *>(p));
							case asTYPEID_INT32:
								return NkValue::Integer(*static_cast<const int32 *>(p));
							case asTYPEID_INT64:
								return NkValue::Integer(*static_cast<const int64 *>(p));
							case asTYPEID_UINT8:
								return NkValue::Integer(*static_cast<const uint8 *>(p));
							case asTYPEID_UINT16:
								return NkValue::Integer(*static_cast<const uint16 *>(p));
							case asTYPEID_UINT32:
								return NkValue::Integer(*static_cast<const uint32 *>(p));
							case asTYPEID_UINT64:
								return NkValue::Integer(static_cast<int64>(*static_cast<const uint64 *>(p)));
							case asTYPEID_FLOAT:
								return NkValue::Real(static_cast<float64>(*static_cast<const float32 *>(p)));
							case asTYPEID_DOUBLE:
								return NkValue::Real(*static_cast<const float64 *>(p));
							default:
								break;
						}
						if (tid == mStringTypeId) {
							return NkValue::Text(static_cast<const NkString *>(p)->CStr());
						}
						if (tid == mValueTypeId) {
							return ToNk(*static_cast<const NkAsValue *>(p));
						}
						return NkValue(); // handles, objets de script, énumérations : rien
					}

					/// Le paramètre `i` de `f`, converti à son type (par valeur ou par référence).
					bool SetArg(asIScriptFunction *f, asUINT i, const NkValue &v, NkString &string, NkAsValue &value,
								uint64 &prim) noexcept {
						int tid = 0;
						asDWORD flags = 0u;
						if (f->GetParam(i, &tid, &flags) < 0) {
							return false;
						}
						const bool ref = (flags & asTM_INOUTREF) != 0u;
						const int64 n = IntegerOf(v);
						switch (tid) {
							case asTYPEID_BOOL:
								return Primitive<uint8>(i, static_cast<uint8>(v.IsTrue() ? 1u : 0u), ref, prim);
							case asTYPEID_INT8:
								return Primitive<int8>(i, static_cast<int8>(n), ref, prim);
							case asTYPEID_UINT8:
								return Primitive<uint8>(i, static_cast<uint8>(n), ref, prim);
							case asTYPEID_INT16:
								return Primitive<int16>(i, static_cast<int16>(n), ref, prim);
							case asTYPEID_UINT16:
								return Primitive<uint16>(i, static_cast<uint16>(n), ref, prim);
							case asTYPEID_INT32:
								return Primitive<int32>(i, static_cast<int32>(n), ref, prim);
							case asTYPEID_UINT32:
								return Primitive<uint32>(i, static_cast<uint32>(n), ref, prim);
							case asTYPEID_INT64:
								return Primitive<int64>(i, n, ref, prim);
							case asTYPEID_UINT64:
								return Primitive<uint64>(i, static_cast<uint64>(n), ref, prim);
							case asTYPEID_FLOAT:
								return Primitive<float32>(i, static_cast<float32>(v.x), ref, prim);
							case asTYPEID_DOUBLE:
								return Primitive<float64>(i, v.x, ref, prim);
							default:
								break;
						}
						if (tid == mStringTypeId) {
							string =
								NkString(v.kind == NkValueKind::NK_ValueKind_Text && v.text != nullptr ? v.text : "");
							return (ref ? mContext->SetArgAddress(i, &string) : mContext->SetArgObject(i, &string)) >=
								   0;
						}
						if (tid == mValueTypeId) {
							value = ToAs(v);
							return (ref ? mContext->SetArgAddress(i, &value) : mContext->SetArgObject(i, &value)) >= 0;
						}
						if ((tid & asTYPEID_OBJHANDLE) != 0) {
							return mContext->SetArgObject(i, nullptr) >= 0; // un handle : nul
						}
						return false;
					}

					/// Un paramètre primitif : par valeur selon sa taille, ou par référence (rangé dans `prim`, octet
					/// par octet : le bon boutisme sur toute machine).
					template <typename T> bool Primitive(asUINT i, T value, bool ref, uint64 &prim) noexcept {
						if (ref) {
							prim = 0u;
							(void)memory::NkMemCopy(&prim, &value, sizeof(T));
							return mContext->SetArgAddress(i, &prim) >= 0;
						}
						uint64 bits = 0u;
						(void)memory::NkMemCopy(&bits, &value, sizeof(T));
						switch (sizeof(T)) {
							case 1u:
								return mContext->SetArgByte(i, static_cast<asBYTE>(bits & 0xFFu)) >= 0;
							case 2u:
								return mContext->SetArgWord(i, static_cast<asWORD>(bits & 0xFFFFu)) >= 0;
							case 4u:
								return mContext->SetArgDWord(i, static_cast<asDWORD>(bits & 0xFFFFFFFFu)) >= 0;
							default:
								return mContext->SetArgQWord(i, static_cast<asQWORD>(bits)) >= 0;
						}
					}

					bool RegisterValue() noexcept {
						bool ok = true;
						const auto r = [&ok](int code) {
							if (code < 0) {
								ok = false;
							}
						};
						asIScriptEngine *m = mEngine;
						r(m->RegisterObjectType("Valeur", static_cast<int>(sizeof(NkAsValue)),
												asOBJ_VALUE | asOBJ_APP_CLASS_CDAK));
						r(m->RegisterObjectBehaviour("Valeur", asBEHAVE_CONSTRUCT, "void f()",
													 asFUNCTION(ValueConstruct), asCALL_GENERIC));
						r(m->RegisterObjectBehaviour("Valeur", asBEHAVE_CONSTRUCT, "void f(const Valeur &in)",
													 asFUNCTION(ValueCopy), asCALL_GENERIC));
						r(m->RegisterObjectBehaviour("Valeur", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(ValueDestroy),
													 asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "Valeur &opAssign(const Valeur &in)",
												  asFUNCTION(ValueAssign), asCALL_GENERIC));
						const NkAsValue model;
						r(m->RegisterObjectProperty("Valeur", "double x", static_cast<int>(Offset(&model, &model.x))));
						r(m->RegisterObjectProperty("Valeur", "double y", static_cast<int>(Offset(&model, &model.y))));
						// (06/12/2026) le genre (0 rien, 1 réel, 2 entier, 3 booléen, 4 texte, 5 entité,
						// 6 vec2), comme `genre` en C# : GetFieldBool / GetFieldVec2 disent ainsi si le champ a été lu.
						r(m->RegisterObjectProperty("Valeur", "const uint genre",
													static_cast<int>(Offset(&model, &model.kind))));
						r(m->RegisterObjectMethod("Valeur", "double opImplConv() const", asFUNCTION(ValueToDouble),
												  asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "float opImplConv() const", asFUNCTION(ValueToFloat),
												  asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "int64 opImplConv() const", asFUNCTION(ValueToInt64),
												  asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "int opImplConv() const", asFUNCTION(ValueToInt),
												  asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "bool opImplConv() const", asFUNCTION(ValueToBool),
												  asCALL_GENERIC));
						r(m->RegisterObjectMethod("Valeur", "string opImplConv() const", asFUNCTION(ValueToText),
												  asCALL_GENERIC));
						// (07/12/2026) les opérateurs entre deux valeurs (voir ValuePlus).
						if (!NamedMutation("as_valeur_sans_operateurs")) {
							r(m->RegisterObjectMethod("Valeur", "double opAdd(const Valeur &in) const",
													  asFUNCTION(ValuePlus), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "double opSub(const Valeur &in) const",
													  asFUNCTION(ValueMinus), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "double opMul(const Valeur &in) const",
													  asFUNCTION(ValueTimes), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "double opDiv(const Valeur &in) const",
													  asFUNCTION(ValueDivide), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "bool opEquals(const Valeur &in) const",
													  asFUNCTION(ValueEquals), asCALL_GENERIC));
							r(m->RegisterObjectMethod("Valeur", "int opCmp(const Valeur &in) const",
													  asFUNCTION(ValueCompare), asCALL_GENERIC));
						}
						return ok;
					}

					asIScriptEngine *mEngine = nullptr;
					asIScriptContext *mContext = nullptr;
					int mStringTypeId = -1;
					int mValueTypeId = -1;
					char mSpace[64] = {};
					NkString mPrelude;
					uint32 mNextModule = 0u;
					NkVector<ModuleAs> mModules;
					// (06/12/2026) LE MODULE DU PROJET : ses fichiers (sections) et leurs sources, dans
					// l'ordre de leur premier chargement ; puis ceux qui attendent (leur compilation a échoué).
					NkVector<NkString> mProjectSections;
					NkVector<NkString> mProjectSources;
					NkVector<NkString> mPendingSections;
					NkVector<NkString> mPendingSources;
					NkVector<AsSlot> mSlots;
					NkVector<uint32> mFree;
					NkNative mNatives[kMaxNatives];
					uint32 mNativeCount = 0u;
			};

			void MessageAs(const asSMessageInfo *msg, void *machine) {
				if (msg != nullptr && machine != nullptr && msg->type == asMSGTYPE_ERROR) {
					static_cast<NkAngelScriptMachine *>(machine)->LogMessage(msg->section, msg->row, msg->col,
																			 msg->message);
				}
			}

			void NativeAs(asIScriptGeneric *g) {
				const NkNative *n = static_cast<const NkNative *>(g->GetAuxiliary());
				NkAngelScriptMachine *m = static_cast<NkAngelScriptMachine *>(g->GetEngine()->GetUserData());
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

		NkScriptMachine *NkCreateAngelScriptMachine() noexcept {
			return new NkAngelScriptMachine();
		}

		int64 NkAsDepth(NkScriptMachine *machine) noexcept {
			if (machine == nullptr) {
				return -1;
			}
			const char *l = machine->Language();
			if (l == nullptr || l[0] != 'a' || l[1] != 's' || l[2] != '\0') {
				return -1;
			}
			return static_cast<NkAngelScriptMachine *>(machine)->Depth();
		}

	} // namespace scripting
} // namespace nkentseu
