// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// NkPocketPyMachine : voir NkPocketPyMachine.h. PocketPy reste tiers (Externals/Libs/NKPocketPy).
#include "NKScripting/Python/NkPocketPyMachine.h"

#include "NKPlatform/NkEnv.h" // (02/12/2026) la contre-épreuve sc6_py_pile

#include <pocketpy.h>

// (02/12/2026) Le brouillon (vérifié contre l'API 2.2.0)
// devient la source : NkCreateMachine(« py ») rend cette machine. Ajouts : NkPyStackHeight (la pile revient à sa
// hauteur après chaque appel, même en erreur : un banc le mesure) et sa contre-épreuve.

namespace nkentseu {
	namespace scripting {

		// ── Les places, déplacées de NkHotePocketPy.cpp (Noge, scripts-2 : gInitialise, gHotes[16]) ────────────────
		namespace {
			struct NkPySlot {
					void *owner = nullptr;
					uint32 kind = 0u;
			};

			bool gPyInitialized = false;
			NkPySlot gPySlots[kPySlots] = {};

			/// (02/12/2026) Contre-épreuve NK_WS_MUTATION=sc8_py_place, lue une fois : une place est
			/// notée au genre de la machine commune, quel que soit le demandeur (un hôte de Noge ne se retrouve plus).
			bool MutationSlotKind() noexcept {
				static int read = -1;
				if (read < 0) {
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *const name = "sc8_py_place";
					uint32 i = 0u;
					for (; m != nullptr && m[i] != '\0' && m[i] == name[i]; ++i) {
					}
					read = (m != nullptr && m[i] == '\0' && name[i] == '\0') ? 1 : 0;
				}
				return read == 1;
			}
		} // namespace

		int NkPyTakeSlot(void *owner, uint32 kind) noexcept {
			if (owner == nullptr) {
				return 0;
			}
			if (!gPyInitialized) {
				py_initialize();
				gPyInitialized = true;
			}
			for (int i = 1; i < kPySlots; ++i) {
				if (gPySlots[i].owner == nullptr) {
					gPySlots[i].owner = owner;
					gPySlots[i].kind = MutationSlotKind() ? kPyMachineKind : kind;
					return i;
				}
			}
			return 0;
		}

		void NkPyReleaseSlot(int slot) noexcept {
			if (slot > 0 && slot < kPySlots) {
				gPySlots[slot].owner = nullptr;
				gPySlots[slot].kind = 0u;
			}
		}

		void *NkPyOwner(int slot, uint32 kind) noexcept {
			if (slot <= 0 || slot >= kPySlots || gPySlots[slot].kind != kind) {
				return nullptr;
			}
			return gPySlots[slot].owner;
		}

		// ── La machine ───────────────────────────────────────────────────────────────────────────────────────────
		namespace {

			void CopyP(char *dst, uint32 size, const char *src) noexcept {
				if (dst == nullptr || size == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < size; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}

			/// Le dictionnaire des instances vivantes (clé entière -> objet), dans le module `_nkmachine`.
			py_Ref Alive() noexcept {
				py_GlobalRef m = py_getmodule("_nkmachine");
				return m != nullptr ? py_getdict(m, py_name("vivants")) : nullptr;
			}

			void Push(py_OutRef out, const NkValue &v) noexcept {
				switch (v.kind) {
					case NkValueKind::NK_ValueKind_Real:
						py_newfloat(out, static_cast<py_f64>(v.x));
						break;
					case NkValueKind::NK_ValueKind_Integer:
						py_newint(out, static_cast<py_i64>(v.x));
						break;
					case NkValueKind::NK_ValueKind_Boolean:
						py_newbool(out, v.x != 0.0);
						break;
					case NkValueKind::NK_ValueKind_Text:
						py_newstr(out, v.text != nullptr ? v.text : "");
						break;
					case NkValueKind::NK_ValueKind_Entity:
						py_newint(out, static_cast<py_i64>(v.entity));
						break;
					case NkValueKind::NK_ValueKind_Vec2: {
						c11_vec2 p;
						p.x = static_cast<float>(v.x);
						p.y = static_cast<float>(v.y);
						py_newvec2(out, p);
						break;
					}
					default:
						py_newnone(out);
						break;
				}
			}

			NkValue Read(py_Ref r) noexcept {
				if (py_isbool(r)) {
					return NkValue::Boolean(py_tobool(r));
				}
				if (py_isint(r)) {
					return NkValue::Integer(static_cast<int64>(py_toint(r)));
				}
				if (py_isfloat(r)) {
					return NkValue::Real(static_cast<float64>(py_tofloat(r)));
				}
				if (py_isstr(r)) {
					return NkValue::Text(py_tostr(r));
				}
				if (py_istype(r, tp_vec2)) {
					const c11_vec2 p = py_tovec2(r);
					return NkValue::Vec2(static_cast<float64>(p.x), static_cast<float64>(p.y));
				}
				return NkValue();
			}

			/// Les contre-épreuves (NK_WS_MUTATION), lues une fois : 1 = sc6_py_pile (une erreur d'appel ne ramène plus
			/// la pile à sa hauteur) ; 2 = sc6_py_vm (un appel ne rend plus la machine courante à l'appelant).
			int MutationPy() noexcept {
				static int read = -1;
				if (read < 0) {
					read = 0;
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *const names[] = {"sc6_py_pile", "sc6_py_vm"};
					for (int k = 0; k < 2 && m != nullptr; ++k) {
						uint32 i = 0u;
						for (; m[i] != '\0' && m[i] == names[k][i]; ++i) {
						}
						read = (m[i] == '\0' && names[k][i] == '\0') ? k + 1 : read;
					}
				}
				return read;
			}

			bool MutationStack() noexcept {
				return MutationPy() == 1;
			}

			/// La machine courante de PocketPy, rendue à la sortie d'un appel : une native de la machine A qui appelle
			/// la machine B (réentrance entre deux machines) retrouve A en revenant, et le script de A continue sur A.
			struct NkVmGuard {
					int before = 0;

					NkVmGuard() noexcept : before(py_currentvm()) {
					}

					~NkVmGuard() noexcept {
						if (MutationPy() != 2 && py_currentvm() != before) {
							py_switchvm(before);
						}
					}

					NkVmGuard(const NkVmGuard &) = delete;
					NkVmGuard &operator=(const NkVmGuard &) = delete;
			};

			/// __new__(cls, ...) de la classe de base `Script` : un objet à dictionnaire du type
			/// demandé. Un type créé en C n'a pas droit à object.__new__ (py_object.c, « is not safe ») : sans lui,
			/// AUCUNE classe de script ne naissait (le premier banc l'a montré, 03:08) ; Noge fait de même (PyNouveau).
			bool NewScript(int argc, py_StackRef argv) {
				if (argc < 1 || !py_istype(py_arg(0), tp_type)) {
					return py_exception(tp_TypeError, "__new__ attend une classe");
				}
				(void)py_newobject(py_retval(), py_totype(py_arg(0)), -1, 0);
				return true;
			}

			class NkPocketPyMachine;
			bool CallNative(uint32 index, int argc, py_StackRef argv) noexcept;

			/// Une native PocketPy n'a pas de donnée : une fonction par indice (patron), qui passe son indice.
			template <uint32 K> bool NativePy(int argc, py_StackRef argv) {
				return CallNative(K, argc, argv);
			}

			template <uint32 N> struct NkPyNativeTable {
					static void Fill(py_CFunction *t) noexcept {
						t[N - 1u] = &NativePy<N - 1u>;
						NkPyNativeTable<N - 1u>::Fill(t);
					}
			};

			template <> struct NkPyNativeTable<0u> {
					static void Fill(py_CFunction *) noexcept {
					}
			};

			class NkPocketPyMachine final : public NkScriptMachine {
				public:
					NkPocketPyMachine() noexcept {
						mSlot = NkPyTakeSlot(this, kPyMachineKind);
						if (mSlot == 0) {
							SetError("plus de machine PocketPy libre (15 au plus par processus)");
							return;
						}
						NkVmGuard guard; // la machine courante de l'appelant, rendue
						py_switchvm(mSlot);
						py_GlobalRef m = py_newmodule("_nkmachine");
						py_TValue alive;
						py_newdict(&alive);
						py_setdict(m, py_name("vivants"), &alive);
						mBase = py_peek(0);
					}

					~NkPocketPyMachine() noexcept override {
						if (mSlot > 0) {
							// l'appelant retrouve sa machine courante, sauf si c'était celle-ci :
							// 0.
							const int before = py_currentvm();
							Enable();
							py_resetvm(); // la machine, propre, pour le suivant
							py_switchvm(before != mSlot ? before : 0);
							NkPyReleaseSlot(mSlot);
							mSlot = 0;
						}
					}

					const char *Language() const noexcept override {
						return "py";
					}

					bool IsReady() const noexcept override {
						return mSlot > 0;
					}

					bool SetNatives(const char *module, const char *declare, const NkNative *natives,
									uint32 count) noexcept override {
						if (mSlot <= 0 || module == nullptr) {
							return false;
						}
						if (!AcceptNatives(module, natives, count, mNativeCount)) {
							return false; // (07/12/2026) le plafond, nomme (LastError)
						}
						NkVmGuard guard;
						Enable();
						py_GlobalRef m = py_getmodule(module);
						if (m == nullptr) {
							m = py_newmodule(module);
						}
						py_CFunction table[kMaxNatives] = {};
						NkPyNativeTable<kMaxNatives>::Fill(table);
						for (uint32 i = 0u; i < count && mNativeCount < kMaxNatives; ++i) {
							if (natives[i].name == nullptr || natives[i].function == nullptr) {
								continue;
							}
							mNatives[mNativeCount] = natives[i];
							py_bindfunc(m, natives[i].name, table[mNativeCount]);
							++mNativeCount;
						}
						if (declare != nullptr) {
							const py_Type t = py_newtype(declare, tp_object, m, nullptr);
							py_bindmagic(t, py_name("__new__"), &NewScript); //
							py_setdict(m, py_name(declare), py_tpobject(t));
						}
						py_setglobal(py_name(module), m);
						return true;
					}

					bool Load(const char *nameSection, const char *source) noexcept override {
						mError[0] = '\0';
						if (mSlot <= 0 || source == nullptr) {
							SetError("machine PocketPy absente ou source nulle");
							return false;
						}
						NkVmGuard guard;
						Enable();
						py_StackRef p0 = py_peek(0);
						if (!py_exec(source, nameSection != nullptr ? nameSection : "script", EXEC_MODE, nullptr)) {
							RecordException();
							py_clearexc(p0);
							return false;
						}
						return true;
					}

					bool HasClass(const char *className) const noexcept override {
						if (mSlot <= 0 || className == nullptr) {
							return false;
						}
						NkVmGuard guard;
						Enable();
						py_ItemRef x = py_getglobal(py_name(className));
						return x != nullptr && py_istype(x, tp_type);
					}

					void *Create(const char *className) noexcept override {
						if (mSlot <= 0 || className == nullptr) {
							return nullptr;
						}
						NkVmGuard guard;
						Enable();
						py_ItemRef x = py_getglobal(py_name(className));
						if (x == nullptr || !py_istype(x, tp_type)) {
							SetError("classe Python inconnue (class Nom(Unkeny.Script) la déclare)");
							return nullptr;
						}
						py_StackRef p0 = py_peek(0);
						if (!py_tpcall(py_totype(x), 0, nullptr)) {
							RecordException();
							py_clearexc(p0);
							return nullptr;
						}
						py_StackRef t = py_pushtmp();
						py_assign(t, py_retval());
						const int64 key = mNextKey++;
						const bool ok = py_dict_setitem_by_int(Alive(), key, t);
						py_pop();
						if (!ok) {
							RecordException();
							py_clearexc(p0);
							return nullptr;
						}
						return reinterpret_cast<void *>(static_cast<uintptr>(key));
					}

					void Release(void *instance) noexcept override {
						if (mSlot <= 0 || instance == nullptr) {
							return;
						}
						NkVmGuard guard;
						Enable();
						py_StackRef p0 = py_peek(0);
						if (py_dict_delitem_by_int(Alive(), static_cast<py_i64>(reinterpret_cast<uintptr>(instance))) <
							0) {
							py_clearexc(p0);
						}
					}

					NkCallResult Call(void *instance, const char *method, const NkValue *args,
									  uint32 count) noexcept override {
						return CallInternal(instance, method, args, count, nullptr);
					}

					/// (10/12/2026) La valeur rendue : py_retval() après l'appel (None :
					/// NK_ValueKind_None).
					NkCallResult CallWithValue(void *instance, const char *method, const NkValue *args, uint32 count,
											   NkValue &output) noexcept override {
						output = NkValue();
						return CallInternal(instance, method, args, count, &output);
					}

					/// Le corps de Call (inchangé), et `output` : nul, rien n'est lu (comme avant).
					NkCallResult CallInternal(void *instance, const char *method, const NkValue *args, uint32 count,
											  NkValue *output) noexcept {
						if (mSlot <= 0 || instance == nullptr || method == nullptr) {
							return NkCallResult::NK_CallResult_Missing;
						}
						NkVmGuard guard;
						Enable();
						py_StackRef p0 = py_peek(0);
						py_StackRef o = py_pushtmp();
						if (py_dict_getitem_by_int(Alive(), static_cast<py_i64>(reinterpret_cast<uintptr>(instance))) !=
							1) {
							py_clearexc(p0);
							return NkCallResult::NK_CallResult_Missing;
						}
						py_assign(o, py_retval());
						py_ItemRef fn = py_tpfindname(py_typeof(o), py_name(method));
						if (fn == nullptr) {
							py_clearexc(p0);
							return NkCallResult::NK_CallResult_Missing;
						}
						// seulement les valeurs que la méthode déclare : Python refuse le surplus
						// (« takes 2 positional arguments but 10 were given »), Lua l'ignore ; même règle pour les
						// deux.
						const uint32 n = AcceptedArgs(py_typeof(o), py_name(method), fn, count);
						if (!py_getattr(o, py_name(method))) {
							RecordException();
							py_clearexc(p0);
							return NkCallResult::NK_CallResult_Error;
						}
						py_StackRef f = py_pushtmp();
						py_assign(f, py_retval());
						py_StackRef a0 = nullptr;
						for (uint32 i = 0u; i < n; ++i) {
							py_StackRef a = py_pushtmp();
							if (i == 0u) {
								a0 = a;
							}
							Push(a, args[i]);
						}
						if (!py_call(f, static_cast<int>(n), a0)) {
							RecordException();
							py_clearexc(MutationStack() ? nullptr : p0);
							return NkCallResult::NK_CallResult_Error;
						}
						if (output != nullptr) {
							*output = KeepReturnedValue(
								Read(py_retval())); // copié avant que la pile ne revienne
						}
						py_clearexc(p0); // aucune exception : ramène la pile à p0 (o, f et les arguments)
						return NkCallResult::NK_CallResult_Done;
					}

					/// Une native appelée par le script (CallNative).
					bool Native(uint32 k, int argc, py_StackRef argv) noexcept {
						if (k >= mNativeCount) {
							return py_exception(tp_RuntimeError, "native inconnue");
						}
						static constexpr uint32 kMaxArgs = 16u;
						NkValue vals[kMaxArgs];
						const uint32 count =
							argc < 0 ? 0u
									 : (static_cast<uint32>(argc) < kMaxArgs ? static_cast<uint32>(argc) : kMaxArgs);
						for (uint32 i = 0u; i < count; ++i) {
							vals[i] = Read(py_arg(i));
						}
						NkValue r;
						const NkNative &f = mNatives[k];
						if (!f.function(f.data, vals, count, r)) {
							return py_exception(tp_RuntimeError, "%s : %s", f.name,
												r.text != nullptr ? r.text : "refus");
						}
						Push(py_retval(), r);
						return true;
					}

					/// La hauteur de la pile depuis la naissance de la machine (NkPyStackHeight).
					int64 StackHeight() const noexcept {
						if (mSlot <= 0 || mBase == nullptr) {
							return -1;
						}
						NkVmGuard guard;
						Enable();
						return static_cast<int64>(py_peek(0) - mBase);
					}

				private:
					/// Combien de valeurs passer à la méthode `nom` du type `t` : au plus ce
					/// qu'elle déclare après self (sans limite avec *args). Lu une fois par (type, nom), puis gardé :
					/// un rechargement crée un type neuf, donc une ligne neuve.
					uint32 AcceptedArgs(py_Type t, py_Name name, py_Ref fn, uint32 count) noexcept {
						int32 max = -2;
						for (uint32 i = 0u; i < mArityCount && max == -2; ++i) {
							max = (mArities[i].type == t && mArities[i].name == name) ? mArities[i].max : -2;
						}
						if (max == -2) {
							max = Arity(fn);
							if (mArityCount < kMaxArities) {
								mArities[mArityCount].type = t;
								mArities[mArityCount].name = name;
								mArities[mArityCount].max = max;
								++mArityCount;
							}
						}
						return (max < 0 || static_cast<uint32>(max) >= count) ? count : static_cast<uint32>(max);
					}

					/// Les valeurs qu'une fonction Python accepte en position, self ôté ; -1 : sans limite (*args), ou
					/// pas une fonction Python (on passe tout). Par inspect._signature_data, présent dans toute
					/// machine.
					static int32 Arity(py_Ref fn) noexcept {
						if (fn == nullptr || !py_istype(fn, tp_function)) {
							return -1;
						}
						py_GlobalRef insp = py_getmodule("inspect");
						py_ItemRef sd = insp != nullptr ? py_getdict(insp, py_name("_signature_data")) : nullptr;
						if (sd == nullptr) {
							return -1;
						}
						py_StackRef p0 = py_peek(0);
						py_StackRef a = py_pushtmp();
						py_assign(a, fn);
						if (!py_call(sd, 1, a)) {
							py_clearexc(p0);
							return -1;
						}
						py_StackRef tup = py_pushtmp();
						py_assign(tup, py_retval());
						int32 positions = 0;
						bool star = false;
						const int count = py_istype(tup, tp_tuple) ? py_tuple_len(tup) : 0;
						for (int i = 0; i < count; ++i) {
							py_Ref e = py_tuple_getitem(tup, i);
							const py_i64 kind =
								(py_istype(e, tp_tuple) && py_tuple_len(e) > 1) ? py_toint(py_tuple_getitem(e, 1)) : 0;
							positions += kind == 1 ? 1 : 0;
							star = star || kind == 2;
						}
						py_clearexc(p0); // aucune exception : ramène la pile (a, tup)
						return star ? -1 : (positions > 0 ? positions - 1 : 0);
					}

					void Enable() const noexcept {
						if (mSlot > 0 && py_currentvm() != mSlot) {
							py_switchvm(mSlot);
						}
					}

					void RecordException() noexcept {
						char *m = py_formatexc();
						CopyP(mError, kErrorSize, m != nullptr ? m : "exception Python");
						if (m != nullptr) {
							py_free(m);
						}
					}

					int mSlot = 0;
					py_StackRef mBase = nullptr;
					int64 mNextKey = 1;
					NkNative mNatives[kMaxNatives];
					uint32 mNativeCount = 0u;

					struct KnownArity {
							py_Type type = 0;
							py_Name name = nullptr;
							int32 max = -1;
					};

					static constexpr uint32 kMaxArities = 128u;
					KnownArity mArities[kMaxArities];
					uint32 mArityCount = 0u;
			};

			bool CallNative(uint32 index, int argc, py_StackRef argv) noexcept {
				NkPocketPyMachine *m = static_cast<NkPocketPyMachine *>(NkPyOwner(py_currentvm(), kPyMachineKind));
				if (m == nullptr) {
					return py_exception(tp_RuntimeError, "native appelée hors de sa machine");
				}
				return m->Native(index, argc, argv);
			}

		} // namespace

		NkScriptMachine *NkCreatePocketPyMachine() noexcept {
			return new NkPocketPyMachine();
		}

		int64 NkPyStackHeight(NkScriptMachine *machine) noexcept {
			if (machine == nullptr) {
				return -1;
			}
			const char *l = machine->Language();
			if (l == nullptr || l[0] != 'p' || l[1] != 'y' || l[2] != '\0') {
				return -1;
			}
			return static_cast<NkPocketPyMachine *>(machine)->StackHeight();
		}

	} // namespace scripting
} // namespace nkentseu
