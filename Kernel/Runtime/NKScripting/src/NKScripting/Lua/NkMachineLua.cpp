// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkMachineLua : voir NkMachineLua.h. Lua reste tiers (Externals/Libs/NKLua).
#include "NKScripting/Lua/NkMachineLua.h"

#include "NKPlatform/NkEnv.h" // (02/12/2026, scripts-communs-8) les contre-épreuves sc8_lua_*

#include <lua.hpp>

namespace nkentseu {
	namespace scripting {

		namespace {
			/// (02/12/2026, scripts-communs-8) Les contre-épreuves (NK_WS_MUTATION), lues une fois : 1 = sc8_lua_ouvrir
			/// (l'état n'ouvre que la base : ni string, ni math, ni table) ; 2 = sc8_lua_appel (une erreur d'appel perd
			/// son message). Elles prouvent que les bancs de Noge ET d'Unkeny passent par ce bas niveau commun.
			int MutationLua() noexcept {
				static int lu = -1;
				if (lu < 0) {
					lu = 0;
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *const noms[] = {"sc8_lua_ouvrir", "sc8_lua_appel"};
					for (int k = 0; k < 2 && m != nullptr; ++k) {
						uint32 i = 0u;
						for (; m[i] != '\0' && m[i] == noms[k][i]; ++i) {
						}
						lu = (m[i] == '\0' && noms[k][i] == '\0') ? k + 1 : lu;
					}
				}
				return lu;
			}

			usize LongueurL(const char *t) noexcept {
				usize n = 0u;
				while (t != nullptr && t[n] != '\0') {
					++n;
				}
				return n;
			}
			void CopierL(char *dst, uint32 taille, const char *src) noexcept {
				if (dst == nullptr || taille == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < taille; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}
		} // namespace

		// ── Le bas niveau, déplacé de NkHoteLua.cpp (Noge, scripts-2) ─────────────────────────────────────────────
		lua_State *NkLuaOuvrir() noexcept {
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

		bool NkLuaAppelProtege(lua_State *L, int nbArgs, int nbResultats, char *erreur, uint32 taille) noexcept {
			if (lua_pcallk(L, nbArgs, nbResultats, 0, 0, nullptr) == LUA_OK) {
				return true;
			}
			const char *m = lua_tolstring(L, -1, nullptr);
			CopierL(erreur, taille, MutationLua() == 2 ? "" : (m != nullptr ? m : "erreur Lua"));
			lua_settop(L, -2);
			return false;
		}

		// ── La machine ───────────────────────────────────────────────────────────────────────────────────────────
		namespace {

			class NkMachineLua final : public NkMachineScript {
				public:
					NkMachineLua() noexcept {
						mL = NkLuaOuvrir();
						if (mL == nullptr) {
							NoterErreur("luaL_newstate a échoué");
							return;
						}
						lua_createtable(mL, 0, 8);
						mClasses = luaL_ref(mL, LUA_REGISTRYINDEX);
					}
					~NkMachineLua() noexcept override {
						if (mL != nullptr) {
							lua_close(mL);
							mL = nullptr;
						}
					}

					const char *Langage() const noexcept override {
						return "lua";
					}
					bool Prete() const noexcept override {
						return mL != nullptr;
					}

					bool PoserNatives(const char *module, const char *declarer, const NkNative *natives,
									  uint32 nombre) noexcept override {
						if (mL == nullptr || module == nullptr) {
							return false;
						}
						if (!AccepterNatives(module, natives, nombre, mNbNatives)) {
							return false; // (07/12/2026, ukblob-langages-8) le plafond, nomme (DerniereErreur)
						}
						lua_createtable(mL, 0, static_cast<int>(nombre + 1u));
						for (uint32 i = 0u; i < nombre && mNbNatives < kMaxNatives; ++i) {
							if (natives[i].nom == nullptr || natives[i].fonction == nullptr) {
								continue;
							}
							mNatives[mNbNatives] = natives[i];
							lua_pushlightuserdata(mL, this);
							lua_pushinteger(mL, static_cast<lua_Integer>(mNbNatives));
							lua_pushcclosure(mL, &NkMachineLua::Native, 2);
							lua_setfield(mL, -2, natives[i].nom);
							++mNbNatives;
						}
						if (declarer != nullptr) {
							lua_pushlightuserdata(mL, this);
							lua_pushcclosure(mL, &NkMachineLua::Declarer, 1);
							lua_setfield(mL, -2, declarer);
							// (02/12/2026, scripts-communs-11) `module.Class("Nom")` : la classe d'un AUTRE fichier, pour
							// l'héritage par métatable (setmetatable(Classe, {__index = module.Class("Base")})).
							lua_pushlightuserdata(mL, this);
							lua_pushcclosure(mL, &NkMachineLua::ClasseNommee, 1);
							lua_setfield(mL, -2, "Class");
						}
						lua_setglobal(mL, module);
						return true;
					}

					bool Charger(const char *nomSection, const char *source) noexcept override {
						mErreur[0] = '\0';
						if (mL == nullptr || source == nullptr) {
							NoterErreur("machine Lua absente ou source nulle");
							return false;
						}
						char nom[96] = "=";
						CopierL(nom + 1, sizeof(nom) - 1u, nomSection != nullptr ? nomSection : "script");
						const int haut = lua_gettop(mL);
						if (luaL_loadbufferx(mL, source, LongueurL(source), nom, nullptr) != LUA_OK) {
							const char *m = lua_tolstring(mL, -1, nullptr);
							NoterErreur(m != nullptr ? m : "le script ne se compile pas");
							lua_settop(mL, haut);
							return false;
						}
						const bool ok = NkLuaAppelProtege(mL, 0, 0, mErreur, kTailleErreur);
						lua_settop(mL, haut);
						return ok;
					}

					/// (02/12/2026, scripts-communs-12) La ligne de la fonction Lua qui appelle la native en cours (niveau 1 :
					/// le niveau 0 est la native elle-même).
					int32 LigneCourante() const noexcept override {
						lua_Debug ar;
						if (mL == nullptr || lua_getstack(mL, 1, &ar) == 0 || lua_getinfo(mL, "l", &ar) == 0) {
							return 0;
						}
						return ar.currentline > 0 ? static_cast<int32>(ar.currentline) : 0;
					}
					bool ConnaitClasse(const char *classe) const noexcept override {
						if (mL == nullptr || classe == nullptr) {
							return false;
						}
						const int haut = lua_gettop(mL);
						lua_rawgeti(mL, LUA_REGISTRYINDEX, mClasses);
						const bool ok = lua_getfield(mL, -1, classe) == LUA_TTABLE;
						lua_settop(mL, haut);
						return ok;
					}

					void *Creer(const char *classe) noexcept override {
						if (mL == nullptr || classe == nullptr) {
							return nullptr;
						}
						const int haut = lua_gettop(mL);
						lua_rawgeti(mL, LUA_REGISTRYINDEX, mClasses);
						if (lua_getfield(mL, -1, classe) != LUA_TTABLE) {
							lua_settop(mL, haut);
							NoterErreur("classe Lua inconnue (unkeny.Script(\"Nom\") la déclare)");
							return nullptr;
						}
						lua_createtable(mL, 0, 4);
						lua_pushvalue(mL, -2);
						lua_setmetatable(mL, -2);
						const int ref = luaL_ref(mL, LUA_REGISTRYINDEX);
						lua_settop(mL, haut);
						return ref > 0 ? reinterpret_cast<void *>(static_cast<uintptr>(ref)) : nullptr;
					}

					void Liberer(void *instance) noexcept override {
						if (mL != nullptr && instance != nullptr) {
							luaL_unref(mL, LUA_REGISTRYINDEX, static_cast<int>(reinterpret_cast<uintptr>(instance)));
						}
					}

					NkAppel Appeler(void *instance, const char *methode, const NkValeur *args,
									uint32 nombre) noexcept override {
						return AppelerInterne(instance, methode, args, nombre, nullptr);
					}
					/// (10/12/2026, nkora-lua-7) La valeur rendue : le premier résultat de la méthode (Lire).
					NkAppel AppelerAvecValeur(void *instance, const char *methode, const NkValeur *args, uint32 nombre,
											  NkValeur &sortie) noexcept override {
						sortie = NkValeur();
						return AppelerInterne(instance, methode, args, nombre, &sortie);
					}

				private:
					/// (nkora-lua-7) Le corps d'Appeler (inchangé), et `sortie` : nul, aucun résultat demandé (comme avant).
					NkAppel AppelerInterne(void *instance, const char *methode, const NkValeur *args, uint32 nombre,
										   NkValeur *sortie) noexcept {
						if (mL == nullptr || instance == nullptr || methode == nullptr) {
							return NkAppel::NK_ABSENTE;
						}
						const int haut = lua_gettop(mL);
						lua_rawgeti(mL, LUA_REGISTRYINDEX, static_cast<lua_Integer>(reinterpret_cast<uintptr>(instance)));
						if (lua_type(mL, -1) != LUA_TTABLE || lua_getfield(mL, -1, methode) != LUA_TFUNCTION) {
							lua_settop(mL, haut);
							return NkAppel::NK_ABSENTE;
						}
						lua_pushvalue(mL, -2); // self
						for (uint32 i = 0u; i < nombre; ++i) {
							Pousser(mL, args[i]);
						}
						// (nkora-lua-7) un résultat si `sortie` le demande. Avant : NkLuaAppelProtege(..., 0, ...).
						const bool ok = NkLuaAppelProtege(mL, static_cast<int>(nombre + 1u), sortie != nullptr ? 1 : 0, mErreur, kTailleErreur);
						if (ok && sortie != nullptr) {
							// Indice ABSOLU : Lire empile x puis y pour une table (un -1 glisserait). Le texte est copié
							// avant que la pile ne le rende.
							*sortie = GarderRendu(Lire(mL, lua_gettop(mL)));
						}
						lua_settop(mL, haut);
						return ok ? NkAppel::NK_FAITE : NkAppel::NK_ERREUR;
					}

					static void Pousser(lua_State *L, const NkValeur &v) noexcept {
						switch (v.genre) {
							case NkGenreValeur::NK_REEL:
								lua_pushnumber(L, static_cast<lua_Number>(v.x));
								break;
							case NkGenreValeur::NK_ENTIER:
								lua_pushinteger(L, static_cast<lua_Integer>(v.x));
								break;
							case NkGenreValeur::NK_BOOLEEN:
								lua_pushboolean(L, v.x != 0.0 ? 1 : 0);
								break;
							case NkGenreValeur::NK_TEXTE:
								lua_pushstring(L, v.texte != nullptr ? v.texte : "");
								break;
							case NkGenreValeur::NK_ENTITE:
								lua_pushinteger(L, static_cast<lua_Integer>(v.entite));
								break;
							case NkGenreValeur::NK_VEC2:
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

					static NkValeur Lire(lua_State *L, int i) noexcept {
						NkValeur v;
						switch (lua_type(L, i)) {
							case LUA_TBOOLEAN:
								v = NkValeur::Booleen(lua_toboolean(L, i) != 0);
								break;
							case LUA_TNUMBER:
								if (lua_isinteger(L, i) != 0) {
									v = NkValeur::Entier(static_cast<int64>(lua_tointegerx(L, i, nullptr)));
								} else {
									v = NkValeur::Reel(static_cast<float64>(lua_tonumberx(L, i, nullptr)));
								}
								break;
							case LUA_TSTRING:
								v = NkValeur::Texte(lua_tolstring(L, i, nullptr));
								break;
							case LUA_TTABLE: {
								const int ix = lua_getfield(L, i, "x");
								const int iy = lua_getfield(L, i, "y");
								if (ix == LUA_TNUMBER && iy == LUA_TNUMBER) {
									v = NkValeur::Vec2(static_cast<float64>(lua_tonumberx(L, -2, nullptr)),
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
						NkMachineLua *m = static_cast<NkMachineLua *>(lua_touserdata(L, lua_upvalueindex(1)));
						const uint32 k = static_cast<uint32>(lua_tointegerx(L, lua_upvalueindex(2), nullptr));
						if (m == nullptr || k >= m->mNbNatives) {
							return 0;
						}
						static constexpr uint32 kMaxArgs = 16u;
						NkValeur args[kMaxArgs];
						const int n = lua_gettop(L);
						const uint32 nb = n < 0 ? 0u : (static_cast<uint32>(n) < kMaxArgs ? static_cast<uint32>(n) : kMaxArgs);
						for (uint32 i = 0u; i < nb; ++i) {
							args[i] = Lire(L, static_cast<int>(i) + 1);
						}
						NkValeur r;
						const NkNative &f = m->mNatives[k];
						if (!f.fonction(f.donnees, args, nb, r)) {
							return luaL_error(L, "%s : %s", f.nom, r.texte != nullptr ? r.texte : "refus");
						}
						if (r.genre == NkGenreValeur::NK_RIEN) {
							return 0;
						}
						Pousser(L, r);
						return 1;
					}

					/// `module.Script("Nom")` : la table de classe (son __index est elle-même), rangée sous son nom.
					static int Declarer(lua_State *L) {
						NkMachineLua *m = static_cast<NkMachineLua *>(lua_touserdata(L, lua_upvalueindex(1)));
						const char *nom = lua_type(L, 1) == LUA_TSTRING ? lua_tolstring(L, 1, nullptr) : nullptr;
						if (m == nullptr || nom == nullptr || nom[0] == '\0') {
							return luaL_error(L, "Script(\"Nom\") : le premier argument est le nom de la classe");
						}
						lua_createtable(L, 0, 8);
						lua_pushvalue(L, -1);
						lua_setfield(L, -2, "__index");
						lua_pushstring(L, nom);
						lua_setfield(L, -2, "__name");
						lua_rawgeti(L, LUA_REGISTRYINDEX, m->mClasses);
						lua_pushvalue(L, -2);
						lua_setfield(L, -2, nom);
						lua_settop(L, -2);
						return 1;
					}

					/// (02/12/2026, scripts-communs-11) `module.Class("Nom")` : une table PARESSEUSE qui lit, à CHAQUE accès,
					/// la classe « Nom » du registre. Le fichier de la base peut donc se charger APRÈS celui de l'héritier
					/// (l'éditeur relève les fichiers par ordre alphabétique : « G06_Niveau.lua » avant
					/// « G06_NiveauBase.lua »), et un rechargement à chaud de la base sert aussitôt ses héritiers. Une
					/// base absente : chaque accès rend nil (le script le voit à l'appel, l'erreur le dit).
					/// Contre-épreuve : NK_WS_MUTATION=sc11_lua_classe_vide (une table vide, sans lien) -> le G06 Lua et
					/// (her1) du banc ROUGES.
					static int ClasseNommee(lua_State *L) {
						const char *nom = lua_type(L, 1) == LUA_TSTRING ? lua_tolstring(L, 1, nullptr) : nullptr;
						if (nom == nullptr || nom[0] == '\0') {
							return luaL_error(L, "Class(\"Nom\") : le premier argument est le nom de la classe");
						}
						lua_createtable(L, 0, 0); // le mandataire
						if (MutationClasseVide()) {
							return 1;
						}
						lua_createtable(L, 0, 2); // sa métatable
						lua_pushvalue(L, lua_upvalueindex(1));
						lua_pushvalue(L, 1);
						lua_pushcclosure(L, &NkMachineLua::IndexClasse, 2);
						lua_setfield(L, -2, "__index");
						lua_pushvalue(L, 1);
						lua_setfield(L, -2, "__name");
						lua_setmetatable(L, -2);
						return 1;
					}
					/// `__index` du mandataire : (mandataire, clé) -> registre[nom][clé] (par lua_gettable : une base qui
					/// hérite elle-même d'une autre passe la question à SA métatable ; une chaîne qui boucle s'arrête sur
					/// l'erreur de pile de Lua, rattrapée par l'appel protégé).
					static int IndexClasse(lua_State *L) {
						NkMachineLua *m = static_cast<NkMachineLua *>(lua_touserdata(L, lua_upvalueindex(1)));
						const char *nom = lua_tolstring(L, lua_upvalueindex(2), nullptr);
						if (m == nullptr || nom == nullptr) {
							lua_pushnil(L);
							return 1;
						}
						lua_rawgeti(L, LUA_REGISTRYINDEX, m->mClasses);
						if (lua_getfield(L, -1, nom) != LUA_TTABLE) {
							lua_pushnil(L);
							return 1;
						}
						lua_pushvalue(L, 2);
						(void)lua_gettable(L, -2);
						return 1;
					}
					static bool MutationClasseVide() noexcept {
						static int lu = -1;
						if (lu < 0) {
							const char *m = env::GetEnvVar("NK_WS_MUTATION");
							const char *nom = "sc11_lua_classe_vide";
							uint32 i = 0u;
							for (; m != nullptr && m[i] != '\0' && m[i] == nom[i]; ++i) {
							}
							lu = (m != nullptr && m[i] == '\0' && nom[i] == '\0') ? 1 : 0;
						}
						return lu == 1;
					}

					lua_State *mL = nullptr;
					int mClasses = 0;
					NkNative mNatives[kMaxNatives];
					uint32 mNbNatives = 0u;
			};

		} // namespace

		NkMachineScript *NkCreerMachineLua() noexcept {
			return new NkMachineLua();
		}

	} // namespace scripting
} // namespace nkentseu
