// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkMachinePocketPy : voir NkMachinePocketPy.h. PocketPy reste tiers (Externals/Libs/NKPocketPy).
#include "NKScripting/Python/NkMachinePocketPy.h"

#include "NKPlatform/NkEnv.h" // (02/12/2026, scripts-communs-6) la contre-épreuve sc6_py_pile

#include <pocketpy.h>

// (02/12/2026, scripts-communs-6) Le brouillon (scripts-communs-2, vérifié contre l'API 2.2.0 par scripts-communs-5)
// devient la source : NkCreerMachine(« py ») rend cette machine. Ajouts : NkPyHauteurPile (la pile revient à sa
// hauteur après chaque appel, même en erreur : un banc le mesure) et sa contre-épreuve.

namespace nkentseu {
	namespace scripting {

		// ── Les places, déplacées de NkHotePocketPy.cpp (Noge, scripts-2 : gInitialise, gHotes[16]) ────────────────
		namespace {
			struct PlacePy {
					void *proprietaire = nullptr;
					uint32 genre = 0u;
			};
			bool gPyInitialise = false;
			PlacePy gPlacesPy[kPyPlaces] = {};

			/// (02/12/2026, scripts-communs-8) Contre-épreuve NK_WS_MUTATION=sc8_py_place, lue une fois : une place est
			/// notée au genre de la machine commune, quel que soit le demandeur (un hôte de Noge ne se retrouve plus).
			bool MutationGenrePlace() noexcept {
				static int lu = -1;
				if (lu < 0) {
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *const nom = "sc8_py_place";
					uint32 i = 0u;
					for (; m != nullptr && m[i] != '\0' && m[i] == nom[i]; ++i) {
					}
					lu = (m != nullptr && m[i] == '\0' && nom[i] == '\0') ? 1 : 0;
				}
				return lu == 1;
			}
		} // namespace

		int NkPyPrendrePlace(void *proprietaire, uint32 genre) noexcept {
			if (proprietaire == nullptr) {
				return 0;
			}
			if (!gPyInitialise) {
				py_initialize();
				gPyInitialise = true;
			}
			for (int i = 1; i < kPyPlaces; ++i) {
				if (gPlacesPy[i].proprietaire == nullptr) {
					gPlacesPy[i].proprietaire = proprietaire;
					gPlacesPy[i].genre = MutationGenrePlace() ? kPyGenreMachine : genre;
					return i;
				}
			}
			return 0;
		}

		void NkPyRendrePlace(int place) noexcept {
			if (place > 0 && place < kPyPlaces) {
				gPlacesPy[place].proprietaire = nullptr;
				gPlacesPy[place].genre = 0u;
			}
		}

		void *NkPyProprietaire(int place, uint32 genre) noexcept {
			if (place <= 0 || place >= kPyPlaces || gPlacesPy[place].genre != genre) {
				return nullptr;
			}
			return gPlacesPy[place].proprietaire;
		}

		// ── La machine ───────────────────────────────────────────────────────────────────────────────────────────
		namespace {

			void CopierP(char *dst, uint32 taille, const char *src) noexcept {
				if (dst == nullptr || taille == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < taille; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}

			/// Le dictionnaire des instances vivantes (clé entière -> objet), dans le module `_nkmachine`.
			py_Ref Vivants() noexcept {
				py_GlobalRef m = py_getmodule("_nkmachine");
				return m != nullptr ? py_getdict(m, py_name("vivants")) : nullptr;
			}

			void Pousser(py_OutRef out, const NkValeur &v) noexcept {
				switch (v.genre) {
					case NkGenreValeur::NK_REEL:
						py_newfloat(out, static_cast<py_f64>(v.x));
						break;
					case NkGenreValeur::NK_ENTIER:
						py_newint(out, static_cast<py_i64>(v.x));
						break;
					case NkGenreValeur::NK_BOOLEEN:
						py_newbool(out, v.x != 0.0);
						break;
					case NkGenreValeur::NK_TEXTE:
						py_newstr(out, v.texte != nullptr ? v.texte : "");
						break;
					case NkGenreValeur::NK_ENTITE:
						py_newint(out, static_cast<py_i64>(v.entite));
						break;
					case NkGenreValeur::NK_VEC2: {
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

			NkValeur Lire(py_Ref r) noexcept {
				if (py_isbool(r)) {
					return NkValeur::Booleen(py_tobool(r));
				}
				if (py_isint(r)) {
					return NkValeur::Entier(static_cast<int64>(py_toint(r)));
				}
				if (py_isfloat(r)) {
					return NkValeur::Reel(static_cast<float64>(py_tofloat(r)));
				}
				if (py_isstr(r)) {
					return NkValeur::Texte(py_tostr(r));
				}
				if (py_istype(r, tp_vec2)) {
					const c11_vec2 p = py_tovec2(r);
					return NkValeur::Vec2(static_cast<float64>(p.x), static_cast<float64>(p.y));
				}
				return NkValeur();
			}

			/// Les contre-épreuves (NK_WS_MUTATION), lues une fois : 1 = sc6_py_pile (une erreur d'appel ne ramène plus la
			/// pile à sa hauteur) ; 2 = sc6_py_vm (un appel ne rend plus la machine courante à l'appelant).
			int MutationPy() noexcept {
				static int lu = -1;
				if (lu < 0) {
					lu = 0;
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *const noms[] = {"sc6_py_pile", "sc6_py_vm"};
					for (int k = 0; k < 2 && m != nullptr; ++k) {
						uint32 i = 0u;
						for (; m[i] != '\0' && m[i] == noms[k][i]; ++i) {
						}
						lu = (m[i] == '\0' && noms[k][i] == '\0') ? k + 1 : lu;
					}
				}
				return lu;
			}
			bool MutationPile() noexcept {
				return MutationPy() == 1;
			}

			/// La machine courante de PocketPy, rendue à la sortie d'un appel : une native de la machine A qui appelle la
			/// machine B (réentrance entre deux machines) retrouve A en revenant, et le script de A continue sur A.
			struct GardeVm {
					int avant = 0;
					GardeVm() noexcept : avant(py_currentvm()) {
					}
					~GardeVm() noexcept {
						if (MutationPy() != 2 && py_currentvm() != avant) {
							py_switchvm(avant);
						}
					}
					GardeVm(const GardeVm &) = delete;
					GardeVm &operator=(const GardeVm &) = delete;
			};

			/// (scripts-communs-6) __new__(cls, ...) de la classe de base `Script` : un objet à dictionnaire du type
			/// demandé. Un type créé en C n'a pas droit à object.__new__ (py_object.c, « is not safe ») : sans lui, AUCUNE
			/// classe de script ne naissait (le premier banc l'a montré, 03:08) ; Noge fait de même (PyNouveau).
			bool NouveauScript(int argc, py_StackRef argv) {
				if (argc < 1 || !py_istype(py_arg(0), tp_type)) {
					return py_exception(tp_TypeError, "__new__ attend une classe");
				}
				(void)py_newobject(py_retval(), py_totype(py_arg(0)), -1, 0);
				return true;
			}

			class NkMachinePocketPy;
			bool AppelNative(uint32 indice, int argc, py_StackRef argv) noexcept;

			/// Une native PocketPy n'a pas de donnée : une fonction par indice (patron), qui passe son indice.
			template <uint32 K>
			bool NativePy(int argc, py_StackRef argv) {
				return AppelNative(K, argc, argv);
			}
			template <uint32 N>
			struct TableNativesPy {
					static void Remplir(py_CFunction *t) noexcept {
						t[N - 1u] = &NativePy<N - 1u>;
						TableNativesPy<N - 1u>::Remplir(t);
					}
			};
			template <>
			struct TableNativesPy<0u> {
					static void Remplir(py_CFunction *) noexcept {
					}
			};

			class NkMachinePocketPy final : public NkMachineScript {
				public:
					NkMachinePocketPy() noexcept {
						mPlace = NkPyPrendrePlace(this, kPyGenreMachine);
						if (mPlace == 0) {
							NoterErreur("plus de machine PocketPy libre (15 au plus par processus)");
							return;
						}
						GardeVm garde; // (scripts-communs-6) la machine courante de l'appelant, rendue
						py_switchvm(mPlace);
						py_GlobalRef m = py_newmodule("_nkmachine");
						py_TValue vivants;
						py_newdict(&vivants);
						py_setdict(m, py_name("vivants"), &vivants);
						mBase = py_peek(0);
					}
					~NkMachinePocketPy() noexcept override {
						if (mPlace > 0) {
							// (scripts-communs-6) l'appelant retrouve sa machine courante, sauf si c'était celle-ci : 0.
							const int avant = py_currentvm();
							Activer();
							py_resetvm(); // la machine, propre, pour le suivant
							py_switchvm(avant != mPlace ? avant : 0);
							NkPyRendrePlace(mPlace);
							mPlace = 0;
						}
					}

					const char *Langage() const noexcept override {
						return "py";
					}
					bool Prete() const noexcept override {
						return mPlace > 0;
					}

					bool PoserNatives(const char *module, const char *declarer, const NkNative *natives,
									  uint32 nombre) noexcept override {
						if (mPlace <= 0 || module == nullptr) {
							return false;
						}
						if (!AccepterNatives(module, natives, nombre, mNbNatives)) {
							return false; // (07/12/2026, ukblob-langages-8) le plafond, nomme (DerniereErreur)
						}
						GardeVm garde;
						Activer();
						py_GlobalRef m = py_getmodule(module);
						if (m == nullptr) {
							m = py_newmodule(module);
						}
						py_CFunction table[kMaxNatives] = {};
						TableNativesPy<kMaxNatives>::Remplir(table);
						for (uint32 i = 0u; i < nombre && mNbNatives < kMaxNatives; ++i) {
							if (natives[i].nom == nullptr || natives[i].fonction == nullptr) {
								continue;
							}
							mNatives[mNbNatives] = natives[i];
							py_bindfunc(m, natives[i].nom, table[mNbNatives]);
							++mNbNatives;
						}
						if (declarer != nullptr) {
							const py_Type t = py_newtype(declarer, tp_object, m, nullptr);
							py_bindmagic(t, py_name("__new__"), &NouveauScript); // (scripts-communs-6)
							py_setdict(m, py_name(declarer), py_tpobject(t));
						}
						py_setglobal(py_name(module), m);
						return true;
					}

					bool Charger(const char *nomSection, const char *source) noexcept override {
						mErreur[0] = '\0';
						if (mPlace <= 0 || source == nullptr) {
							NoterErreur("machine PocketPy absente ou source nulle");
							return false;
						}
						GardeVm garde;
						Activer();
						py_StackRef p0 = py_peek(0);
						if (!py_exec(source, nomSection != nullptr ? nomSection : "script", EXEC_MODE, nullptr)) {
							NoterException();
							py_clearexc(p0);
							return false;
						}
						return true;
					}

					bool ConnaitClasse(const char *classe) const noexcept override {
						if (mPlace <= 0 || classe == nullptr) {
							return false;
						}
						GardeVm garde;
						Activer();
						py_ItemRef x = py_getglobal(py_name(classe));
						return x != nullptr && py_istype(x, tp_type);
					}

					void *Creer(const char *classe) noexcept override {
						if (mPlace <= 0 || classe == nullptr) {
							return nullptr;
						}
						GardeVm garde;
						Activer();
						py_ItemRef x = py_getglobal(py_name(classe));
						if (x == nullptr || !py_istype(x, tp_type)) {
							NoterErreur("classe Python inconnue (class Nom(Unkeny.Script) la déclare)");
							return nullptr;
						}
						py_StackRef p0 = py_peek(0);
						if (!py_tpcall(py_totype(x), 0, nullptr)) {
							NoterException();
							py_clearexc(p0);
							return nullptr;
						}
						py_StackRef t = py_pushtmp();
						py_assign(t, py_retval());
						const int64 cle = mProchaineCle++;
						const bool ok = py_dict_setitem_by_int(Vivants(), cle, t);
						py_pop();
						if (!ok) {
							NoterException();
							py_clearexc(p0);
							return nullptr;
						}
						return reinterpret_cast<void *>(static_cast<uintptr>(cle));
					}

					void Liberer(void *instance) noexcept override {
						if (mPlace <= 0 || instance == nullptr) {
							return;
						}
						GardeVm garde;
						Activer();
						py_StackRef p0 = py_peek(0);
						if (py_dict_delitem_by_int(Vivants(), static_cast<py_i64>(reinterpret_cast<uintptr>(instance))) < 0) {
							py_clearexc(p0);
						}
					}

					NkAppel Appeler(void *instance, const char *methode, const NkValeur *args,
									uint32 nombre) noexcept override {
						return AppelerInterne(instance, methode, args, nombre, nullptr);
					}
					/// (10/12/2026, nkora-lua-7) La valeur rendue : py_retval() après l'appel (None : NK_RIEN).
					NkAppel AppelerAvecValeur(void *instance, const char *methode, const NkValeur *args, uint32 nombre,
											  NkValeur &sortie) noexcept override {
						sortie = NkValeur();
						return AppelerInterne(instance, methode, args, nombre, &sortie);
					}
					/// (nkora-lua-7) Le corps d'Appeler (inchangé), et `sortie` : nul, rien n'est lu (comme avant).
					NkAppel AppelerInterne(void *instance, const char *methode, const NkValeur *args, uint32 nombre,
										   NkValeur *sortie) noexcept {
						if (mPlace <= 0 || instance == nullptr || methode == nullptr) {
							return NkAppel::NK_ABSENTE;
						}
						GardeVm garde;
						Activer();
						py_StackRef p0 = py_peek(0);
						py_StackRef o = py_pushtmp();
						if (py_dict_getitem_by_int(Vivants(), static_cast<py_i64>(reinterpret_cast<uintptr>(instance))) != 1) {
							py_clearexc(p0);
							return NkAppel::NK_ABSENTE;
						}
						py_assign(o, py_retval());
						py_ItemRef fn = py_tpfindname(py_typeof(o), py_name(methode));
						if (fn == nullptr) {
							py_clearexc(p0);
							return NkAppel::NK_ABSENTE;
						}
						// (scripts-communs-6) seulement les valeurs que la méthode déclare : Python refuse le surplus
						// (« takes 2 positional arguments but 10 were given »), Lua l'ignore ; même règle pour les deux.
						const uint32 n = ArgsAcceptes(py_typeof(o), py_name(methode), fn, nombre);
						if (!py_getattr(o, py_name(methode))) {
							NoterException();
							py_clearexc(p0);
							return NkAppel::NK_ERREUR;
						}
						py_StackRef f = py_pushtmp();
						py_assign(f, py_retval());
						py_StackRef a0 = nullptr;
						for (uint32 i = 0u; i < n; ++i) {
							py_StackRef a = py_pushtmp();
							if (i == 0u) {
								a0 = a;
							}
							Pousser(a, args[i]);
						}
						if (!py_call(f, static_cast<int>(n), a0)) {
							NoterException();
							py_clearexc(MutationPile() ? nullptr : p0);
							return NkAppel::NK_ERREUR;
						}
						if (sortie != nullptr) {
							*sortie = GarderRendu(Lire(py_retval())); // (nkora-lua-7) copié avant que la pile ne revienne
						}
						py_clearexc(p0); // aucune exception : ramène la pile à p0 (o, f et les arguments)
						return NkAppel::NK_FAITE;
					}

					/// Une native appelée par le script (AppelNative).
					bool Native(uint32 k, int argc, py_StackRef argv) noexcept {
						if (k >= mNbNatives) {
							return py_exception(tp_RuntimeError, "native inconnue");
						}
						static constexpr uint32 kMaxArgs = 16u;
						NkValeur vals[kMaxArgs];
						const uint32 nb = argc < 0 ? 0u : (static_cast<uint32>(argc) < kMaxArgs ? static_cast<uint32>(argc) : kMaxArgs);
						for (uint32 i = 0u; i < nb; ++i) {
							vals[i] = Lire(py_arg(i));
						}
						NkValeur r;
						const NkNative &f = mNatives[k];
						if (!f.fonction(f.donnees, vals, nb, r)) {
							return py_exception(tp_RuntimeError, "%s : %s", f.nom, r.texte != nullptr ? r.texte : "refus");
						}
						Pousser(py_retval(), r);
						return true;
					}

					/// La hauteur de la pile depuis la naissance de la machine (NkPyHauteurPile).
					int64 HauteurPile() const noexcept {
						if (mPlace <= 0 || mBase == nullptr) {
							return -1;
						}
						GardeVm garde;
						Activer();
						return static_cast<int64>(py_peek(0) - mBase);
					}

				private:
					/// (scripts-communs-6) Combien de valeurs passer à la méthode `nom` du type `t` : au plus ce qu'elle
					/// déclare après self (sans limite avec *args). Lu une fois par (type, nom), puis gardé : un
					/// rechargement crée un type neuf, donc une ligne neuve.
					uint32 ArgsAcceptes(py_Type t, py_Name nom, py_Ref fn, uint32 nombre) noexcept {
						int32 max = -2;
						for (uint32 i = 0u; i < mNbArites && max == -2; ++i) {
							max = (mArites[i].type == t && mArites[i].nom == nom) ? mArites[i].max : -2;
						}
						if (max == -2) {
							max = Arite(fn);
							if (mNbArites < kMaxArites) {
								mArites[mNbArites].type = t;
								mArites[mNbArites].nom = nom;
								mArites[mNbArites].max = max;
								++mNbArites;
							}
						}
						return (max < 0 || static_cast<uint32>(max) >= nombre) ? nombre : static_cast<uint32>(max);
					}
					/// Les valeurs qu'une fonction Python accepte en position, self ôté ; -1 : sans limite (*args), ou
					/// pas une fonction Python (on passe tout). Par inspect._signature_data, présent dans toute machine.
					static int32 Arite(py_Ref fn) noexcept {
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
						bool etoile = false;
						const int nb = py_istype(tup, tp_tuple) ? py_tuple_len(tup) : 0;
						for (int i = 0; i < nb; ++i) {
							py_Ref e = py_tuple_getitem(tup, i);
							const py_i64 genre = (py_istype(e, tp_tuple) && py_tuple_len(e) > 1) ? py_toint(py_tuple_getitem(e, 1)) : 0;
							positions += genre == 1 ? 1 : 0;
							etoile = etoile || genre == 2;
						}
						py_clearexc(p0); // aucune exception : ramène la pile (a, tup)
						return etoile ? -1 : (positions > 0 ? positions - 1 : 0);
					}

					void Activer() const noexcept {
						if (mPlace > 0 && py_currentvm() != mPlace) {
							py_switchvm(mPlace);
						}
					}
					void NoterException() noexcept {
						char *m = py_formatexc();
						CopierP(mErreur, kTailleErreur, m != nullptr ? m : "exception Python");
						if (m != nullptr) {
							py_free(m);
						}
					}

					int mPlace = 0;
					py_StackRef mBase = nullptr;
					int64 mProchaineCle = 1;
					NkNative mNatives[kMaxNatives];
					uint32 mNbNatives = 0u;
					struct AriteConnue {
							py_Type type = 0;
							py_Name nom = nullptr;
							int32 max = -1;
					};
					static constexpr uint32 kMaxArites = 128u;
					AriteConnue mArites[kMaxArites];
					uint32 mNbArites = 0u;
			};

			bool AppelNative(uint32 indice, int argc, py_StackRef argv) noexcept {
				NkMachinePocketPy *m = static_cast<NkMachinePocketPy *>(NkPyProprietaire(py_currentvm(), kPyGenreMachine));
				if (m == nullptr) {
					return py_exception(tp_RuntimeError, "native appelée hors de sa machine");
				}
				return m->Native(indice, argc, argv);
			}

		} // namespace

		NkMachineScript *NkCreerMachinePocketPy() noexcept {
			return new NkMachinePocketPy();
		}

		int64 NkPyHauteurPile(NkMachineScript *machine) noexcept {
			if (machine == nullptr) {
				return -1;
			}
			const char *l = machine->Langage();
			if (l == nullptr || l[0] != 'p' || l[1] != 'y' || l[2] != '\0') {
				return -1;
			}
			return static_cast<NkMachinePocketPy *>(machine)->HauteurPile();
		}

	} // namespace scripting
} // namespace nkentseu
