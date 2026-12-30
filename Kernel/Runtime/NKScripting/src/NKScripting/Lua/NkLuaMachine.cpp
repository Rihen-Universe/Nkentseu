// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkLuaMachine : voir NkLuaMachine.h. Lua reste tiers (Externals/Libs/NKLua).
#include "NKScripting/Lua/NkLuaMachine.h"

#include "NKPlatform/NkEnv.h" // (02/12/2026) les contre-épreuves sc8_lua_*

#include <lua.hpp>

namespace nkentseu {
	namespace scripting {

		namespace {
			/// (02/12/2026) Les contre-épreuves (NK_WS_MUTATION), lues une fois : 1 = sc8_lua_ouvrir
			/// (l'état n'ouvre que la base : ni string, ni math, ni table) ; 2 = sc8_lua_appel (une erreur d'appel perd
			/// son message). Elles prouvent que les bancs de Noge ET d'Unkeny passent par ce bas niveau commun.
			int MutationLua() noexcept {
				static int read = -1;
				if (read < 0) {
					read = 0;
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *const names[] = {"sc8_lua_ouvrir", "sc8_lua_appel"};
					for (int k = 0; k < 2 && m != nullptr; ++k) {
						uint32 i = 0u;
						for (; m[i] != '\0' && m[i] == names[k][i]; ++i) {
						}
						read = (m[i] == '\0' && names[k][i] == '\0') ? k + 1 : read;
					}
				}
				return read;
			}

			usize LengthL(const char *t) noexcept {
				usize n = 0u;
				while (t != nullptr && t[n] != '\0') {
					++n;
				}
				return n;
			}

			void CopyL(char *dst, uint32 size, const char *src) noexcept {
				if (dst == nullptr || size == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < size; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}
		} // namespace

		// ── Le bas niveau, déplacé de NkHoteLua.cpp (Noge, scripts-2) ─────────────────────────────────────────────
		lua_State *NkLuaOpen() noexcept {
			lua_State *L = luaL_newstate();
			if (L == nullptr) {
				return nullptr;
			}
			// Ni io ni os : un script de jeu ne touche pas aux fichiers ni au système.
			const int libs = MutationLua() == 1
								 ? LUA_GLIBK
								 : (LUA_GLIBK | LUA_COLIBK | LUA_MATHLIBK | LUA_STRLIBK | LUA_TABLIBK | LUA_UTF8LIBK);
			luaL_openselectedlibs(L, libs, 0);
			return L;
		}

		bool NkLuaProtectedCall(lua_State *L, int argCount, int countResults, char *error, uint32 size) noexcept {
			if (lua_pcallk(L, argCount, countResults, 0, 0, nullptr) == LUA_OK) {
				return true;
			}
			const char *m = lua_tolstring(L, -1, nullptr);
			CopyL(error, size, MutationLua() == 2 ? "" : (m != nullptr ? m : "erreur Lua"));
			lua_settop(L, -2);
			return false;
		}

		// ── La machine ───────────────────────────────────────────────────────────────────────────────────────────
		namespace {

			class NkLuaMachine final : public NkScriptMachine {
				public:
					NkLuaMachine() noexcept {
						mL = NkLuaOpen();
						if (mL == nullptr) {
							SetError("luaL_newstate a échoué");
							return;
						}
						lua_createtable(mL, 0, 8);
						mClasses = luaL_ref(mL, LUA_REGISTRYINDEX);
					}

					~NkLuaMachine() noexcept override {
						if (mL != nullptr) {
							lua_close(mL);
							mL = nullptr;
						}
					}

					const char *Language() const noexcept override {
						return "lua";
					}

					bool IsReady() const noexcept override {
						return mL != nullptr;
					}

					bool SetNatives(const char *module, const char *declare, const NkNative *natives,
									uint32 count) noexcept override {
						if (mL == nullptr || module == nullptr) {
							return false;
						}
						if (!AcceptNatives(module, natives, count, mNativeCount)) {
							return false; // (07/12/2026) le plafond, nomme (LastError)
						}
						lua_createtable(mL, 0, static_cast<int>(count + 1u));
						for (uint32 i = 0u; i < count && mNativeCount < kMaxNatives; ++i) {
							if (natives[i].name == nullptr || natives[i].function == nullptr) {
								continue;
							}
							mNatives[mNativeCount] = natives[i];
							lua_pushlightuserdata(mL, this);
							lua_pushinteger(mL, static_cast<lua_Integer>(mNativeCount));
							lua_pushcclosure(mL, &NkLuaMachine::Native, 2);
							lua_setfield(mL, -2, natives[i].name);
							++mNativeCount;
						}
						if (declare != nullptr) {
							lua_pushlightuserdata(mL, this);
							lua_pushcclosure(mL, &NkLuaMachine::Declare, 1);
							lua_setfield(mL, -2, declare);
							// (02/12/2026) `module.Class("Nom")` : la classe d'un AUTRE fichier,
							// pour l'héritage par métatable (setmetatable(Classe, {__index = module.Class("Base")})).
							lua_pushlightuserdata(mL, this);
							lua_pushcclosure(mL, &NkLuaMachine::NamedClass, 1);
							lua_setfield(mL, -2, "Class");
						}
						lua_setglobal(mL, module);
						return true;
					}

					bool Load(const char *nameSection, const char *source) noexcept override {
						mError[0] = '\0';
						if (mL == nullptr || source == nullptr) {
							SetError("machine Lua absente ou source nulle");
							return false;
						}
						char name[96] = "=";
						CopyL(name + 1, sizeof(name) - 1u, nameSection != nullptr ? nameSection : "script");
						const int top = lua_gettop(mL);
						if (luaL_loadbufferx(mL, source, LengthL(source), name, nullptr) != LUA_OK) {
							const char *m = lua_tolstring(mL, -1, nullptr);
							SetError(m != nullptr ? m : "le script ne se compile pas");
							lua_settop(mL, top);
							return false;
						}
						const bool ok = NkLuaProtectedCall(mL, 0, 0, mError, kErrorSize);
						lua_settop(mL, top);
						return ok;
					}

					/// (02/12/2026) La ligne de la fonction Lua qui appelle la native en cours
					/// (niveau 1 : le niveau 0 est la native elle-même).
					int32 CurrentLine() const noexcept override {
						lua_Debug ar;
						if (mL == nullptr || lua_getstack(mL, 1, &ar) == 0 || lua_getinfo(mL, "l", &ar) == 0) {
							return 0;
						}
						return ar.currentline > 0 ? static_cast<int32>(ar.currentline) : 0;
					}

					bool HasClass(const char *className) const noexcept override {
						if (mL == nullptr || className == nullptr) {
							return false;
						}
						const int top = lua_gettop(mL);
						lua_rawgeti(mL, LUA_REGISTRYINDEX, mClasses);
						const bool ok = lua_getfield(mL, -1, className) == LUA_TTABLE;
						lua_settop(mL, top);
						return ok;
					}

					void *Create(const char *className) noexcept override {
						if (mL == nullptr || className == nullptr) {
							return nullptr;
						}
						const int top = lua_gettop(mL);
						lua_rawgeti(mL, LUA_REGISTRYINDEX, mClasses);
						if (lua_getfield(mL, -1, className) != LUA_TTABLE) {
							lua_settop(mL, top);
							SetError("classe Lua inconnue (unkeny.Script(\"Nom\") la déclare)");
							return nullptr;
						}
						lua_createtable(mL, 0, 4);
						lua_pushvalue(mL, -2);
						lua_setmetatable(mL, -2);
						const int ref = luaL_ref(mL, LUA_REGISTRYINDEX);
						lua_settop(mL, top);
						return ref > 0 ? reinterpret_cast<void *>(static_cast<uintptr>(ref)) : nullptr;
					}

					void Release(void *instance) noexcept override {
						if (mL != nullptr && instance != nullptr) {
							luaL_unref(mL, LUA_REGISTRYINDEX, static_cast<int>(reinterpret_cast<uintptr>(instance)));
						}
					}

					NkCallResult Call(void *instance, const char *method, const NkValue *args,
									  uint32 count) noexcept override {
						return CallInternal(instance, method, args, count, nullptr);
					}

					/// (10/12/2026) La valeur rendue : le premier résultat de la méthode (Read).
					NkCallResult CallWithValue(void *instance, const char *method, const NkValue *args, uint32 count,
											   NkValue &output) noexcept override {
						output = NkValue();
						return CallInternal(instance, method, args, count, &output);
					}

				private:
					/// Le corps de Call (inchangé), et `output` : nul, aucun résultat demandé (comme
					/// avant).
					NkCallResult CallInternal(void *instance, const char *method, const NkValue *args, uint32 count,
											  NkValue *output) noexcept {
						if (mL == nullptr || instance == nullptr || method == nullptr) {
							return NkCallResult::NK_CallResult_Missing;
						}
						const int top = lua_gettop(mL);
						lua_rawgeti(mL, LUA_REGISTRYINDEX,
									static_cast<lua_Integer>(reinterpret_cast<uintptr>(instance)));
						if (lua_type(mL, -1) != LUA_TTABLE || lua_getfield(mL, -1, method) != LUA_TFUNCTION) {
							lua_settop(mL, top);
							return NkCallResult::NK_CallResult_Missing;
						}
						lua_pushvalue(mL, -2); // self
						for (uint32 i = 0u; i < count; ++i) {
							Push(mL, args[i]);
						}
						// un résultat si `output` le demande. Avant : NkLuaProtectedCall(..., 0, ...).
						const bool ok = NkLuaProtectedCall(mL, static_cast<int>(count + 1u), output != nullptr ? 1 : 0,
														   mError, kErrorSize);
						if (ok && output != nullptr) {
							// Indice ABSOLU : Read empile x puis y pour une table (un -1 glisserait). Le texte est
							// copié avant que la pile ne le rende.
							*output = KeepReturnedValue(Read(mL, lua_gettop(mL)));
						}
						lua_settop(mL, top);
						return ok ? NkCallResult::NK_CallResult_Done : NkCallResult::NK_CallResult_Error;
					}

					static void Push(lua_State *L, const NkValue &v) noexcept {
						switch (v.kind) {
							case NkValueKind::NK_ValueKind_Real:
								lua_pushnumber(L, static_cast<lua_Number>(v.x));
								break;
							case NkValueKind::NK_ValueKind_Integer:
								lua_pushinteger(L, static_cast<lua_Integer>(v.x));
								break;
							case NkValueKind::NK_ValueKind_Boolean:
								lua_pushboolean(L, v.x != 0.0 ? 1 : 0);
								break;
							case NkValueKind::NK_ValueKind_Text:
								lua_pushstring(L, v.text != nullptr ? v.text : "");
								break;
							case NkValueKind::NK_ValueKind_Entity:
								lua_pushinteger(L, static_cast<lua_Integer>(v.entity));
								break;
							case NkValueKind::NK_ValueKind_Vec_2:
								lua_createtable(L, 0, 2);
								lua_pushnumber(L, static_cast<lua_Number>(v.x));
								lua_setfield(L, -2, "x");
								lua_pushnumber(L, static_cast<lua_Number>(v.y));
								lua_setfield(L, -2, "y");
								break;
							default:
								lua_pushnil(L);
								break;
						}
					}

					static NkValue Read(lua_State *L, int i) noexcept {
						NkValue v;
						switch (lua_type(L, i)) {
							case LUA_TBOOLEAN:
								v = NkValue::Boolean(lua_toboolean(L, i) != 0);
								break;
							case LUA_TNUMBER:
								if (lua_isinteger(L, i) != 0) {
									v = NkValue::Integer(static_cast<int64>(lua_tointegerx(L, i, nullptr)));
								} else {
									v = NkValue::Real(static_cast<float64>(lua_tonumberx(L, i, nullptr)));
								}
								break;
							case LUA_TSTRING:
								v = NkValue::Text(lua_tolstring(L, i, nullptr));
								break;
							case LUA_TTABLE: {
								const int ix = lua_getfield(L, i, "x");
								const int iy = lua_getfield(L, i, "y");
								if (ix == LUA_TNUMBER && iy == LUA_TNUMBER) {
									v = NkValue::Vec2(static_cast<float64>(lua_tonumberx(L, -2, nullptr)),
													  static_cast<float64>(lua_tonumberx(L, -1, nullptr)));
								}
								lua_settop(L, -3);
								break;
							}
							default:
								break;
						}
						return v;
					}

					/// Une native : upvalue 1 la machine, upvalue 2 son indice.
					static int Native(lua_State *L) {
						NkLuaMachine *m = static_cast<NkLuaMachine *>(lua_touserdata(L, lua_upvalueindex(1)));
						const uint32 k = static_cast<uint32>(lua_tointegerx(L, lua_upvalueindex(2), nullptr));
						if (m == nullptr || k >= m->mNativeCount) {
							return 0;
						}
						static constexpr uint32 kMaxArgs = 16u;
						NkValue args[kMaxArgs];
						const int n = lua_gettop(L);
						const uint32 count =
							n < 0 ? 0u : (static_cast<uint32>(n) < kMaxArgs ? static_cast<uint32>(n) : kMaxArgs);
						for (uint32 i = 0u; i < count; ++i) {
							args[i] = Read(L, static_cast<int>(i) + 1);
						}
						NkValue r;
						const NkNative &f = m->mNatives[k];
						if (!f.function(f.data, args, count, r)) {
							return luaL_error(L, "%s : %s", f.name, r.text != nullptr ? r.text : "refus");
						}
						if (r.kind == NkValueKind::NK_ValueKind_None) {
							return 0;
						}
						Push(L, r);
						return 1;
					}

					/// `module.Script("Nom")` : la table de classe (son __index est elle-même), rangée sous son nom.
					static int Declare(lua_State *L) {
						NkLuaMachine *m = static_cast<NkLuaMachine *>(lua_touserdata(L, lua_upvalueindex(1)));
						const char *name = lua_type(L, 1) == LUA_TSTRING ? lua_tolstring(L, 1, nullptr) : nullptr;
						if (m == nullptr || name == nullptr || name[0] == '\0') {
							return luaL_error(L, "Script(\"Nom\") : le premier argument est le nom de la classe");
						}
						lua_createtable(L, 0, 8);
						lua_pushvalue(L, -1);
						lua_setfield(L, -2, "__index");
						lua_pushstring(L, name);
						lua_setfield(L, -2, "__name");
						lua_rawgeti(L, LUA_REGISTRYINDEX, m->mClasses);
						lua_pushvalue(L, -2);
						lua_setfield(L, -2, name);
						lua_settop(L, -2);
						return 1;
					}

					/// (02/12/2026) `module.Class("Nom")` : une table PARESSEUSE qui lit, à CHAQUE
					/// accès, la classe « Nom » du registre. Le fichier de la base peut donc se charger APRÈS celui de
					/// l'héritier (l'éditeur relève les fichiers par ordre alphabétique : « G06_Niveau.lua » avant «
					/// G06_NiveauBase.lua »), et un rechargement à chaud de la base sert aussitôt ses héritiers. Une
					/// base absente : chaque accès rend nil (le script le voit à l'appel, l'erreur le dit).
					/// Contre-épreuve : NK_WS_MUTATION=sc11_lua_classe_vide (une table vide, sans lien) -> le G06 Lua
					/// et (her1) du banc ROUGES.
					static int NamedClass(lua_State *L) {
						const char *name = lua_type(L, 1) == LUA_TSTRING ? lua_tolstring(L, 1, nullptr) : nullptr;
						if (name == nullptr || name[0] == '\0') {
							return luaL_error(L, "Class(\"Nom\") : le premier argument est le nom de la classe");
						}
						lua_createtable(L, 0, 0); // le mandataire
						if (MutationEmptyClass()) {
							return 1;
						}
						lua_createtable(L, 0, 2); // sa métatable
						lua_pushvalue(L, lua_upvalueindex(1));
						lua_pushvalue(L, 1);
						lua_pushcclosure(L, &NkLuaMachine::ClassIndex, 2);
						lua_setfield(L, -2, "__index");
						lua_pushvalue(L, 1);
						lua_setfield(L, -2, "__name");
						lua_setmetatable(L, -2);
						return 1;
					}

					/// `__index` du mandataire : (mandataire, clé) -> registre[nom][clé] (par lua_gettable : une base
					/// qui hérite elle-même d'une autre passe la question à SA métatable ; une chaîne qui boucle
					/// s'arrête sur l'erreur de pile de Lua, rattrapée par l'appel protégé).
					static int ClassIndex(lua_State *L) {
						NkLuaMachine *m = static_cast<NkLuaMachine *>(lua_touserdata(L, lua_upvalueindex(1)));
						const char *name = lua_tolstring(L, lua_upvalueindex(2), nullptr);
						if (m == nullptr || name == nullptr) {
							lua_pushnil(L);
							return 1;
						}
						lua_rawgeti(L, LUA_REGISTRYINDEX, m->mClasses);
						if (lua_getfield(L, -1, name) != LUA_TTABLE) {
							lua_pushnil(L);
							return 1;
						}
						lua_pushvalue(L, 2);
						(void)lua_gettable(L, -2);
						return 1;
					}

					static bool MutationEmptyClass() noexcept {
						static int read = -1;
						if (read < 0) {
							const char *m = env::GetEnvVar("NK_WS_MUTATION");
							const char *name = "sc11_lua_classe_vide";
							uint32 i = 0u;
							for (; m != nullptr && m[i] != '\0' && m[i] == name[i]; ++i) {
							}
							read = (m != nullptr && m[i] == '\0' && name[i] == '\0') ? 1 : 0;
						}
						return read == 1;
					}

					lua_State *mL = nullptr;
					int mClasses = 0;
					NkNative mNatives[kMaxNatives];
					uint32 mNativeCount = 0u;
			};

		} // namespace

		NkScriptMachine *NkCreateLuaMachine() noexcept {
			return new NkLuaMachine();
		}

	} // namespace scripting
} // namespace nkentseu
