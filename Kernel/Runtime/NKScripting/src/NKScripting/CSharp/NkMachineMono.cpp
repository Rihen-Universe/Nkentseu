// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkMachineMono : voir NkMachineMono.h. Mono reste tiers et HORS du dépôt : ouvert à l'exécution, jamais lié.
#include "NKScripting/CSharp/NkMachineMono.h"

#include "NKContainers/Sequential/NkVector.h" // (02/12/2026, scripts-communs-6) les cases des instances
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"

#if defined(_WIN32)
#include <windows.h>
#endif
// (02/12/2026, csharp-mobile-web-2) Android : libmonosgen-2.0.so s'ouvre par dlopen, comme LoadLibrary sous Windows.
#if defined(__ANDROID__)
#include <dlfcn.h>
#endif

namespace nkentseu {
	namespace scripting {

		// (02/12/2026, scripts-communs-8) Le dossier de Mono POSÉ par le jeu (NkMonoPoserDossier), lu avant tout autre.
		namespace {
			char gMonoDossierPose[260] = {};

			// ── (02/12/2026, csharp-mobile-web-2) LA PRÉCOMPILATION : le nom d'une bibliothèque par son empreinte ──────
			// Sous Windows, l'export range chaque bibliothèque compilée sous « base_EMPREINTE.dll » (dossier posé par
			// NkMonoPoserSortiePrecompilee, ou NK_MONO_SORTIE_PRECOMPILEE) ; sur Android, la machine calcule le même nom
			// et charge ce fichier. Le même code des deux côtés : c'est lui qui garantit le même nom.
			char gSortiePrecompilee[260] = {};

			// ── (03/12/2026, csharp-mobile-web-4) LES EMPREINTES DE MONO POUR ANDROID ───────────────────────────────────
			// Le Mono officiel de .NET 10.0.15 (paquets NuGet Microsoft.NETCore.App.Runtime.Mono.android-arm64 et -x64,
			// SHA-512 vérifié contre le catalogue NuGet, licence MIT) : la taille et l'empreinte FNV-1a 64 du CONTENU de
			// chaque fichier, par ABI (Tests/agents_14-10/csharp_mw/mw4/empreintes.py). L'export refuse un Mono dont un
			// fichier diffère ; le joueur Android recopie un fichier interne qui n'a pas cette empreinte. Un autre Mono est
			// une autre version : un autre dossier (mono-android/<version>) et cette table refaite.
			struct NkEmpreinteMono {
				const char *abi;
				const char *fichier;
				uint64 octets;
				uint64 fnv;
			};
			const NkEmpreinteMono kEmpreintesMonoAndroid[] = {
				{"arm64-v8a", "libmonosgen-2.0.so", 3123640ull, 0xa28bac472330f863ull},
				{"arm64-v8a", "libSystem.Native.so", 104408ull, 0x4842b26aa993af8full},
				{"arm64-v8a", "System.Private.CoreLib.dll", 5000528ull, 0xde7d00bc251f70b6ull},
				{"arm64-v8a", "mscorlib.dll", 59688ull, 0x9e8e2c7a854d4c0eull},
				{"arm64-v8a", "System.Runtime.dll", 44840ull, 0x39156106e086a0a6ull},
				{"x86_64", "libmonosgen-2.0.so", 3290280ull, 0x3a7cb004b0478807ull},
				{"x86_64", "libSystem.Native.so", 102800ull, 0x6dbe1bd6432385f2ull},
				{"x86_64", "System.Private.CoreLib.dll", 4965160ull, 0xcfe4067860d5ac9eull},
				{"x86_64", "mscorlib.dll", 59688ull, 0xb1e987aee1623354ull},
				{"x86_64", "System.Runtime.dll", 44840ull, 0xbbc137741b00e68aull},
			};
			constexpr uint32 kNbEmpreintesMonoAndroid =
				static_cast<uint32>(sizeof(kEmpreintesMonoAndroid) / sizeof(kEmpreintesMonoAndroid[0]));

			bool MemeTexte(const char *a, const char *b) noexcept {
				uint32 i = 0u;
				for (; a != nullptr && b != nullptr && a[i] != '\0' && a[i] == b[i]; ++i) {
				}
				return a != nullptr && b != nullptr && a[i] == b[i];
			}

			/// Vrai si NK_WS_MUTATION vaut exactement `a` (les contre-épreuves de csharp-mobile-web-4, toutes plateformes).
			bool MutationCmw4(const char *a) noexcept {
				return MemeTexte(env::GetEnvVar("NK_WS_MUTATION"), a);
			}

			/// FNV-1a 64 de TOUS les octets (le contenu d'un fichier binaire ; FnvAjouter, plus bas, saute les « \r »).
			uint64 FnvDesOctets(const NkVector<nk_uint8> &o) noexcept {
				uint64 h = 14695981039346656037ull;
				const nk_uint8 *p = o.Data();
				for (usize i = 0u; i < o.Size(); ++i) {
					h ^= static_cast<uint64>(p[i]);
					h *= 1099511628211ull;
				}
				return h;
			}

			/// 16 chiffres hexadécimaux.
			NkString Hex16(uint64 h) noexcept {
				const char *const chiffres = "0123456789abcdef";
				char hex[17];
				for (uint32 i = 0u; i < 16u; ++i) {
					hex[i] = chiffres[(h >> (60u - 4u * i)) & 0xFull];
				}
				hex[16] = '\0';
				return NkString(hex);
			}

			void CopierTexte(char *dst, uint32 taille, const char *src) noexcept {
				if (dst == nullptr || taille == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < taille; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}
#if defined(_WIN32) || defined(__ANDROID__) // ailleurs, rien ne s'en sert (zéro avertissement)
			/// Les classes parentes référencées par une bibliothèque, au plus (le compilateur et l'empreinte en tiennent
			/// compte autant).
			constexpr uint32 kMaxAutresCs = 8u;

			bool MutationNommee(const char *a) noexcept {
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				uint32 i = 0u;
				for (; m != nullptr && m[i] != '\0' && m[i] == a[i]; ++i) {
				}
				return m != nullptr && m[i] == '\0' && a[i] == '\0';
			}

			/// Le nom d'une bibliothèque sans son dossier ni « .dll » (« C:\c\NkPont_0a1b.dll » -> « NkPont_0a1b »).
			NkString NomDeBibliotheque(const char *chemin) noexcept {
				const char *d = chemin != nullptr ? chemin : "";
				for (const char *p = d; *p != '\0'; ++p) {
					if (*p == '/' || *p == '\\') {
						d = p + 1;
					}
				}
				usize n = 0u;
				while (d[n] != '\0') {
					++n;
				}
				if (n >= 4u && d[n - 4u] == '.' && (d[n - 3u] == 'd' || d[n - 3u] == 'D') &&
					(d[n - 2u] == 'l' || d[n - 2u] == 'L') && (d[n - 1u] == 'l' || d[n - 1u] == 'L')) {
					n -= 4u;
				}
				return NkString(d, n);
			}

			/// FNV-1a 64 : ajoute `s` à `h`, sans les retours chariot (un texte lu sous Windows ou sur le téléphone, CRLF
			/// ou LF, donne la même empreinte).
			void FnvAjouter(uint64 &h, const char *s) noexcept {
				for (const char *p = s; p != nullptr && *p != '\0'; ++p) {
					if (*p == '\r') {
						continue;
					}
					h ^= static_cast<uint64>(static_cast<uint8>(*p));
					h *= 1099511628211ull;
				}
			}

			/// Le nom précompilé d'une bibliothèque : « base_EMPREINTE ». EMPREINTE : FNV-1a 64 (16 chiffres
			/// hexadécimaux) du texte compilé, puis, pour chaque bibliothèque référencée (le module des natives, puis
			/// les parentes), « \n » et son nom. Contre-épreuves : NK_WS_MUTATION=cmw2_empreinte_sans_refs (les
			/// références oubliées : un parent changé laisse le nom de l'héritier inchangé) ; cmw2_empreinte_fausse
			/// (un octet de plus : aucun fichier ne correspond plus).
			NkString NomPrecompile(const char *base, const char *source, const char *reference,
								   const NkVector<NkString> *autres) noexcept {
				uint64 h = 14695981039346656037ull;
				FnvAjouter(h, source);
				if (!MutationNommee("cmw2_empreinte_sans_refs")) {
					if (reference != nullptr) {
						FnvAjouter(h, "\n");
						FnvAjouter(h, NomDeBibliotheque(reference).CStr());
					}
					for (usize k = 0u; autres != nullptr && k < autres->Size() && k < kMaxAutresCs; ++k) {
						FnvAjouter(h, "\n");
						FnvAjouter(h, NomDeBibliotheque((*autres)[k].CStr()).CStr());
					}
				}
				if (MutationNommee("cmw2_empreinte_fausse")) {
					FnvAjouter(h, "!");
				}
				const char *const chiffres = "0123456789abcdef";
				char hex[17];
				for (uint32 i = 0u; i < 16u; ++i) {
					hex[i] = chiffres[(h >> (60u - 4u * i)) & 0xFull];
				}
				hex[16] = '\0';
				return NkString::Format("%s_%s", base != nullptr ? base : "script", hex);
			}
#endif
		} // namespace

#if defined(_WIN32) || defined(__ANDROID__) // (csharp-mobile-web-2) avant : #if defined(_WIN32)
		namespace {

			// ── Les types de Mono, opaques (aucun en-tête de Mono n'est lu) ─────────────────────────────────────────
			struct MonoDomain;
			struct MonoAssembly;
			struct MonoImage;
			struct MonoClass;
			struct MonoMethod;
			struct MonoObject;
			struct MonoString;
			struct MonoArray;

			// Les fonctions lues dans mono-2.0-sgen.dll, par leur nom.
#define NK_MONO_FONCTIONS(X)                                                                                           \
	X(void, mono_set_dirs, (const char *, const char *))                                                               \
	X(void, mono_config_parse, (const char *))                                                                         \
	X(MonoDomain *, mono_jit_init, (const char *))                                                                     \
	X(MonoAssembly *, mono_domain_assembly_open, (MonoDomain *, const char *))                                         \
	X(MonoImage *, mono_assembly_get_image, (MonoAssembly *))                                                          \
	X(MonoImage *, mono_get_corlib, ())                                                                                \
	X(MonoClass *, mono_class_from_name, (MonoImage *, const char *, const char *))                                    \
	X(MonoMethod *, mono_class_get_method_from_name, (MonoClass *, const char *, int))                                 \
	X(MonoClass *, mono_get_string_class, ())                                                                          \
	X(MonoObject *, mono_object_new, (MonoDomain *, MonoClass *))                                                      \
	X(MonoObject *, mono_runtime_invoke, (MonoMethod *, void *, void **, MonoObject **))                               \
	X(void *, mono_object_unbox, (MonoObject *))                                                                       \
	X(MonoString *, mono_object_to_string, (MonoObject *, MonoObject **))                                              \
	X(MonoString *, mono_string_new, (MonoDomain *, const char *))                                                     \
	X(char *, mono_string_to_utf8, (MonoString *))                                                                     \
	X(void, mono_free, (void *))                                                                                       \
	X(uint32, mono_gchandle_new, (MonoObject *, int))                                                                  \
	X(MonoObject *, mono_gchandle_get_target, (uint32))                                                                \
	X(void, mono_gchandle_free, (uint32))                                                                              \
	X(void, mono_add_internal_call, (const char *, const void *))                                                      \
	X(MonoArray *, mono_array_new, (MonoDomain *, MonoClass *, uintptr))                                               \
	X(char *, mono_array_addr_with_size, (MonoArray *, int, uintptr))                                                  \
	X(void, mono_gc_wbarrier_set_arrayref, (MonoArray *, void *, MonoObject *))

// (02/12/2026, csharp-mobile-web-2) Le Mono de .NET (Android) : le dossier des assemblages, les propriétés de
// l'exécution (APP_CONTEXT_BASE_DIRECTORY...), et le mode (MONO_AOT_MODE_INTERP_ONLY) avant mono_jit_init.
#define NK_MONO_FONCTIONS_ANDROID(X)                                                                                   \
	X(void, mono_set_assemblies_path, (const char *))                                                                  \
	X(int, monovm_initialize, (int, const char **, const char **))                                                     \
	X(void, mono_jit_set_aot_mode, (int))

			struct FonctionsMono {
#define NK_MONO_CHAMP(r, n, a) r(*n) a = nullptr;
					NK_MONO_FONCTIONS(NK_MONO_CHAMP)
#if defined(__ANDROID__)
					NK_MONO_FONCTIONS_ANDROID(NK_MONO_CHAMP)
#endif
#undef NK_MONO_CHAMP
			};

			FonctionsMono gM;
			bool gMonoTente = false;
			MonoDomain *gDomaine = nullptr;
			char gErreurMono[NkMachineScript::kTailleErreur] = {};
#if !defined(__ANDROID__) // (csharp-mobile-web-2) le compilateur C# et son cache : Windows seulement
			MonoMethod *gCompiler = nullptr;	   // Mono.CSharp.CompilerCallableEntryPoint.InvokeCompiler(string[], TextWriter)
			MonoClass *gEcrivain = nullptr;		   // System.IO.StringWriter
			MonoMethod *gEcrivainNeuf = nullptr;   // son constructeur sans argument
			char gCache[260] = {};
			uint32 gCompilations = 0u;
#else
			// (csharp-mobile-web-2) Android. gActifs : le dossier « mono » des données du jeu (les assets de l'APK, ou le
			// dossier posé) ; gInterne : la copie que Mono lit (/data/data/<paquet>/files/nkmono) ; gRecherche : le même,
			// suivi de « : » (NATIVE_DLL_SEARCH_DIRECTORIES).
			char gActifs[260] = {};
			char gInterne[260] = {};
			char gRecherche[264] = {};
#if defined(__aarch64__)
			constexpr const char *kAbiAndroid = "arm64-v8a";
			constexpr const char *kRidAndroid = "android-arm64";
#elif defined(__x86_64__)
			constexpr const char *kAbiAndroid = "x86_64";
			constexpr const char *kRidAndroid = "android-x64";
#else
			constexpr const char *kAbiAndroid = ""; // une ABI sans Mono livré : refusée en le disant
			constexpr const char *kRidAndroid = "";
#endif
#endif

			void CopierM(char *dst, uint32 taille, const char *src) noexcept {
				if (dst == nullptr || taille == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < taille; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}

			/// Le texte d'un objet de Mono (une exception, un StringWriter), dans `dst`.
			void TexteDe(MonoObject *o, char *dst, uint32 taille) noexcept {
				MonoObject *exc = nullptr;
				MonoString *s = o != nullptr ? gM.mono_object_to_string(o, &exc) : nullptr;
				char *u = s != nullptr ? gM.mono_string_to_utf8(s) : nullptr;
				CopierM(dst, taille, u != nullptr ? u : "exception C# (sans texte)");
				if (u != nullptr) {
					gM.mono_free(u);
				}
			}

#if defined(__ANDROID__)
			/// (02/12/2026, csharp-mobile-web-2) Copie `de` (un fichier des données du jeu : NkFile lit les assets de
			/// l'APK) vers `vers` (le dossier interne, que Mono lit). Une copie de même taille déjà là est gardée (le
			/// nom d'un script porte son empreinte ; les fichiers de Mono changent de taille avec leur version).
			/// Faux si `de` est absent ou vide, ou si l'écriture échoue.
			/// (03/12/2026, csharp-mobile-web-4) Par l'EMPREINTE (NkMonoCopierSiEmpreinteDiffere) : `attendue` est celle de
			/// la table pour un fichier de Mono, 0 pour une bibliothèque précompilée ; `raison` reçoit la cause d'un refus.
			/// Avant :
			///   const nk_int64 n = NkFile::GetFileSize(de); if (n <= 0) { return false; }
			///   if (NkFile::GetFileSize(vers) == n) { return true; }   // la taille SEULE
			///   const NkVector<nk_uint8> octets = NkFile::ReadAllBytes(de);
			///   return static_cast<nk_int64>(octets.Size()) == n && NkFile::WriteAllBytes(vers, octets);
			bool CopierActif(const char *de, const char *vers, uint64 attendue, char *raison, uint32 taille) noexcept {
				return NkMonoCopierSiEmpreinteDiffere(de, vers, attendue, raison, taille);
			}

			/// Le dossier interne de l'application : NK_MONO_DOSSIER_INTERNE (une sonde lancée par adb shell), sinon
			/// /data/data/<paquet>/files/nkmono, le paquet lu dans /proc/self/cmdline (jusqu'à « : ») ; sans paquet
			/// lisible : /data/local/tmp/nkmono.
			void DossierInterne(char *dst, uint32 taille) noexcept {
				const char *v = env::GetEnvVar("NK_MONO_DOSSIER_INTERNE");
				if (v != nullptr && v[0] != '\0') {
					CopierM(dst, taille, v);
					return;
				}
				char paquet[200] = {};
				NkFile f;
				if (f.Open("/proc/self/cmdline", NkFileMode::NK_READ_BINARY)) {
					const usize lu = f.Read(paquet, sizeof(paquet) - 1u);
					f.Close();
					paquet[lu < sizeof(paquet) ? lu : sizeof(paquet) - 1u] = '\0';
				}
				bool valide = paquet[0] != '\0' && paquet[0] != '/' && paquet[0] != '.';
				for (uint32 i = 0u; valide && paquet[i] != '\0'; ++i) {
					if (paquet[i] == ':') {
						paquet[i] = '\0';
						break;
					}
					const char c = paquet[i];
					valide = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_';
				}
				CopierM(dst, taille,
						valide ? NkString::Format("/data/data/%s/files/nkmono", paquet).CStr() : "/data/local/tmp/nkmono");
			}
#endif

			bool InitialiserMono() noexcept;

			class NkMachineMono;
			NkMachineMono *gCourante = nullptr; // la machine dont un appel est en cours (les appels internes la lisent)

			/// (02/12/2026, scripts-communs-6) Contre-épreuve NK_WS_MUTATION=sc6_cs_courante : un appel ne rend plus
			/// la machine courante à l'appelant (une native de A qui appelle B laisse B courante).
			bool MutationCourante() noexcept {
				static int lu = -1;
				if (lu < 0) {
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *a = "sc6_cs_courante";
					uint32 i = 0u;
					for (; m != nullptr && m[i] != '\0' && m[i] == a[i]; ++i) {
					}
					lu = (m != nullptr && m[i] == '\0' && a[i] == '\0') ? 1 : 0;
				}
				return lu == 1;
			}

			/// (02/12/2026, scripts-communs-10) Contre-épreuve NK_WS_MUTATION=sc10_mono_recharge_compte : un rechargement
			/// ne reprend plus la place du script de même nom (l'ancien défaut : chaque chargement use une place).
			bool MutationRechargeCompte() noexcept {
				static int lu = -1;
				if (lu < 0) {
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *a = "sc10_mono_recharge_compte";
					uint32 i = 0u;
					for (; m != nullptr && m[i] != '\0' && m[i] == a[i]; ++i) {
					}
					lu = (m != nullptr && m[i] == '\0' && a[i] == '\0') ? 1 : 0;
				}
				return lu == 1;
			}

			// Le module C# commun : la valeur, le pont (appels internes) et l'appel d'une méthode par son nom.
			// %s : le nom du module (« Unkeny »), %s : la classe de base (« Script »). Les natives suivent.
			const char *const kPontCs =
				"using System;\n"
				"using System.Reflection;\n"
				"using System.Runtime.CompilerServices;\n"
				"namespace NkScripting {\n"
				"  public struct Valeur {\n"
				"    public int genre; public double x; public double y; public long entite; public string texte;\n"
				"    public static implicit operator double(Valeur v) { return v.x; }\n"
				"    public static implicit operator float(Valeur v) { return (float)v.x; }\n"
				"    public static implicit operator long(Valeur v) { return v.genre == 5 ? v.entite : (long)v.x; }\n"
				"    public static implicit operator int(Valeur v) { return (int)(v.genre == 5 ? v.entite : (long)v.x); }\n"
				"    public static implicit operator bool(Valeur v) { return v.genre == 4 ? !string.IsNullOrEmpty(v.texte) : (v.x != 0.0 || v.entite != 0); }\n"
				"    public static implicit operator string(Valeur v) { return v.ToString(); }\n"
				"    public override string ToString() { return genre == 4 ? texte : (genre == 6 ? \"(\" + x + \", \" + y + \")\" : x.ToString()); }\n"
				"  }\n"
				"  public static class Pont {\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern void Vider();\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern void Poser(int genre, double x, double y, long entite, string texte);\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern int Native(int k);\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern double Res(int champ);\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern long ResEntite();\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern string ResTexte();\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern int NbArgs();\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern int ArgGenre(int i);\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern double ArgX(int i, int champ);\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern long ArgEntite(int i);\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern string ArgTexte(int i);\n"
				"    [MethodImpl(MethodImplOptions.InternalCall)] public static extern void Erreur(string m);\n"
				"    static void PoserObjet(object o) {\n"
				"      if (o is Valeur) { Valeur v = (Valeur)o; Poser(v.genre, v.x, v.y, v.entite, v.texte); }\n"
				"      else if (o is bool) Poser(3, (bool)o ? 1.0 : 0.0, 0.0, 0, null);\n"
				"      else if (o is int || o is long || o is short || o is uint || o is ulong) { long e = Convert.ToInt64(o); Poser(2, (double)e, 0.0, e, null); }\n"
				"      else if (o is float || o is double) Poser(1, Convert.ToDouble(o), 0.0, 0, null);\n"
				"      else if (o is string) Poser(4, 0.0, 0.0, 0, (string)o);\n"
				"      else Poser(0, 0.0, 0.0, 0, null);\n"
				"    }\n"
				"    public static Valeur Appeler(int k, object[] a) {\n"
				"      Vider();\n"
				"      if (a != null) foreach (object o in a) PoserObjet(o);\n"
				"      int g = Native(k);\n"
				"      if (g < 0) throw new InvalidOperationException(ResTexte());\n"
				"      Valeur v; v.genre = g; v.x = Res(0); v.y = Res(1); v.entite = ResEntite(); v.texte = g == 4 ? ResTexte() : null;\n"
				"      return v;\n"
				"    }\n"
				"    static object Arg(int i, Type t) {\n"
				"      Valeur v; v.genre = ArgGenre(i); v.x = ArgX(i, 0); v.y = ArgX(i, 1); v.entite = ArgEntite(i); v.texte = v.genre == 4 ? ArgTexte(i) : null;\n"
				"      if (t == typeof(bool)) return (bool)v;\n"
				"      if (t == typeof(long)) return (long)v;\n"
				"      if (t == typeof(int)) return (int)v;\n"
				"      if (t == typeof(ulong)) return (ulong)(long)v;\n"
				"      if (t == typeof(float)) return (float)v.x;\n"
				"      if (t == typeof(double)) return v.x;\n"
				"      if (t == typeof(string)) return (string)v;\n"
				"      return v;\n"
				"    }\n"
				"    public static int AppelerMethode(object o, string nom) {\n"
				"      MethodInfo m = null;\n"
				"      try { m = o.GetType().GetMethod(nom, BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.Instance); }\n"
				"      catch (Exception e) { Erreur(nom + \" : \" + e.Message); return -1; }\n"
				"      if (m == null) return 0;\n"
				"      ParameterInfo[] ps = m.GetParameters();\n"
				"      object[] a = new object[ps.Length];\n"
				"      int n = NbArgs();\n"
				"      for (int i = 0; i < ps.Length; ++i) a[i] = i < n ? Arg(i, ps[i].ParameterType) : (ps[i].ParameterType.IsValueType ? Activator.CreateInstance(ps[i].ParameterType) : null);\n"
				// (10/12/2026, nkora-lua-7) LA VALEUR RENDUE (AppelerAvecValeur) : après l'appel, les poses sont vidées
				// puis, si la méthode rend quelque chose, sa valeur est posée (le C++ lit mPoses[0]). Avant :
				// "      try { m.Invoke(o, a); return 1; }\n"
				"      try { object r = m.Invoke(o, a); Vider(); if (m.ReturnType != typeof(void)) PoserObjet(r); return 1; }\n"
				"      catch (TargetInvocationException e) { Erreur((e.InnerException ?? e).Message); return -1; }\n"
				"      catch (Exception e) { Erreur(e.Message); return -1; }\n"
				"    }\n"
				"  }\n"
				"}\n"
				"public static class %s {\n"
				"  public class %s { }\n";

			class NkMachineMono final : public NkMachineScript {
				public:
					static constexpr uint32 kMaxImages = 64u;
					static constexpr uint32 kMaxArgs = 16u;

					NkMachineMono() noexcept {
						if (!InitialiserMono()) {
							NoterErreur(gErreurMono);
						}
					}
					~NkMachineMono() noexcept override {
						// Mono ne décharge pas un assemblage du domaine racine : les images restent (le cache aussi).
						ViderPoses();
					}

					const char *Langage() const noexcept override {
						return "cs";
					}
					bool Prete() const noexcept override {
						return gDomaine != nullptr && mPont != nullptr;
					}

					bool PoserNatives(const char *module, const char *declarer, const NkNative *natives,
									  uint32 nombre) noexcept override {
						if (gDomaine == nullptr || module == nullptr) {
							return false;
						}
						if (!AccepterNatives(module, natives, nombre, mNbNatives)) {
							return false; // (07/12/2026, ukblob-langages-8) le plafond, nomme (DerniereErreur)
						}
						NkString cs = NkString::Format(kPontCs, module, declarer != nullptr ? declarer : "Script");
						for (uint32 i = 0u; i < nombre && mNbNatives < kMaxNatives; ++i) {
							if (natives[i].nom == nullptr || natives[i].fonction == nullptr) {
								continue;
							}
							mNatives[mNbNatives] = natives[i];
							cs.Append(NkString::Format("  public static NkScripting.Valeur %s(params object[] a) { return "
													   "NkScripting.Pont.Appeler(%u, a); }\n",
													   natives[i].nom, static_cast<unsigned int>(mNbNatives)));
							++mNbNatives;
						}
						cs.Append("}\n");
						MonoImage *img = Compiler("NkPont", cs.CStr(), nullptr, mCheminPont, sizeof(mCheminPont));
						if (img == nullptr) {
							return false;
						}
						MonoClass *pont = gM.mono_class_from_name(img, "NkScripting", "Pont");
						mAppelerMethode = pont != nullptr ? gM.mono_class_get_method_from_name(pont, "AppelerMethode", 2) : nullptr;
						if (mAppelerMethode == nullptr) {
							NoterErreur("le module C# n'a pas NkScripting.Pont.AppelerMethode");
							return false;
						}
						mPont = img;
						return true;
					}

					bool Charger(const char *nomSection, const char *source) noexcept override {
						mErreur[0] = '\0';
						if (!Prete() || source == nullptr) {
							NoterErreur(gDomaine == nullptr ? gErreurMono : "machine C# sans son module, ou source nulle");
							return false;
						}
						// (02/12/2026, scripts-communs-10) Avant : un tableau de 64 places, et CHAQUE chargement en usait une,
						// même le rechargement d'un nom déjà chargé : au 65e chargement (64 rechargements à chaud d'un .cs,
						// ou 64 relevés du banc), « trop de scripts C# chargés dans cette machine (64) » et le C# s'arrêtait.
						//   if (mNbImages >= kMaxImages) {
						//       NoterErreur("trop de scripts C# chargés dans cette machine (64)");
						//       return false;
						//   }
						// Maintenant : un script de même nom REPREND sa place (comme le module AngelScript de la même
						// section) ; la liste compte les scripts DIFFÉRENTS, sans plafond fixe. La mutation rend l'ancien.
						const NkString section(nomSection != nullptr ? nomSection : "script");
						if (MutationRechargeCompte() && mImages.Size() >= kMaxImages) {
							NoterErreur("trop de scripts C# chargés dans cette machine (64)");
							return false;
						}
						char base[64];
						BaseDe(nomSection, base, sizeof(base));
						char chemin[300];
						// (02/12/2026, scripts-communs-11) L'HÉRITAGE ENTRE FICHIERS : « class Niveau : NiveauBase » dont la
						// base vit dans un AUTRE script (son assemblage) : l'héritier est compilé avec la référence au
						// fichier compilé de la base (-r:), comme un projet .NET référence une bibliothèque. La classe
						// parente est alors LE type de la base (une seule copie). La base doit être chargée avant (l'hôte
						// s'en charge : NkScriptsTexte). Contre-épreuve : NK_WS_MUTATION=sc11_cs_sans_parent (pas de
						// référence) -> CS0246, (her1) et le G06 C# ROUGES.
						char parent[64];
						char classe[64];
						NkClasseDeSection(nomSection, classe, sizeof(classe));
						NkVector<NkString> ancetres; // copiés : mImages peut bouger plus bas
						if (!MutationSansParent() && NkParentDeClasse(source, classe, "cs", parent, sizeof(parent))) {
							for (usize i = mImages.Size(); i > 0u; --i) {
								const ImageCs &ip = mImages[i - 1u];
								if (gM.mono_class_from_name(ip.image, "", parent) != nullptr && !ip.dll.Empty()) {
									ancetres.PushBack(ip.dll);
									for (usize a = 0u; a < ip.ancetres.Size(); ++a) {
										ancetres.PushBack(ip.ancetres[a]);
									}
									break;
								}
							}
						}
						MonoImage *img = Compiler(base, source, mCheminPont, chemin, sizeof(chemin), &ancetres);
						if (img == nullptr) {
							// L'erreur du compilateur nomme le fichier du cache ; on y ajoute le nom du script.
							char e[kTailleErreur];
							CopierM(e, sizeof(e), mErreur);
							NoterErreur(NkString::Format("%s : %s", nomSection != nullptr ? nomSection : "script", e).CStr());
							return false;
						}
						// (scripts-communs-10) avant : `mImages[mNbImages++] = img;`. Le script de même nom est retiré de son
						// rang (ses instances vivantes gardent leur classe : Mono ne décharge rien du domaine racine) et le
						// nouveau va en fin : le plus récent gagne toujours la recherche d'une classe (Classe).
						// Un échec de compilation (plus haut) laisse l'ancien en place : le jeu continue avec lui.
						for (usize k = 0u; !MutationRechargeCompte() && k < mImages.Size(); ++k) {
							if (mImages[k].section == section) {
								for (usize j = k + 1u; j < mImages.Size(); ++j) {
									mImages[j - 1u] = mImages[j];
								}
								mImages.PopBack();
								break;
							}
						}
						ImageCs ic;
						ic.image = img;
						ic.section = section;
						ic.dll = NkString(chemin);
						ic.ancetres = ancetres;
						mImages.PushBack(ic);
						return true;
					}

					static bool MutationSansParent() noexcept {
						static int lu = -1;
						if (lu < 0) {
							const char *m = env::GetEnvVar("NK_WS_MUTATION");
							lu = (m != nullptr && NkString(m) == "sc11_cs_sans_parent") ? 1 : 0;
						}
						return lu == 1;
					}

					bool ConnaitClasse(const char *classe) const noexcept override {
						return Classe(classe) != nullptr;
					}

					void *Creer(const char *classe) noexcept override {
						MonoClass *c = Classe(classe);
						if (c == nullptr) {
							NoterErreur("classe C# inconnue (public class Nom : Unkeny.Script la déclare)");
							return nullptr;
						}
						NkMachineMono *avant = gCourante;
						gCourante = this;
						MonoObject *o = gM.mono_object_new(gDomaine, c);
						MonoMethod *ctor = o != nullptr ? gM.mono_class_get_method_from_name(c, ".ctor", 0) : nullptr;
						MonoObject *exc = nullptr;
						if (ctor != nullptr) {
							(void)gM.mono_runtime_invoke(ctor, o, nullptr, &exc);
						}
						gCourante = avant;
						if (o == nullptr || exc != nullptr) {
							if (exc != nullptr) {
								TexteDe(exc, mErreur, kTailleErreur);
							} else {
								NoterErreur("mono_object_new a échoué");
							}
							return nullptr;
						}
						const uint32 h = gM.mono_gchandle_new(o, 0);
						// (scripts-communs-6) avant : `return h != 0u ? (void *)h : nullptr;` -- un handle libéré puis
						// relu (Appeler après Liberer) est indéfini chez Mono. Maintenant une CASE à génération : une
						// instance libérée ne se relit jamais (NK_ABSENTE), même si Mono réutilise le handle.
						if (h == 0u) {
							return nullptr;
						}
						uint32 k = 0u;
						if (!mLibres.Empty()) {
							k = mLibres.Back();
							mLibres.PopBack();
						} else {
							k = static_cast<uint32>(mCases.Size());
							mCases.PushBack(CaseCs());
						}
						mCases[k].handle = h;
						mCases[k].generation = mCases[k].generation + 1u;
						const uint64 cle = (static_cast<uint64>(mCases[k].generation) << 32u) | static_cast<uint64>(k + 1u);
						return reinterpret_cast<void *>(static_cast<uintptr>(cle));
					}

					void Liberer(void *instance) noexcept override {
						CaseCs *c = Case(instance);
						if (gDomaine != nullptr && c != nullptr) {
							gM.mono_gchandle_free(c->handle);
							c->handle = 0u;
							mLibres.PushBack(static_cast<uint32>(c - &mCases[0]));
						}
					}

					NkAppel Appeler(void *instance, const char *methode, const NkValeur *args,
									uint32 nombre) noexcept override {
						const NkAppel a = AppelerPont(instance, methode, args, nombre);
						ViderPoses(); // (nkora-lua-7) la valeur rendue que le pont a posée : personne ne la lit ici
						return a;
					}
					/// (10/12/2026, nkora-lua-7) La valeur rendue : le pont C# (AppelerMethode) vide les poses après
					/// l'appel puis pose la valeur de la méthode si elle en rend une ; elle est la pose 0.
					NkAppel AppelerAvecValeur(void *instance, const char *methode, const NkValeur *args, uint32 nombre,
											  NkValeur &sortie) noexcept override {
						sortie = NkValeur();
						const NkAppel a = AppelerPont(instance, methode, args, nombre);
						if (a == NkAppel::NK_FAITE && mNbPoses > 0u) {
							sortie = GarderRendu(mPoses[0]); // le texte (mono_string_to_utf8) est copié avant ViderPoses
						}
						ViderPoses();
						return a;
					}
					/// (nkora-lua-7) Le corps d'Appeler (inchangé).
					NkAppel AppelerPont(void *instance, const char *methode, const NkValeur *args, uint32 nombre) noexcept {
						if (!Prete() || instance == nullptr || methode == nullptr) {
							return NkAppel::NK_ABSENTE;
						}
						const CaseCs *c = Case(instance);
						MonoObject *o = c != nullptr ? gM.mono_gchandle_get_target(c->handle) : nullptr;
						if (o == nullptr) {
							return NkAppel::NK_ABSENTE;
						}
						// Les arguments, lus par le C# (Pont.Arg) AVANT d'appeler la méthode : un appel imbriqué peut
						// ensuite les remplacer.
						mNbArgs = nombre < kMaxArgs ? nombre : kMaxArgs;
						for (uint32 i = 0u; i < mNbArgs; ++i) {
							mArgs[i] = args[i];
						}
						NkMachineMono *avant = gCourante;
						gCourante = this;
						MonoString *nom = gM.mono_string_new(gDomaine, methode);
						void *params[2] = {o, nom};
						MonoObject *exc = nullptr;
						MonoObject *r = gM.mono_runtime_invoke(mAppelerMethode, nullptr, params, &exc);
						gCourante = MutationCourante() ? gCourante : avant;
						if (exc != nullptr) {
							TexteDe(exc, mErreur, kTailleErreur);
							return NkAppel::NK_ERREUR;
						}
						const int32 code = r != nullptr ? *static_cast<int32 *>(gM.mono_object_unbox(r)) : -1;
						return code > 0 ? NkAppel::NK_FAITE : (code == 0 ? NkAppel::NK_ABSENTE : NkAppel::NK_ERREUR);
					}

					// ── Les appels internes (NkScripting.Pont), sur la machine courante ───────────────────────────────
					void ViderPoses() noexcept {
						for (uint32 i = 0u; i < mNbPoses; ++i) {
							if (mTextesPoses[i] != nullptr) {
								gM.mono_free(mTextesPoses[i]);
								mTextesPoses[i] = nullptr;
							}
						}
						mNbPoses = 0u;
					}
					void Poser(int32 genre, float64 x, float64 y, int64 entite, MonoString *texte) noexcept {
						if (mNbPoses >= kMaxArgs) {
							return;
						}
						NkValeur v;
						v.genre = genre >= 0 && genre <= 6 ? static_cast<NkGenreValeur>(genre) : NkGenreValeur::NK_RIEN;
						v.x = x;
						v.y = y;
						v.entite = static_cast<uint64>(entite);
						char *u = texte != nullptr ? gM.mono_string_to_utf8(texte) : nullptr;
						v.texte = u;
						mTextesPoses[mNbPoses] = u;
						mPoses[mNbPoses++] = v;
					}
					int32 Native(int32 k) noexcept {
						if (k < 0 || static_cast<uint32>(k) >= mNbNatives) {
							CopierM(mTexteRes, sizeof(mTexteRes), "native C# inconnue");
							ViderPoses();
							return -1;
						}
						// Les arguments passent à la pile : un appel imbriqué (Send...) peut poser les siens.
						NkValeur args[kMaxArgs];
						char *textes[kMaxArgs];
						const uint32 nb = mNbPoses;
						for (uint32 i = 0u; i < nb; ++i) {
							args[i] = mPoses[i];
							textes[i] = mTextesPoses[i];
							mTextesPoses[i] = nullptr;
						}
						mNbPoses = 0u;
						const NkNative &f = mNatives[k];
						NkValeur r;
						const bool ok = f.fonction(f.donnees, args, nb, r);
						if (!ok) {
							CopierM(mTexteRes, sizeof(mTexteRes),
									NkString::Format("%s : %s", f.nom, r.texte != nullptr ? r.texte : "refus").CStr());
						} else {
							mRes = r;
							CopierM(mTexteRes, sizeof(mTexteRes), r.genre == NkGenreValeur::NK_TEXTE && r.texte != nullptr ? r.texte : "");
							mRes.texte = nullptr;
						}
						for (uint32 i = 0u; i < nb; ++i) {
							if (textes[i] != nullptr) {
								gM.mono_free(textes[i]);
							}
						}
						return ok ? static_cast<int32>(r.genre) : -1;
					}
					float64 Res(int32 champ) const noexcept {
						return champ == 1 ? mRes.y : mRes.x;
					}
					int64 ResEntite() const noexcept {
						return static_cast<int64>(mRes.entite);
					}
					MonoString *ResTexte() const noexcept {
						return gM.mono_string_new(gDomaine, mTexteRes);
					}
					int32 NbArgs() const noexcept {
						return static_cast<int32>(mNbArgs);
					}
					const NkValeur *Arg(int32 i) const noexcept {
						return i >= 0 && static_cast<uint32>(i) < mNbArgs ? &mArgs[i] : nullptr;
					}
					void ErreurCs(MonoString *m) noexcept {
						char *u = m != nullptr ? gM.mono_string_to_utf8(m) : nullptr;
						NoterErreur(u != nullptr ? u : "erreur C#");
						if (u != nullptr) {
							gM.mono_free(u);
						}
					}

				private:
					/// (scripts-communs-6) Une instance : une case (le handle de Mono) et sa génération.
					struct CaseCs {
							uint32 handle = 0u;
							uint32 generation = 0u;
					};
					/// La case vivante d'une instance ; nul : nulle, inconnue, ou libérée (génération dépassée).
					CaseCs *Case(void *instance) noexcept {
						const uint64 cle = static_cast<uint64>(reinterpret_cast<uintptr>(instance));
						const uint32 k = static_cast<uint32>(cle & 0xFFFFFFFFull);
						const uint32 g = static_cast<uint32>(cle >> 32u);
						if (k == 0u || k > static_cast<uint32>(mCases.Size())) {
							return nullptr;
						}
						CaseCs &c = mCases[k - 1u];
						return (c.handle != 0u && c.generation == g) ? &c : nullptr;
					}

					MonoClass *Classe(const char *classe) const noexcept {
						if (!Prete() || classe == nullptr) {
							return nullptr;
						}
						for (usize i = mImages.Size(); i > 0u; --i) { // le plus récent d'abord : un rechargement gagne
							MonoClass *c = gM.mono_class_from_name(mImages[i - 1u].image, "", classe);
							if (c != nullptr) {
								return c;
							}
						}
						return nullptr;
					}

					/// Le nom de base d'un script (« Contenu/Scripts/Porte.cs » -> « Porte »), lettres et chiffres.
					static void BaseDe(const char *nom, char *dst, uint32 taille) noexcept {
						const char *d = nom != nullptr ? nom : "script";
						for (const char *p = d; *p != '\0'; ++p) {
							if (*p == '/' || *p == '\\' || *p == ':') {
								d = p + 1;
							}
						}
						uint32 n = 0u;
						for (; d[n] != '\0' && d[n] != '.' && n + 1u < taille; ++n) {
							const char c = d[n];
							const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
							dst[n] = ok ? c : '_';
						}
						dst[n] = '\0';
						if (n == 0u) {
							CopierM(dst, taille, "script");
						}
					}

					/// Compile `source` en une bibliothèque du cache (référence : `reference`, ou rien) et la charge.
					/// `autres` (scripts-communs-11) : les fichiers compilés des classes parentes d'un héritier (nul ou vide :
					/// aucun ; 8 au plus).
					MonoImage *Compiler(const char *base, const char *source, const char *reference, char *sortie,
										uint32 tailleSortie, const NkVector<NkString> *autres = nullptr) noexcept {
#if defined(__ANDROID__)
						// (02/12/2026, csharp-mobile-web-2) Pas de compilateur sur le téléphone : la bibliothèque PRÉCOMPILÉE
						// par l'export, sous le nom de l'empreinte du même texte (voir NomPrecompile).
						const NkString nom = NomPrecompile(base, source, reference, autres);
						const NkString actif = NkString::Format("%s/scripts/%s.dll", gActifs, nom.CStr());
						const NkString dll = NkString::Format("%s/%s.dll", gInterne, nom.CStr());
						char raison[400] = {};
						if (!CopierActif(actif.CStr(), dll.CStr(), 0u, raison, sizeof(raison))) {
							// (03/12/2026, csharp-mobile-web-4) la raison de la copie (absent, écriture impossible) est dite
							NoterErreur(NkString::Format("script C# non précompilé : %s (%s ; l'export pour Android le "
														 "compile)",
														 base != nullptr ? base : "script", raison)
											.CStr());
							return nullptr;
						}
#else
						const uint32 n = ++gCompilations;
						const unsigned int pid = static_cast<unsigned int>(::GetCurrentProcessId());
						// (02/12/2026, csharp-mobile-web-2) LA PRÉCOMPILATION (NkMonoPoserSortiePrecompilee) : le fichier porte
						// l'empreinte du texte (« base_EMPREINTE.dll », son assemblage aussi), dans le dossier de sortie ; déjà
						// là, il est repris sans recompiler. Sans elle, rien ne change (le cache, au numéro du processus).
						const char *precompilee = SortiePrecompilee();
						// Une référence compilée HORS de la précompilation (le module d'une machine créée avant la pose
						// du dossier, une parente chargée avant) donnerait un nom que le téléphone ne calcule pas : refus
						// nommé, jamais un fichier faux en silence.
						const char *horsPrecompilation = nullptr;
						if (precompilee != nullptr && reference != nullptr && !DansDossier(reference, precompilee)) {
							horsPrecompilation = reference;
						}
						for (usize k = 0u; precompilee != nullptr && autres != nullptr && k < autres->Size(); ++k) {
							if (horsPrecompilation == nullptr && !DansDossier((*autres)[k].CStr(), precompilee)) {
								horsPrecompilation = (*autres)[k].CStr();
							}
						}
						if (horsPrecompilation != nullptr && !MutationNommee("cmw2_precompile_sans_garde")) {
							NoterErreur(NkString::Format("précompilation C# de %s : la bibliothèque référencée %s a été compilée "
														 "hors du dossier de précompilation %s (crée la machine, et charge les "
														 "parentes, APRÈS NkMonoPoserSortiePrecompilee)",
														 base != nullptr ? base : "script", horsPrecompilation, precompilee)
											.CStr());
							return nullptr;
						}
						const NkString nomPrecompile =
							precompilee != nullptr ? NomPrecompile(base, source, reference, autres) : NkString();
						// const NkString cs = NkString::Format("%s\\%s_%u_%u.cs", gCache, base, pid, static_cast<unsigned int>(n));
						// const NkString dll = NkString::Format("%s\\%s_%u_%u.dll", gCache, base, pid, static_cast<unsigned int>(n));
						// (avant le 02/12/2026, csharp-mobile-web-2 : toujours le cache)
						const NkString cs =
							precompilee != nullptr
								? NkString::Format("%s\\%s.cs", gCache, nomPrecompile.CStr())
								: NkString::Format("%s\\%s_%u_%u.cs", gCache, base, pid, static_cast<unsigned int>(n));
						const NkString dll =
							precompilee != nullptr
								? NkString::Format("%s\\%s.dll", precompilee, nomPrecompile.CStr())
								: NkString::Format("%s\\%s_%u_%u.dll", gCache, base, pid, static_cast<unsigned int>(n));
						if (precompilee == nullptr || !NkFile::Exists(dll.CStr())) {
							if (!CompilerVers(cs, dll, source, reference, autres)) {
								return nullptr;
							}
						}
#endif
						MonoAssembly *a = gM.mono_domain_assembly_open(gDomaine, dll.CStr());
						MonoImage *img = a != nullptr ? gM.mono_assembly_get_image(a) : nullptr;
						if (img == nullptr) {
							NoterErreur(NkString::Format("Mono ne charge pas %s", dll.CStr()).CStr());
							return nullptr;
						}
						CopierM(sortie, tailleSortie, dll.CStr());
						return img;
					}

#if !defined(__ANDROID__)
					/// (csharp-mobile-web-2) La compilation proprement dite (le corps de Compiler avant le 02/12) : `source`
					/// écrit dans `cs`, compilé par mcs en `dll`. Faux : l'erreur du compilateur est notée.
					bool CompilerVers(const NkString &cs, const NkString &dll, const char *source, const char *reference,
									  const NkVector<NkString> *autres) noexcept {
						if (!NkFile::WriteAllText(cs.CStr(), source)) {
							NoterErreur(NkString::Format("le cache C# n'accepte pas l'écriture : %s", cs.CStr()).CStr());
							return false;
						}
						const NkString aOut = NkString::Format("-out:%s", dll.CStr());
						const NkString aRef = reference != nullptr ? NkString::Format("-r:%s", reference) : NkString();
						// const char *argv[5] = {"-target:library", "-warn:0", aOut.CStr(), cs.CStr(), aRef.CStr()};
						// const uint32 argc = reference != nullptr ? 5u : 4u; (avant le 02/12/2026, scripts-communs-11)
						constexpr uint32 kMaxAutres = kMaxAutresCs;
						NkString aAutres[kMaxAutres];
						const char *argv[5u + kMaxAutres] = {"-target:library", "-warn:0", aOut.CStr(), cs.CStr()};
						uint32 argc = 4u;
						if (reference != nullptr) {
							argv[argc++] = aRef.CStr();
						}
						for (usize k = 0u; autres != nullptr && k < autres->Size() && k < kMaxAutres; ++k) {
							aAutres[k] = NkString::Format("-r:%s", (*autres)[k].CStr());
							argv[argc++] = aAutres[k].CStr();
						}
						MonoArray *tab = gM.mono_array_new(gDomaine, gM.mono_get_string_class(), argc);
						for (uint32 i = 0u; tab != nullptr && i < argc; ++i) {
							MonoString *s = gM.mono_string_new(gDomaine, argv[i]);
							void *place = gM.mono_array_addr_with_size(tab, static_cast<int>(sizeof(void *)), i);
							gM.mono_gc_wbarrier_set_arrayref(tab, place, reinterpret_cast<MonoObject *>(s));
						}
						MonoObject *ecrivain = gM.mono_object_new(gDomaine, gEcrivain);
						MonoObject *exc = nullptr;
						if (ecrivain != nullptr) {
							(void)gM.mono_runtime_invoke(gEcrivainNeuf, ecrivain, nullptr, &exc);
						}
						if (tab == nullptr || ecrivain == nullptr || exc != nullptr) {
							NoterErreur("Mono : le tableau d'arguments ou l'écrivain du compilateur n'a pas pu naître");
							return false;
						}
						void *params[2] = {tab, ecrivain};
						MonoObject *r = gM.mono_runtime_invoke(gCompiler, nullptr, params, &exc);
						const bool compile = exc == nullptr && r != nullptr && *static_cast<uint8 *>(gM.mono_object_unbox(r)) != 0u;
						if (!compile) {
							TexteDe(exc != nullptr ? exc : ecrivain, mErreur, kTailleErreur);
							return false;
						}
						// (csharp-mobile-web-2) le chargement (mono_domain_assembly_open) est resté dans Compiler.
						return true;
					}

					/// (csharp-mobile-web-2) Vrai si `chemin` est dans `dossier` (« / » et « \ » confondus, sans la casse).
					static bool DansDossier(const char *chemin, const char *dossier) noexcept {
						uint32 i = 0u;
						for (; dossier[i] != '\0'; ++i) {
							char a = chemin[i];
							char b = dossier[i];
							if (a == '\0') {
								return false;
							}
							a = a == '\\' ? '/' : (a >= 'A' && a <= 'Z' ? static_cast<char>(a - 'A' + 'a') : a);
							b = b == '\\' ? '/' : (b >= 'A' && b <= 'Z' ? static_cast<char>(b - 'A' + 'a') : b);
							if (a != b) {
								return false;
							}
						}
						return chemin[i] == '/' || chemin[i] == '\\' || (i > 0u && (dossier[i - 1u] == '/' || dossier[i - 1u] == '\\'));
					}

					/// (csharp-mobile-web-2) Le dossier de la précompilation : posé (NkMonoPoserSortiePrecompilee), sinon
					/// NK_MONO_SORTIE_PRECOMPILEE ; créé au besoin. Nul : pas de précompilation.
					static const char *SortiePrecompilee() noexcept {
						const char *d = gSortiePrecompilee[0] != '\0' ? gSortiePrecompilee : env::GetEnvVar("NK_MONO_SORTIE_PRECOMPILEE");
						if (d == nullptr || d[0] == '\0') {
							return nullptr;
						}
						if (!NkDirectory::Exists(d)) {
							(void)NkDirectory::CreateRecursive(d);
						}
						return d;
					}
#endif

					MonoImage *mPont = nullptr;
					MonoMethod *mAppelerMethode = nullptr;
					char mCheminPont[300] = {};
					// (scripts-communs-10) avant : `MonoImage *mImages[kMaxImages] = {}; uint32 mNbImages = 0u;` (64 places,
					// usées par chaque rechargement). Maintenant : une image par script DIFFÉRENT, avec le nom qui la désigne.
					struct ImageCs {
							MonoImage *image = nullptr;
							NkString section;
							NkString dll; ///< (scripts-communs-11) le fichier compilé : la référence d'un héritier
							/// (scripts-communs-11) les fichiers compilés de SES classes parentes (la parente d'abord, puis la
							/// sienne...) : un héritier de troisième rang doit les référencer TOUS (sinon CS0012).
							NkVector<NkString> ancetres;
					};
					NkVector<ImageCs> mImages;
					NkNative mNatives[kMaxNatives];
					uint32 mNbNatives = 0u;
					NkValeur mArgs[kMaxArgs];
					uint32 mNbArgs = 0u;
					NkValeur mPoses[kMaxArgs];
					char *mTextesPoses[kMaxArgs] = {};
					uint32 mNbPoses = 0u;
					NkValeur mRes;
					char mTexteRes[kTailleErreur] = {};
					NkVector<CaseCs> mCases;   // (scripts-communs-6) les instances
					NkVector<uint32> mLibres;  // les cases libérées, à reprendre
			};

			// ── Les appels internes : des fonctions C, sur la machine courante ─────────────────────────────────────────
			void IcVider() {
				if (gCourante != nullptr) {
					gCourante->ViderPoses();
				}
			}
			void IcPoser(int32 genre, float64 x, float64 y, int64 entite, MonoString *texte) {
				if (gCourante != nullptr) {
					gCourante->Poser(genre, x, y, entite, texte);
				}
			}
			int32 IcNative(int32 k) {
				return gCourante != nullptr ? gCourante->Native(k) : -1;
			}
			float64 IcRes(int32 champ) {
				return gCourante != nullptr ? gCourante->Res(champ) : 0.0;
			}
			int64 IcResEntite() {
				return gCourante != nullptr ? gCourante->ResEntite() : 0;
			}
			MonoString *IcResTexte() {
				return gCourante != nullptr ? gCourante->ResTexte() : gM.mono_string_new(gDomaine, "");
			}
			int32 IcNbArgs() {
				return gCourante != nullptr ? gCourante->NbArgs() : 0;
			}
			int32 IcArgGenre(int32 i) {
				const NkValeur *v = gCourante != nullptr ? gCourante->Arg(i) : nullptr;
				return v != nullptr ? static_cast<int32>(v->genre) : 0;
			}
			float64 IcArgX(int32 i, int32 champ) {
				const NkValeur *v = gCourante != nullptr ? gCourante->Arg(i) : nullptr;
				return v != nullptr ? (champ == 1 ? v->y : v->x) : 0.0;
			}
			int64 IcArgEntite(int32 i) {
				const NkValeur *v = gCourante != nullptr ? gCourante->Arg(i) : nullptr;
				return v != nullptr ? static_cast<int64>(v->entite) : 0;
			}
			MonoString *IcArgTexte(int32 i) {
				const NkValeur *v = gCourante != nullptr ? gCourante->Arg(i) : nullptr;
				return gM.mono_string_new(gDomaine, v != nullptr && v->texte != nullptr ? v->texte : "");
			}
			void IcErreur(MonoString *m) {
				if (gCourante != nullptr) {
					gCourante->ErreurCs(m);
				}
			}

			/// (02/12/2026, csharp-mobile-web-2) Les appels internes de NkScripting.Pont, pour Windows et Android (déplacés
			/// ici depuis l'initialisation de Windows, inchangés).
			void PoserAppelsInternes() noexcept {
				gM.mono_add_internal_call("NkScripting.Pont::Vider", reinterpret_cast<const void *>(&IcVider));
				gM.mono_add_internal_call("NkScripting.Pont::Poser", reinterpret_cast<const void *>(&IcPoser));
				gM.mono_add_internal_call("NkScripting.Pont::Native", reinterpret_cast<const void *>(&IcNative));
				gM.mono_add_internal_call("NkScripting.Pont::Res", reinterpret_cast<const void *>(&IcRes));
				gM.mono_add_internal_call("NkScripting.Pont::ResEntite", reinterpret_cast<const void *>(&IcResEntite));
				gM.mono_add_internal_call("NkScripting.Pont::ResTexte", reinterpret_cast<const void *>(&IcResTexte));
				gM.mono_add_internal_call("NkScripting.Pont::NbArgs", reinterpret_cast<const void *>(&IcNbArgs));
				gM.mono_add_internal_call("NkScripting.Pont::ArgGenre", reinterpret_cast<const void *>(&IcArgGenre));
				gM.mono_add_internal_call("NkScripting.Pont::ArgX", reinterpret_cast<const void *>(&IcArgX));
				gM.mono_add_internal_call("NkScripting.Pont::ArgEntite", reinterpret_cast<const void *>(&IcArgEntite));
				gM.mono_add_internal_call("NkScripting.Pont::ArgTexte", reinterpret_cast<const void *>(&IcArgTexte));
				gM.mono_add_internal_call("NkScripting.Pont::Erreur", reinterpret_cast<const void *>(&IcErreur));
			}

#if defined(__ANDROID__)
			/// (02/12/2026, csharp-mobile-web-2) ANDROID : le Mono officiel de .NET 10, en INTERPRÉTEUR SEUL.
			/// 1. libmonosgen-2.0.so par son nom (s'il est dans lib/<abi>/ de l'APK), sinon sa copie interne ;
			/// 2. les fichiers de mono/android/<abi>/ (données du jeu) copiés vers le dossier interne (Mono lit des fichiers) ;
			/// 3. le dossier des assemblages, les propriétés de l'exécution (culture invariante : pas d'ICU sur Android),
			///    MONO_AOT_MODE_INTERP_ONLY (8), puis mono_jit_init.
			bool InitialiserMono() noexcept {
				if (gMonoTente) {
					return gDomaine != nullptr;
				}
				gMonoTente = true;
				if (kAbiAndroid[0] == '\0') {
					CopierM(gErreurMono, sizeof(gErreurMono),
							"C# : cette ABI Android n'a pas de Mono livré (x86_64 et arm64-v8a seulement) : le C# est refusé");
					return false;
				}
				CopierM(gActifs, sizeof(gActifs), gMonoDossierPose[0] != '\0' ? gMonoDossierPose : "mono");
				DossierInterne(gInterne, sizeof(gInterne));
				CopierM(gRecherche, sizeof(gRecherche), NkString::Format("%s:", gInterne).CStr());
				(void)NkDirectory::CreateRecursive(gInterne);
				void *h = ::dlopen("libmonosgen-2.0.so", RTLD_NOW | RTLD_GLOBAL);
				const char *const fichiers[] = {"libmonosgen-2.0.so", "libSystem.Native.so", "System.Private.CoreLib.dll",
												"mscorlib.dll", "System.Runtime.dll"};
				for (uint32 i = 0u; i < 5u; ++i) {
					const NkString de = NkString::Format("%s/android/%s/%s", gActifs, kAbiAndroid, fichiers[i]);
					const NkString vers = NkString::Format("%s/%s", gInterne, fichiers[i]);
					if (i < 2u && h != nullptr) {
						continue; // les .so sont dans lib/<abi>/ de l'APK : rien à copier
					}
					// (03/12/2026, csharp-mobile-web-4) par l'empreinte de la table (une autre version de Mono, ou un
					// fichier altéré, est recopié ou refusé en le disant) ; avant : CopierActif(de, vers), la taille seule.
					char raison[400] = {};
					const uint64 attendue = NkMonoEmpreinteAndroid(kAbiAndroid, fichiers[i], nullptr);
					if (!CopierActif(de.CStr(), vers.CStr(), attendue, raison, sizeof(raison))) {
						CopierM(gErreurMono, sizeof(gErreurMono),
								NkString::Format("Mono pour Android incomplet : %s, non copié vers %s (l'export "
												 "le livre quand le jeu a un script C#) : le C# est refusé",
												 raison, gInterne)
									.CStr());
						return false;
					}
				}
				if (h == nullptr) {
					h = ::dlopen(NkString::Format("%s/libmonosgen-2.0.so", gInterne).CStr(), RTLD_NOW | RTLD_GLOBAL);
				}
				if (h == nullptr) {
					const char *e = ::dlerror();
					CopierM(gErreurMono, sizeof(gErreurMono),
							NkString::Format("Mono ne s'ouvre pas (%s/libmonosgen-2.0.so) : %s", gInterne, e != nullptr ? e : "?").CStr());
					return false;
				}
				const char *manque = nullptr;
#define NK_MONO_LIRE(r, n, a)                                                                                          \
	gM.n = reinterpret_cast<r(*) a>(::dlsym(h, #n));                                                                   \
	if (gM.n == nullptr && manque == nullptr) {                                                                        \
		manque = #n;                                                                                                   \
	}
				NK_MONO_FONCTIONS(NK_MONO_LIRE)
				NK_MONO_FONCTIONS_ANDROID(NK_MONO_LIRE)
#undef NK_MONO_LIRE
				if (manque != nullptr) {
					CopierM(gErreurMono, sizeof(gErreurMono), NkString::Format("Mono sans la fonction %s", manque).CStr());
					return false;
				}
				gM.mono_set_assemblies_path(gInterne);
				const char *cles[4] = {"APP_CONTEXT_BASE_DIRECTORY", "RUNTIME_IDENTIFIER", "System.Globalization.Invariant",
									   "NATIVE_DLL_SEARCH_DIRECTORIES"};
				const char *valeurs[4] = {gInterne, kRidAndroid, "true", gRecherche};
				(void)gM.monovm_initialize(4, cles, valeurs);
				gM.mono_jit_set_aot_mode(8); // MONO_AOT_MODE_INTERP_ONLY (jit-types.h du paquet) : aucun code des scripts
				MonoDomain *d = gM.mono_jit_init("NkScripting");
				if (d == nullptr) {
					CopierM(gErreurMono, sizeof(gErreurMono), "mono_jit_init a échoué");
					return false;
				}
				PoserAppelsInternes();
				gDomaine = d;
				return true;
			}
#else
			/// Le dossier de Mono : NK_MONO_DOSSIER, %LOCALAPPDATA%\Programs\Mono\Mono, C:\Program Files\Mono.
			bool TrouverMono(char *dossier, uint32 taille) noexcept {
				// (02/12/2026, scripts-communs-8) Le Mono livré avec le jeu, s'il l'a posé, avant tout autre.
				if (gMonoDossierPose[0] != '\0') {
					CopierM(dossier, taille, gMonoDossierPose);
					if (NkFile::Exists(NkString::Format("%s\\bin\\mono-2.0-sgen.dll", dossier).CStr())) {
						return true;
					}
				}
				const char *v = env::GetEnvVar("NK_MONO_DOSSIER");
				if (v != nullptr && v[0] != '\0') {
					CopierM(dossier, taille, v);
					return NkFile::Exists(NkString::Format("%s\\bin\\mono-2.0-sgen.dll", dossier).CStr());
				}
				const char *la = env::GetEnvVar("LOCALAPPDATA");
				if (la != nullptr) {
					const NkString d = NkString::Format("%s\\Programs\\Mono\\Mono", la);
					if (NkFile::Exists(NkString::Format("%s\\bin\\mono-2.0-sgen.dll", d.CStr()).CStr())) {
						CopierM(dossier, taille, d.CStr());
						return true;
					}
				}
				CopierM(dossier, taille, "C:\\Program Files\\Mono");
				return NkFile::Exists("C:\\Program Files\\Mono\\bin\\mono-2.0-sgen.dll");
			}

			bool InitialiserMono() noexcept {
				if (gMonoTente) {
					return gDomaine != nullptr;
				}
				gMonoTente = true;
				char dossier[260];
				if (!TrouverMono(dossier, sizeof(dossier))) {
					CopierM(gErreurMono, sizeof(gErreurMono),
							NkString::Format("Mono introuvable (cherché : %s ; NK_MONO_DOSSIER le nomme) : le C# est refusé",
											 dossier).CStr());
					return false;
				}
				const NkString dll = NkString::Format("%s\\bin\\mono-2.0-sgen.dll", dossier);
				HMODULE h = ::LoadLibraryExA(dll.CStr(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
				if (h == nullptr) {
					CopierM(gErreurMono, sizeof(gErreurMono), NkString::Format("Mono ne s'ouvre pas : %s", dll.CStr()).CStr());
					return false;
				}
				const char *manque = nullptr;
#define NK_MONO_LIRE(r, n, a)                                                                                          \
	gM.n = reinterpret_cast<r(*) a>(reinterpret_cast<void *>(::GetProcAddress(h, #n)));                              \
	if (gM.n == nullptr && manque == nullptr) {                                                                        \
		manque = #n;                                                                                                   \
	}
				NK_MONO_FONCTIONS(NK_MONO_LIRE)
#undef NK_MONO_LIRE
				if (manque != nullptr) {
					CopierM(gErreurMono, sizeof(gErreurMono), NkString::Format("Mono sans la fonction %s", manque).CStr());
					return false;
				}
				// Le cache des bibliothèques compilées.
				const char *cache = env::GetEnvVar("NK_SCRIPTS_CACHE");
				const char *temp = env::GetEnvVar("TEMP");
				const NkString c = (cache != nullptr && cache[0] != '\0')
									   ? NkString(cache)
									   : NkString::Format("%s\\nkscripting", temp != nullptr ? temp : ".");
				CopierM(gCache, sizeof(gCache), c.CStr());
				(void)NkDirectory::CreateRecursive(gCache);
				gM.mono_set_dirs(NkString::Format("%s\\lib", dossier).CStr(), NkString::Format("%s\\etc", dossier).CStr());
				gM.mono_config_parse(nullptr);
				MonoDomain *d = gM.mono_jit_init("NkScripting");
				if (d == nullptr) {
					CopierM(gErreurMono, sizeof(gErreurMono), "mono_jit_init a échoué");
					return false;
				}
				// Le compilateur (mcs.exe) et l'écrivain de ses messages.
				MonoAssembly *mcs = gM.mono_domain_assembly_open(d, NkString::Format("%s\\lib\\mono\\4.5\\mcs.exe", dossier).CStr());
				MonoImage *imcs = mcs != nullptr ? gM.mono_assembly_get_image(mcs) : nullptr;
				MonoClass *entree = imcs != nullptr ? gM.mono_class_from_name(imcs, "Mono.CSharp", "CompilerCallableEntryPoint") : nullptr;
				gCompiler = entree != nullptr ? gM.mono_class_get_method_from_name(entree, "InvokeCompiler", 2) : nullptr;
				gEcrivain = gM.mono_class_from_name(gM.mono_get_corlib(), "System.IO", "StringWriter");
				gEcrivainNeuf = gEcrivain != nullptr ? gM.mono_class_get_method_from_name(gEcrivain, ".ctor", 0) : nullptr;
				if (gCompiler == nullptr || gEcrivainNeuf == nullptr) {
					CopierM(gErreurMono, sizeof(gErreurMono), "Mono sans son compilateur C# (lib\\mono\\4.5\\mcs.exe)");
					return false;
				}
				// (csharp-mobile-web-2) les douze mono_add_internal_call d'ici, déplacés tels quels dans PoserAppelsInternes
				// (commune à Android).
				PoserAppelsInternes();
				gDomaine = d;
				return true;
			}
#endif

		} // namespace

		NkMachineScript *NkCreerMachineMono() noexcept {
			return new NkMachineMono();
		}

#else // ni Windows ni Android : refusé en le disant

		namespace {
			class NkMachineMonoAbsente final : public NkMachineScript {
				public:
					NkMachineMonoAbsente() noexcept {
						// NoterErreur("C# : Mono chargé à l'exécution, Windows seulement pour l'instant"); (avant le 02/12/2026,
						// csharp-mobile-web-2 : Android s'y ajoute)
						NoterErreur("C# : Mono chargé à l'exécution, Windows et Android seulement pour l'instant");
					}
					const char *Langage() const noexcept override {
						return "cs";
					}
					bool Prete() const noexcept override {
						return false;
					}
					bool PoserNatives(const char *, const char *, const NkNative *, uint32) noexcept override {
						return false;
					}
					bool Charger(const char *, const char *) noexcept override {
						return false;
					}
					bool ConnaitClasse(const char *) const noexcept override {
						return false;
					}
					void *Creer(const char *) noexcept override {
						return nullptr;
					}
					void Liberer(void *) noexcept override {
					}
					NkAppel Appeler(void *, const char *, const NkValeur *, uint32) noexcept override {
						return NkAppel::NK_ABSENTE;
					}
			};
		} // namespace

		NkMachineScript *NkCreerMachineMono() noexcept {
			return new NkMachineMonoAbsente();
		}

#endif

		// ── (02/12/2026, scripts-communs-8) LIVRER Mono avec un jeu (voir NkMachineMono.h) ──────────────────────────────
		namespace {
			void CopierLivraison(char *dst, uint32 taille, const char *src) noexcept {
				if (dst == nullptr || taille == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < taille; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}

			/// Le sous-ensemble MESURÉ le 02/12/2026 (19 Mo sur 612) : voir NkMachineMono.h.
			const char *const kMonoFichiersLivres[] = {
				"bin/mono-2.0-sgen.dll",
				"lib/mono/4.5/mscorlib.dll",
				"lib/mono/4.5/mcs.exe",
				"lib/mono/4.5/System.dll",
				"lib/mono/4.5/System.Core.dll",
				"lib/mono/4.5/System.Xml.dll",
				"etc/mono/config",
			};
			constexpr uint32 kMonoNbFichiersLivres =
				static_cast<uint32>(sizeof(kMonoFichiersLivres) / sizeof(kMonoFichiersLivres[0]));
		} // namespace

		void NkMonoPoserDossier(const char *dossier) noexcept {
			CopierLivraison(gMonoDossierPose, sizeof(gMonoDossierPose), dossier);
		}

		bool NkMonoTrouverDossier(char *dossier, uint32 taille) noexcept {
#if defined(_WIN32)
			return TrouverMono(dossier, taille);
#else
			CopierLivraison(dossier, taille, "");
			return false;
#endif
		}

		uint32 NkMonoNombreFichiersLivres() noexcept {
			return kMonoNbFichiersLivres;
		}

		const char *NkMonoFichierLivre(uint32 i) noexcept {
			return i < kMonoNbFichiersLivres ? kMonoFichiersLivres[i] : nullptr;
		}

		bool NkMonoLivrer(const char *destination, uint64 *octets, char *erreur, uint32 taille) noexcept {
			if (octets != nullptr) {
				*octets = 0u;
			}
			CopierLivraison(erreur, taille, "");
			if (destination == nullptr || destination[0] == '\0') {
				CopierLivraison(erreur, taille, "dossier de destination vide");
				return false;
			}
			char source[260] = {};
			if (!NkMonoTrouverDossier(source, sizeof(source))) {
				CopierLivraison(erreur, taille,
								NkString::Format("Mono introuvable sur cette machine (cherche : %s ; NK_MONO_DOSSIER le nomme)",
												 source)
									.CStr());
				return false;
			}
			uint64 total = 0u;
			for (uint32 i = 0; i < kMonoNbFichiersLivres; ++i) {
				const NkString rel(kMonoFichiersLivres[i]);
				const NkString de = NkString::Format("%s/%s", source, rel.CStr());
				const NkString vers = NkString::Format("%s/%s", destination, rel.CStr());
				// Le dossier parent de `vers` : tout jusqu'au dernier « / ».
				usize fin = 0u;
				for (usize k = 0; k < vers.Length(); ++k) {
					fin = vers.CStr()[k] == '/' ? k : fin;
				}
				(void)NkDirectory::CreateRecursive(NkString(vers.CStr(), fin).CStr());
				if (!NkFile::Copy(de.CStr(), vers.CStr(), true)) {
					CopierLivraison(erreur, taille, NkString::Format("copie impossible : %s -> %s", de.CStr(), vers.CStr()).CStr());
					return false;
				}
				const nk_int64 n = NkFile::GetFileSize(vers.CStr());
				total += n > 0 ? static_cast<uint64>(n) : 0u;
			}
			if (octets != nullptr) {
				*octets = total;
			}
			return true;
		}

		// ── (02/12/2026, csharp-mobile-web-2) LIVRER le C# à ANDROID (voir NkMachineMono.h) ───────────────────────────────
		namespace {
			/// Les fichiers de Mono qu'un jeu Android emporte par ABI (mesurés le 02/12/2026 : avec eux seuls, les 13
			/// scripts C# du guide tournent en interpréteur seul dans l'émulateur).
			const char *const kMonoFichiersAndroid[] = {
				"libmonosgen-2.0.so", "libSystem.Native.so", "System.Private.CoreLib.dll", "mscorlib.dll", "System.Runtime.dll",
			};
			constexpr uint32 kMonoNbFichiersAndroid =
				static_cast<uint32>(sizeof(kMonoFichiersAndroid) / sizeof(kMonoFichiersAndroid[0]));
			const char *const kAbisAndroid[] = {"arm64-v8a", "x86_64"};

			/// Vrai si `dossier`/`abi` a tous les fichiers de Mono pour Android.
			bool AbiAndroidComplete(const char *dossier, const char *abi) noexcept {
				for (uint32 i = 0u; i < kMonoNbFichiersAndroid; ++i) {
					if (!NkFile::Exists(NkString::Format("%s/%s/%s", dossier, abi, kMonoFichiersAndroid[i]).CStr())) {
						return false;
					}
				}
				return true;
			}
		} // namespace

		void NkMonoPoserSortiePrecompilee(const char *dossier) noexcept {
			CopierLivraison(gSortiePrecompilee, sizeof(gSortiePrecompilee), dossier);
		}

		namespace {
			// (03/12/2026, csharp-mobile-web-4) Le dossier de Mono pour Android livré avec l'éditeur (posé par lui).
			char gMonoAndroidPose[400] = {};
		} // namespace

		void NkMonoPoserDossierAndroid(const char *dossier) noexcept {
			CopierLivraison(gMonoAndroidPose, sizeof(gMonoAndroidPose), dossier);
		}

		bool NkMonoTrouverDossierAndroid(char *dossier, uint32 taille) noexcept {
			const char *v = env::GetEnvVar("NK_MONO_ANDROID_DOSSIER");
			const char *la = env::GetEnvVar("LOCALAPPDATA");
			// Avant le 03/12/2026 (csharp-mobile-web-4) : la variable, sinon %LOCALAPPDATA% seul.
			const NkString profil = NkString::Format("%s/Nkentseu/mono-android/10.0.15", la != nullptr ? la : ".");
			if (v != nullptr && v[0] != '\0' && !MutationCmw4("cmw4_variable_non_souveraine")) {
				CopierLivraison(dossier, taille, v); // la variable est SEULE lue (un banc simule ainsi un Mono absent)
				return AbiAndroidComplete(v, kAbisAndroid[0]) || AbiAndroidComplete(v, kAbisAndroid[1]);
			}
			// Le dossier de l'éditeur (NkMonoPoserDossierAndroid). Contre-épreuve : NK_WS_MUTATION=cmw4_sans_dossier_editeur.
			if (gMonoAndroidPose[0] != '\0' && !MutationCmw4("cmw4_sans_dossier_editeur")) {
				CopierLivraison(dossier, taille, gMonoAndroidPose);
				if (AbiAndroidComplete(gMonoAndroidPose, kAbisAndroid[0]) || AbiAndroidComplete(gMonoAndroidPose, kAbisAndroid[1])) {
					return true;
				}
			}
			const bool trouve = AbiAndroidComplete(profil.CStr(), kAbisAndroid[0]) || AbiAndroidComplete(profil.CStr(), kAbisAndroid[1]);
			if (trouve || gMonoAndroidPose[0] == '\0' || MutationCmw4("cmw4_sans_dossier_editeur")) {
				CopierLivraison(dossier, taille, profil.CStr());
			} else {
				// rien nulle part : le message nomme les deux dossiers cherchés
				CopierLivraison(dossier, taille, NkString::Format("%s, puis %s", gMonoAndroidPose, profil.CStr()).CStr());
			}
			return trouve;
		}

		uint64 NkMonoEmpreinteAndroid(const char *abi, const char *fichier, uint64 *octets) noexcept {
			for (uint32 i = 0u; i < kNbEmpreintesMonoAndroid; ++i) {
				if (MemeTexte(kEmpreintesMonoAndroid[i].abi, abi) && MemeTexte(kEmpreintesMonoAndroid[i].fichier, fichier)) {
					if (octets != nullptr) {
						*octets = kEmpreintesMonoAndroid[i].octets;
					}
					return kEmpreintesMonoAndroid[i].fnv;
				}
			}
			if (octets != nullptr) {
				*octets = 0u;
			}
			return 0u;
		}

		bool NkMonoCopierSiEmpreinteDiffere(const char *de, const char *vers, uint64 attendue, char *raison,
											uint32 taille) noexcept {
			CopierTexte(raison, taille, "");
			const nk_int64 n = NkFile::GetFileSize(de);
			if (n <= 0) {
				CopierTexte(raison, taille, NkString::Format("%s absent", de != nullptr ? de : "?").CStr());
				return false;
			}
			// Contre-épreuve NK_WS_MUTATION=cmw4_copie_par_taille : l'ancienne règle (la taille seule).
			if (MutationCmw4("cmw4_copie_par_taille") && NkFile::GetFileSize(vers) == n) {
				return true;
			}
			const NkString carnet = NkString::Format("%s.fnv", vers);
			NkVector<nk_uint8> octets;
			uint64 voulue = attendue;
			if (voulue == 0u) {
				octets = NkFile::ReadAllBytes(de);
				if (static_cast<nk_int64>(octets.Size()) != n) {
					CopierTexte(raison, taille, NkString::Format("%s illisible", de).CStr());
					return false;
				}
				voulue = FnvDesOctets(octets);
			}
			if (NkFile::GetFileSize(vers) == n && NkFile::Exists(carnet.CStr())) {
				NkString lu = NkFile::ReadAllText(carnet.CStr());
				lu.Trim();
				if (lu == Hex16(voulue)) {
					return true; // même contenu, déjà copié : rien n'est relu ni réécrit
				}
			}
			if (octets.Empty()) {
				octets = NkFile::ReadAllBytes(de);
			}
			if (static_cast<nk_int64>(octets.Size()) != n) {
				CopierTexte(raison, taille, NkString::Format("%s illisible", de).CStr());
				return false;
			}
			const uint64 lue = FnvDesOctets(octets);
			if (lue != voulue) {
				CopierTexte(raison, taille,
							NkString::Format("%s : empreinte fausse (%s au lieu de %s)", de, Hex16(lue).CStr(), Hex16(voulue).CStr())
								.CStr());
				return false;
			}
			(void)NkFile::Delete(carnet.CStr()); // un carnet ne survit jamais à son fichier
			if (!NkFile::WriteAllBytes(vers, octets) || !NkFile::WriteAllText(carnet.CStr(), Hex16(voulue).CStr())) {
				CopierTexte(raison, taille, NkString::Format("%s : écriture impossible", vers != nullptr ? vers : "?").CStr());
				return false;
			}
			return true;
		}

		uint32 NkMonoNombreFichiersAndroid() noexcept {
			return kMonoNbFichiersAndroid;
		}

		const char *NkMonoFichierAndroid(uint32 i) noexcept {
			return i < kMonoNbFichiersAndroid ? kMonoFichiersAndroid[i] : nullptr;
		}

		bool NkMonoLivrerAndroid(const char *destination, const char *const *abis, uint32 nombreAbis, uint64 *octets,
								 char *erreur, uint32 taille) noexcept {
			if (octets != nullptr) {
				*octets = 0u;
			}
			CopierLivraison(erreur, taille, "");
			if (destination == nullptr || destination[0] == '\0') {
				CopierLivraison(erreur, taille, "dossier de destination vide");
				return false;
			}
			char source[260] = {};
			if (!NkMonoTrouverDossierAndroid(source, sizeof(source))) {
				CopierLivraison(erreur, taille,
								NkString::Format("Mono pour Android introuvable sur cette machine (cherche : %s ; "
												 "NK_MONO_ANDROID_DOSSIER le nomme)",
												 source)
									.CStr());
				return false;
			}
			const char *const *liste = abis != nullptr ? abis : kAbisAndroid;
			const uint32 nb = abis != nullptr ? nombreAbis : 2u;
			uint64 total = 0u;
			for (uint32 a = 0u; a < nb; ++a) {
				const char *abi = liste[a] != nullptr ? liste[a] : "";
				const NkString dossier = NkString::Format("%s/android/%s", destination, abi);
				(void)NkDirectory::CreateRecursive(dossier.CStr());
				for (uint32 i = 0u; i < kMonoNbFichiersAndroid; ++i) {
					const NkString de = NkString::Format("%s/%s/%s", source, abi, kMonoFichiersAndroid[i]);
					const NkString vers = NkString::Format("%s/%s", dossier.CStr(), kMonoFichiersAndroid[i]);
					// (03/12/2026, csharp-mobile-web-4) L'EMPREINTE avant la copie : la taille et le FNV-1a 64 du contenu
					// doivent être ceux de la table (le Mono officiel 10.0.15). Avant : NkFile::Copy(de, vers, true) sans
					// rien vérifier. Contre-épreuve : NK_WS_MUTATION=cmw4_sans_verif_empreinte.
					uint64 octetsAttendus = 0u;
					const uint64 attendue = NkMonoEmpreinteAndroid(abi, kMonoFichiersAndroid[i], &octetsAttendus);
					const NkVector<nk_uint8> contenu = NkFile::ReadAllBytes(de.CStr());
					if (contenu.Empty()) {
						CopierLivraison(erreur, taille,
										NkString::Format("Mono pour Android (%s) : %s absent ou illisible", abi, de.CStr()).CStr());
						return false;
					}
					const uint64 lue = FnvDesOctets(contenu);
					if (!MutationCmw4("cmw4_sans_verif_empreinte") &&
						(attendue == 0u || lue != attendue || static_cast<uint64>(contenu.Size()) != octetsAttendus)) {
						CopierLivraison(erreur, taille,
										NkString::Format("Mono pour Android (%s) : %s n'est pas le Mono 10.0.15 livre avec "
														 "l'editeur (empreinte %s, %llu octets ; attendue %s, %llu octets) : refuse",
														 abi, de.CStr(), Hex16(lue).CStr(),
														 static_cast<unsigned long long>(contenu.Size()), Hex16(attendue).CStr(),
														 static_cast<unsigned long long>(octetsAttendus))
											.CStr());
						return false;
					}
					if (!NkFile::WriteAllBytes(vers.CStr(), contenu)) {
						CopierLivraison(erreur, taille,
										NkString::Format("Mono pour Android (%s) : copie impossible : %s -> %s", abi, de.CStr(),
														 vers.CStr())
											.CStr());
						return false;
					}
					total += static_cast<uint64>(contenu.Size());
				}
			}
			// (03/12/2026, csharp-mobile-web-4) LA LICENCE PART AVEC MONO (MIT : la notice dans toute copie) :
			// mono/android/LICENSE.TXT, et THIRD-PARTY-NOTICES.TXT s'il est livré.
			const char *const licences[2] = {"LICENSE.TXT", "THIRD-PARTY-NOTICES.TXT"};
			for (uint32 l = 0u; l < 2u; ++l) {
				const NkString de = NkString::Format("%s/%s", source, licences[l]);
				const NkString vers = NkString::Format("%s/android/%s", destination, licences[l]);
				if (!NkFile::Exists(de.CStr())) {
					if (l == 0u) {
						CopierLivraison(erreur, taille,
										NkString::Format("Mono pour Android sans sa licence (%s absent) : refuse", de.CStr()).CStr());
						return false;
					}
					continue;
				}
				if (!NkFile::Copy(de.CStr(), vers.CStr(), true)) {
					CopierLivraison(erreur, taille, NkString::Format("copie impossible : %s -> %s", de.CStr(), vers.CStr()).CStr());
					return false;
				}
				const nk_int64 n = NkFile::GetFileSize(vers.CStr());
				total += n > 0 ? static_cast<uint64>(n) : 0u;
			}
			if (octets != nullptr) {
				*octets = total;
			}
			return true;
		}

	} // namespace scripting
} // namespace nkentseu
