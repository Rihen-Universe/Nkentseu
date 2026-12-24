// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkMonoMachine : voir NkMonoMachine.h. Mono reste tiers et HORS du dépôt : ouvert à l'exécution, jamais lié.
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

		// (02/12/2026, scripts-communs-8) Le dossier de Mono POSÉ par le jeu (NkMonoSetFolder), lu avant tout autre.
		namespace {
			char gMonoFolderSet[260] = {};

			// ── (02/12/2026, csharp-mobile-web-2) LA PRÉCOMPILATION : le nom d'une bibliothèque par son empreinte ──────
			// Sous Windows, l'export range chaque bibliothèque compilée sous « base_EMPREINTE.dll » (dossier posé par
			// NkMonoSetPrecompiledOutput, ou NK_MONO_SORTIE_PRECOMPILEE) ; sur Android, la machine calcule le même nom
			// et charge ce fichier. Le même code des deux côtés : c'est lui qui garantit le même nom.
			char gPrecompiledOutput[260] = {};

			// ── (03/12/2026, csharp-mobile-web-4) LES EMPREINTES DE MONO POUR ANDROID ───────────────────────────────────
			// Le Mono officiel de .NET 10.0.15 (paquets NuGet Microsoft.NETCore.App.Runtime.Mono.android-arm64 et -x64,
			// SHA-512 vérifié contre le catalogue NuGet, licence MIT) : la taille et l'empreinte FNV-1a 64 du CONTENU de
			// chaque fichier, par ABI (Tests/agents_14-10/csharp_mw/mw4/empreintes.py). L'export refuse un Mono dont un
			// fichier diffère ; le joueur Android recopie un fichier interne qui n'a pas cette empreinte. Un autre Mono est
			// une autre version : un autre dossier (mono-android/<version>) et cette table refaite.
			struct NkMonoFingerprint {
				const char *abi;
				const char *file;
				uint64 bytes;
				uint64 fnv;
			};
			const NkMonoFingerprint kMonoAndroidFingerprints[] = {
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
			constexpr uint32 kMonoAndroidFingerprintCount =
				static_cast<uint32>(sizeof(kMonoAndroidFingerprints) / sizeof(kMonoAndroidFingerprints[0]));

			bool SameText(const char *a, const char *b) noexcept {
				uint32 i = 0u;
				for (; a != nullptr && b != nullptr && a[i] != '\0' && a[i] == b[i]; ++i) {
				}
				return a != nullptr && b != nullptr && a[i] == b[i];
			}

			/// Vrai si NK_WS_MUTATION vaut exactement `a` (les contre-épreuves de csharp-mobile-web-4, toutes plateformes).
			bool MutationCmw4(const char *a) noexcept {
				return SameText(env::GetEnvVar("NK_WS_MUTATION"), a);
			}

			/// FNV-1a 64 de TOUS les octets (le contenu d'un fichier binaire ; FnvAdd, plus bas, saute les « \r »).
			uint64 FnvOfBytes(const NkVector<nk_uint8> &o) noexcept {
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
				const char *const digits = "0123456789abcdef";
				char hex[17];
				for (uint32 i = 0u; i < 16u; ++i) {
					hex[i] = digits[(h >> (60u - 4u * i)) & 0xFull];
				}
				hex[16] = '\0';
				return NkString(hex);
			}

			void CopyText(char *dst, uint32 size, const char *src) noexcept {
				if (dst == nullptr || size == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < size; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}
#if defined(_WIN32) || defined(__ANDROID__) // ailleurs, rien ne s'en sert (zéro avertissement)
			/// Les classes parentes référencées par une bibliothèque, au plus (le compilateur et l'empreinte en tiennent
			/// compte autant).
			constexpr uint32 kMaxOtherCs = 8u;

			bool NamedMutation(const char *a) noexcept {
				const char *m = env::GetEnvVar("NK_WS_MUTATION");
				uint32 i = 0u;
				for (; m != nullptr && m[i] != '\0' && m[i] == a[i]; ++i) {
				}
				return m != nullptr && m[i] == '\0' && a[i] == '\0';
			}

			/// Le nom d'une bibliothèque sans son dossier ni « .dll » (« C:\c\NkPont_0a1b.dll » -> « NkPont_0a1b »).
			NkString LibraryName(const char *path) noexcept {
				const char *d = path != nullptr ? path : "";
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
			void FnvAdd(uint64 &h, const char *s) noexcept {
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
			NkString PrecompiledName(const char *base, const char *source, const char *reference,
								   const NkVector<NkString> *others) noexcept {
				uint64 h = 14695981039346656037ull;
				FnvAdd(h, source);
				if (!NamedMutation("cmw2_empreinte_sans_refs")) {
					if (reference != nullptr) {
						FnvAdd(h, "\n");
						FnvAdd(h, LibraryName(reference).CStr());
					}
					for (usize k = 0u; others != nullptr && k < others->Size() && k < kMaxOtherCs; ++k) {
						FnvAdd(h, "\n");
						FnvAdd(h, LibraryName((*others)[k].CStr()).CStr());
					}
				}
				if (NamedMutation("cmw2_empreinte_fausse")) {
					FnvAdd(h, "!");
				}
				const char *const digits = "0123456789abcdef";
				char hex[17];
				for (uint32 i = 0u; i < 16u; ++i) {
					hex[i] = digits[(h >> (60u - 4u * i)) & 0xFull];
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
#define NK_MONO_FUNCTIONS(X)                                                                                           \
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
#define NK_MONO_FUNCTIONS_ANDROID(X)                                                                                   \
	X(void, mono_set_assemblies_path, (const char *))                                                                  \
	X(int, monovm_initialize, (int, const char **, const char **))                                                     \
	X(void, mono_jit_set_aot_mode, (int))

			struct MonoFunctions {
#define NK_MONO_FIELD(r, n, a) r(*n) a = nullptr;
					NK_MONO_FUNCTIONS(NK_MONO_FIELD)
#if defined(__ANDROID__)
					NK_MONO_FUNCTIONS_ANDROID(NK_MONO_FIELD)
#endif
#undef NK_MONO_FIELD
			};

			MonoFunctions gM;
			bool gMonoTried = false;
			MonoDomain *gDomain = nullptr;
			char gMonoError[NkScriptMachine::kErrorSize] = {};
#if !defined(__ANDROID__) // (csharp-mobile-web-2) le compilateur C# et son cache : Windows seulement
			MonoMethod *gCompiler = nullptr;	   // Mono.CSharp.CompilerCallableEntryPoint.InvokeCompiler(string[], TextWriter)
			MonoClass *gWriter = nullptr;		   // System.IO.StringWriter
			MonoMethod *gNewWriter = nullptr;   // son constructeur sans argument
			char gCache[260] = {};
			uint32 gCompilations = 0u;
#else
			// (csharp-mobile-web-2) Android. gAssets : le dossier « mono » des données du jeu (les assets de l'APK, ou le
			// dossier posé) ; gInternal : la copie que Mono lit (/data/data/<paquet>/files/nkmono) ; gSearchPath : le même,
			// suivi de « : » (NATIVE_DLL_SEARCH_DIRECTORIES).
			char gAssets[260] = {};
			char gInternal[260] = {};
			char gSearchPath[264] = {};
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

			void CopyM(char *dst, uint32 size, const char *src) noexcept {
				if (dst == nullptr || size == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < size; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}

			/// Le texte d'un objet de Mono (une exception, un StringWriter), dans `dst`.
			void TextOf(MonoObject *o, char *dst, uint32 size) noexcept {
				MonoObject *exc = nullptr;
				MonoString *s = o != nullptr ? gM.mono_object_to_string(o, &exc) : nullptr;
				char *u = s != nullptr ? gM.mono_string_to_utf8(s) : nullptr;
				CopyM(dst, size, u != nullptr ? u : "exception C# (sans texte)");
				if (u != nullptr) {
					gM.mono_free(u);
				}
			}

#if defined(__ANDROID__)
			/// (02/12/2026, csharp-mobile-web-2) Copie `de` (un fichier des données du jeu : NkFile lit les assets de
			/// l'APK) vers `vers` (le dossier interne, que Mono lit). Une copie de même taille déjà là est gardée (le
			/// nom d'un script porte son empreinte ; les fichiers de Mono changent de taille avec leur version).
			/// Faux si `de` est absent ou vide, ou si l'écriture échoue.
			/// (03/12/2026, csharp-mobile-web-4) Par l'EMPREINTE (NkMonoCopyIfFingerprintDiffers) : `attendue` est celle de
			/// la table pour un fichier de Mono, 0 pour une bibliothèque précompilée ; `raison` reçoit la cause d'un refus.
			/// Avant :
			///   const nk_int64 n = NkFile::GetFileSize(de); if (n <= 0) { return false; }
			///   if (NkFile::GetFileSize(vers) == n) { return true; }   // la taille SEULE
			///   const NkVector<nk_uint8> octets = NkFile::ReadAllBytes(de);
			///   return static_cast<nk_int64>(octets.Size()) == n && NkFile::WriteAllBytes(vers, octets);
			bool CopyAsset(const char *of, const char *to, uint64 expected, char *reason, uint32 size) noexcept {
				return NkMonoCopyIfFingerprintDiffers(of, to, expected, reason, size);
			}

			/// Le dossier interne de l'application : NK_MONO_DOSSIER_INTERNE (une sonde lancée par adb shell), sinon
			/// /data/data/<paquet>/files/nkmono, le paquet lu dans /proc/self/cmdline (jusqu'à « : ») ; sans paquet
			/// lisible : /data/local/tmp/nkmono.
			void InternalFolder(char *dst, uint32 size) noexcept {
				const char *v = env::GetEnvVar("NK_MONO_DOSSIER_INTERNE");
				if (v != nullptr && v[0] != '\0') {
					CopyM(dst, size, v);
					return;
				}
				char package[200] = {};
				NkFile f;
				if (f.Open("/proc/self/cmdline", NkFileMode::NK_READ_BINARY)) {
					const usize readCount = f.Read(package, sizeof(package) - 1u);
					f.Close();
					package[readCount < sizeof(package) ? readCount : sizeof(package) - 1u] = '\0';
				}
				bool valid = package[0] != '\0' && package[0] != '/' && package[0] != '.';
				for (uint32 i = 0u; valid && package[i] != '\0'; ++i) {
					if (package[i] == ':') {
						package[i] = '\0';
						break;
					}
					const char c = package[i];
					valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_';
				}
				CopyM(dst, size,
						valid ? NkString::Format("/data/data/%s/files/nkmono", package).CStr() : "/data/local/tmp/nkmono");
			}
#endif

			bool InitializeMono() noexcept;

			class NkMonoMachine;
			NkMonoMachine *gCurrent = nullptr; // la machine dont un appel est en cours (les appels internes la lisent)

			/// (02/12/2026, scripts-communs-6) Contre-épreuve NK_WS_MUTATION=sc6_cs_courante : un appel ne rend plus
			/// la machine courante à l'appelant (une native de A qui appelle B laisse B courante).
			bool CurrentMutation() noexcept {
				static int read = -1;
				if (read < 0) {
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *a = "sc6_cs_courante";
					uint32 i = 0u;
					for (; m != nullptr && m[i] != '\0' && m[i] == a[i]; ++i) {
					}
					read = (m != nullptr && m[i] == '\0' && a[i] == '\0') ? 1 : 0;
				}
				return read == 1;
			}

			/// (02/12/2026, scripts-communs-10) Contre-épreuve NK_WS_MUTATION=sc10_mono_recharge_compte : un rechargement
			/// ne reprend plus la place du script de même nom (l'ancien défaut : chaque chargement use une place).
			bool MutationReloadCount() noexcept {
				static int read = -1;
				if (read < 0) {
					const char *m = env::GetEnvVar("NK_WS_MUTATION");
					const char *a = "sc10_mono_recharge_compte";
					uint32 i = 0u;
					for (; m != nullptr && m[i] != '\0' && m[i] == a[i]; ++i) {
					}
					read = (m != nullptr && m[i] == '\0' && a[i] == '\0') ? 1 : 0;
				}
				return read == 1;
			}

			// Le module C# commun : la valeur, le pont (appels internes) et l'appel d'une méthode par son nom.
			// %s : le nom du module (« Unkeny »), %s : la classe de base (« Script »). Les natives suivent.
			const char *const kCsBridge =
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
				// (10/12/2026, nkora-lua-7) LA VALEUR RENDUE (CallWithValue) : après l'appel, les poses sont vidées
				// puis, si la méthode rend quelque chose, sa valeur est posée (le C++ lit mPosted[0]). Avant :
				// "      try { m.Invoke(o, a); return 1; }\n"
				"      try { object r = m.Invoke(o, a); Vider(); if (m.ReturnType != typeof(void)) PoserObjet(r); return 1; }\n"
				"      catch (TargetInvocationException e) { Erreur((e.InnerException ?? e).Message); return -1; }\n"
				"      catch (Exception e) { Erreur(e.Message); return -1; }\n"
				"    }\n"
				"  }\n"
				"}\n"
				"public static class %s {\n"
				"  public class %s { }\n";

			class NkMonoMachine final : public NkScriptMachine {
				public:
					static constexpr uint32 kMaxImages = 64u;
					static constexpr uint32 kMaxArgs = 16u;

					NkMonoMachine() noexcept {
						if (!InitializeMono()) {
							SetError(gMonoError);
						}
					}
					~NkMonoMachine() noexcept override {
						// Mono ne décharge pas un assemblage du domaine racine : les images restent (le cache aussi).
						ClearPosted();
					}

					const char *Language() const noexcept override {
						return "cs";
					}
					bool IsReady() const noexcept override {
						return gDomain != nullptr && mBridge != nullptr;
					}

					bool SetNatives(const char *module, const char *declare, const NkNative *natives,
									  uint32 count) noexcept override {
						if (gDomain == nullptr || module == nullptr) {
							return false;
						}
						if (!AcceptNatives(module, natives, count, mNativeCount)) {
							return false; // (07/12/2026, ukblob-langages-8) le plafond, nomme (LastError)
						}
						NkString cs = NkString::Format(kCsBridge, module, declare != nullptr ? declare : "Script");
						for (uint32 i = 0u; i < count && mNativeCount < kMaxNatives; ++i) {
							if (natives[i].name == nullptr || natives[i].function == nullptr) {
								continue;
							}
							mNatives[mNativeCount] = natives[i];
							cs.Append(NkString::Format("  public static NkScripting.Valeur %s(params object[] a) { return "
													   "NkScripting.Pont.Appeler(%u, a); }\n",
													   natives[i].name, static_cast<unsigned int>(mNativeCount)));
							++mNativeCount;
						}
						cs.Append("}\n");
						MonoImage *img = Compiler("NkPont", cs.CStr(), nullptr, mBridgePath, sizeof(mBridgePath));
						if (img == nullptr) {
							return false;
						}
						MonoClass *bridge = gM.mono_class_from_name(img, "NkScripting", "Pont");
						mCallMethod = bridge != nullptr ? gM.mono_class_get_method_from_name(bridge, "AppelerMethode", 2) : nullptr;
						if (mCallMethod == nullptr) {
							SetError("le module C# n'a pas NkScripting.Pont.AppelerMethode");
							return false;
						}
						mBridge = img;
						return true;
					}

					bool Load(const char *nameSection, const char *source) noexcept override {
						mError[0] = '\0';
						if (!IsReady() || source == nullptr) {
							SetError(gDomain == nullptr ? gMonoError : "machine C# sans son module, ou source nulle");
							return false;
						}
						// (02/12/2026, scripts-communs-10) Avant : un tableau de 64 places, et CHAQUE chargement en usait une,
						// même le rechargement d'un nom déjà chargé : au 65e chargement (64 rechargements à chaud d'un .cs,
						// ou 64 relevés du banc), « trop de scripts C# chargés dans cette machine (64) » et le C# s'arrêtait.
						//   if (mNbImages >= kMaxImages) {
						//       SetError("trop de scripts C# chargés dans cette machine (64)");
						//       return false;
						//   }
						// Maintenant : un script de même nom REPREND sa place (comme le module AngelScript de la même
						// section) ; la liste compte les scripts DIFFÉRENTS, sans plafond fixe. La mutation rend l'ancien.
						const NkString section(nameSection != nullptr ? nameSection : "script");
						if (MutationReloadCount() && mImages.Size() >= kMaxImages) {
							SetError("trop de scripts C# chargés dans cette machine (64)");
							return false;
						}
						char base[64];
						BaseOf(nameSection, base, sizeof(base));
						char path[300];
						// (02/12/2026, scripts-communs-11) L'HÉRITAGE ENTRE FICHIERS : « class Niveau : NiveauBase » dont la
						// base vit dans un AUTRE script (son assemblage) : l'héritier est compilé avec la référence au
						// fichier compilé de la base (-r:), comme un projet .NET référence une bibliothèque. La classe
						// parente est alors LE type de la base (une seule copie). La base doit être chargée avant (l'hôte
						// s'en charge : NkScriptsTexte). Contre-épreuve : NK_WS_MUTATION=sc11_cs_sans_parent (pas de
						// référence) -> CS0246, (her1) et le G06 C# ROUGES.
						char parent[64];
						char className[64];
						NkSectionClassName(nameSection, className, sizeof(className));
						NkVector<NkString> ancestors; // copiés : mImages peut bouger plus bas
						if (!MutationWithoutParent() && NkClassParent(source, className, "cs", parent, sizeof(parent))) {
							for (usize i = mImages.Size(); i > 0u; --i) {
								const ImageCs &ip = mImages[i - 1u];
								if (gM.mono_class_from_name(ip.image, "", parent) != nullptr && !ip.dll.Empty()) {
									ancestors.PushBack(ip.dll);
									for (usize a = 0u; a < ip.ancestors.Size(); ++a) {
										ancestors.PushBack(ip.ancestors[a]);
									}
									break;
								}
							}
						}
						MonoImage *img = Compiler(base, source, mBridgePath, path, sizeof(path), &ancestors);
						if (img == nullptr) {
							// L'erreur du compilateur nomme le fichier du cache ; on y ajoute le nom du script.
							char e[kErrorSize];
							CopyM(e, sizeof(e), mError);
							SetError(NkString::Format("%s : %s", nameSection != nullptr ? nameSection : "script", e).CStr());
							return false;
						}
						// (scripts-communs-10) avant : `mImages[mNbImages++] = img;`. Le script de même nom est retiré de son
						// rang (ses instances vivantes gardent leur classe : Mono ne décharge rien du domaine racine) et le
						// nouveau va en fin : le plus récent gagne toujours la recherche d'une classe (Classe).
						// Un échec de compilation (plus haut) laisse l'ancien en place : le jeu continue avec lui.
						for (usize k = 0u; !MutationReloadCount() && k < mImages.Size(); ++k) {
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
						ic.dll = NkString(path);
						ic.ancestors = ancestors;
						mImages.PushBack(ic);
						return true;
					}

					static bool MutationWithoutParent() noexcept {
						static int read = -1;
						if (read < 0) {
							const char *m = env::GetEnvVar("NK_WS_MUTATION");
							read = (m != nullptr && NkString(m) == "sc11_cs_sans_parent") ? 1 : 0;
						}
						return read == 1;
					}

					bool HasClass(const char *className) const noexcept override {
						return Class(className) != nullptr;
					}

					void *Create(const char *className) noexcept override {
						MonoClass *c = Class(className);
						if (c == nullptr) {
							SetError("classe C# inconnue (public class Nom : Unkeny.Script la déclare)");
							return nullptr;
						}
						NkMonoMachine *before = gCurrent;
						gCurrent = this;
						MonoObject *o = gM.mono_object_new(gDomain, c);
						MonoMethod *ctor = o != nullptr ? gM.mono_class_get_method_from_name(c, ".ctor", 0) : nullptr;
						MonoObject *exc = nullptr;
						if (ctor != nullptr) {
							(void)gM.mono_runtime_invoke(ctor, o, nullptr, &exc);
						}
						gCurrent = before;
						if (o == nullptr || exc != nullptr) {
							if (exc != nullptr) {
								TextOf(exc, mError, kErrorSize);
							} else {
								SetError("mono_object_new a échoué");
							}
							return nullptr;
						}
						const uint32 h = gM.mono_gchandle_new(o, 0);
						// (scripts-communs-6) avant : `return h != 0u ? (void *)h : nullptr;` -- un handle libéré puis
						// relu (Appeler après Liberer) est indéfini chez Mono. Maintenant une CASE à génération : une
						// instance libérée ne se relit jamais (NK_CallResult_Missing), même si Mono réutilise le handle.
						if (h == 0u) {
							return nullptr;
						}
						uint32 k = 0u;
						if (!mFree.Empty()) {
							k = mFree.Back();
							mFree.PopBack();
						} else {
							k = static_cast<uint32>(mSlots.Size());
							mSlots.PushBack(CsSlot());
						}
						mSlots[k].handle = h;
						mSlots[k].generation = mSlots[k].generation + 1u;
						const uint64 key = (static_cast<uint64>(mSlots[k].generation) << 32u) | static_cast<uint64>(k + 1u);
						return reinterpret_cast<void *>(static_cast<uintptr>(key));
					}

					void Release(void *instance) noexcept override {
						CsSlot *c = Slot(instance);
						if (gDomain != nullptr && c != nullptr) {
							gM.mono_gchandle_free(c->handle);
							c->handle = 0u;
							mFree.PushBack(static_cast<uint32>(c - &mSlots[0]));
						}
					}

					NkCallResult Call(void *instance, const char *method, const NkValue *args,
									uint32 count) noexcept override {
						const NkCallResult a = CallBridge(instance, method, args, count);
						ClearPosted(); // (nkora-lua-7) la valeur rendue que le pont a posée : personne ne la lit ici
						return a;
					}
					/// (10/12/2026, nkora-lua-7) La valeur rendue : le pont C# (AppelerMethode) vide les poses après
					/// l'appel puis pose la valeur de la méthode si elle en rend une ; elle est la pose 0.
					NkCallResult CallWithValue(void *instance, const char *method, const NkValue *args, uint32 count,
											  NkValue &output) noexcept override {
						output = NkValue();
						const NkCallResult a = CallBridge(instance, method, args, count);
						if (a == NkCallResult::NK_CallResult_Done && mPostedCount > 0u) {
							output = KeepReturnedValue(mPosted[0]); // le texte (mono_string_to_utf8) est copié avant ClearPosted
						}
						ClearPosted();
						return a;
					}
					/// (nkora-lua-7) Le corps d'Appeler (inchangé).
					NkCallResult CallBridge(void *instance, const char *method, const NkValue *args, uint32 count) noexcept {
						if (!IsReady() || instance == nullptr || method == nullptr) {
							return NkCallResult::NK_CallResult_Missing;
						}
						const CsSlot *c = Slot(instance);
						MonoObject *o = c != nullptr ? gM.mono_gchandle_get_target(c->handle) : nullptr;
						if (o == nullptr) {
							return NkCallResult::NK_CallResult_Missing;
						}
						// Les arguments, lus par le C# (Pont.Arg) AVANT d'appeler la méthode : un appel imbriqué peut
						// ensuite les remplacer.
						mArgCount = count < kMaxArgs ? count : kMaxArgs;
						for (uint32 i = 0u; i < mArgCount; ++i) {
							mArgs[i] = args[i];
						}
						NkMonoMachine *before = gCurrent;
						gCurrent = this;
						MonoString *name = gM.mono_string_new(gDomain, method);
						void *params[2] = {o, name};
						MonoObject *exc = nullptr;
						MonoObject *r = gM.mono_runtime_invoke(mCallMethod, nullptr, params, &exc);
						gCurrent = CurrentMutation() ? gCurrent : before;
						if (exc != nullptr) {
							TextOf(exc, mError, kErrorSize);
							return NkCallResult::NK_CallResult_Error;
						}
						const int32 code = r != nullptr ? *static_cast<int32 *>(gM.mono_object_unbox(r)) : -1;
						return code > 0 ? NkCallResult::NK_CallResult_Done : (code == 0 ? NkCallResult::NK_CallResult_Missing : NkCallResult::NK_CallResult_Error);
					}

					// ── Les appels internes (NkScripting.Pont), sur la machine courante ───────────────────────────────
					void ClearPosted() noexcept {
						for (uint32 i = 0u; i < mPostedCount; ++i) {
							if (mPostedTexts[i] != nullptr) {
								gM.mono_free(mPostedTexts[i]);
								mPostedTexts[i] = nullptr;
							}
						}
						mPostedCount = 0u;
					}
					void Set(int32 kind, float64 x, float64 y, int64 entity, MonoString *text) noexcept {
						if (mPostedCount >= kMaxArgs) {
							return;
						}
						NkValue v;
						v.kind = kind >= 0 && kind <= 6 ? static_cast<NkValueKind>(kind) : NkValueKind::NK_ValueKind_None;
						v.x = x;
						v.y = y;
						v.entity = static_cast<uint64>(entity);
						char *u = text != nullptr ? gM.mono_string_to_utf8(text) : nullptr;
						v.text = u;
						mPostedTexts[mPostedCount] = u;
						mPosted[mPostedCount++] = v;
					}
					int32 Native(int32 k) noexcept {
						if (k < 0 || static_cast<uint32>(k) >= mNativeCount) {
							CopyM(mResultText, sizeof(mResultText), "native C# inconnue");
							ClearPosted();
							return -1;
						}
						// Les arguments passent à la pile : un appel imbriqué (Send...) peut poser les siens.
						NkValue args[kMaxArgs];
						char *texts[kMaxArgs];
						const uint32 count = mPostedCount;
						for (uint32 i = 0u; i < count; ++i) {
							args[i] = mPosted[i];
							texts[i] = mPostedTexts[i];
							mPostedTexts[i] = nullptr;
						}
						mPostedCount = 0u;
						const NkNative &f = mNatives[k];
						NkValue r;
						const bool ok = f.function(f.data, args, count, r);
						if (!ok) {
							CopyM(mResultText, sizeof(mResultText),
									NkString::Format("%s : %s", f.name, r.text != nullptr ? r.text : "refus").CStr());
						} else {
							mRes = r;
							CopyM(mResultText, sizeof(mResultText), r.kind == NkValueKind::NK_ValueKind_Text && r.text != nullptr ? r.text : "");
							mRes.text = nullptr;
						}
						for (uint32 i = 0u; i < count; ++i) {
							if (texts[i] != nullptr) {
								gM.mono_free(texts[i]);
							}
						}
						return ok ? static_cast<int32>(r.kind) : -1;
					}
					float64 Res(int32 field) const noexcept {
						return field == 1 ? mRes.y : mRes.x;
					}
					int64 ResultEntity() const noexcept {
						return static_cast<int64>(mRes.entity);
					}
					MonoString *ResultText() const noexcept {
						return gM.mono_string_new(gDomain, mResultText);
					}
					int32 ArgCount() const noexcept {
						return static_cast<int32>(mArgCount);
					}
					const NkValue *Arg(int32 i) const noexcept {
						return i >= 0 && static_cast<uint32>(i) < mArgCount ? &mArgs[i] : nullptr;
					}
					void CsError(MonoString *m) noexcept {
						char *u = m != nullptr ? gM.mono_string_to_utf8(m) : nullptr;
						SetError(u != nullptr ? u : "erreur C#");
						if (u != nullptr) {
							gM.mono_free(u);
						}
					}

				private:
					/// (scripts-communs-6) Une instance : une case (le handle de Mono) et sa génération.
					struct CsSlot {
							uint32 handle = 0u;
							uint32 generation = 0u;
					};
					/// La case vivante d'une instance ; nul : nulle, inconnue, ou libérée (génération dépassée).
					CsSlot *Slot(void *instance) noexcept {
						const uint64 key = static_cast<uint64>(reinterpret_cast<uintptr>(instance));
						const uint32 k = static_cast<uint32>(key & 0xFFFFFFFFull);
						const uint32 g = static_cast<uint32>(key >> 32u);
						if (k == 0u || k > static_cast<uint32>(mSlots.Size())) {
							return nullptr;
						}
						CsSlot &c = mSlots[k - 1u];
						return (c.handle != 0u && c.generation == g) ? &c : nullptr;
					}

					MonoClass *Class(const char *className) const noexcept {
						if (!IsReady() || className == nullptr) {
							return nullptr;
						}
						for (usize i = mImages.Size(); i > 0u; --i) { // le plus récent d'abord : un rechargement gagne
							MonoClass *c = gM.mono_class_from_name(mImages[i - 1u].image, "", className);
							if (c != nullptr) {
								return c;
							}
						}
						return nullptr;
					}

					/// Le nom de base d'un script (« Contenu/Scripts/Porte.cs » -> « Porte »), lettres et chiffres.
					static void BaseOf(const char *name, char *dst, uint32 size) noexcept {
						const char *d = name != nullptr ? name : "script";
						for (const char *p = d; *p != '\0'; ++p) {
							if (*p == '/' || *p == '\\' || *p == ':') {
								d = p + 1;
							}
						}
						uint32 n = 0u;
						for (; d[n] != '\0' && d[n] != '.' && n + 1u < size; ++n) {
							const char c = d[n];
							const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
							dst[n] = ok ? c : '_';
						}
						dst[n] = '\0';
						if (n == 0u) {
							CopyM(dst, size, "script");
						}
					}

					/// Compile `source` en une bibliothèque du cache (référence : `reference`, ou rien) et la charge.
					/// `autres` (scripts-communs-11) : les fichiers compilés des classes parentes d'un héritier (nul ou vide :
					/// aucun ; 8 au plus).
					MonoImage *Compiler(const char *base, const char *source, const char *reference, char *output,
										uint32 sizeOutput, const NkVector<NkString> *others = nullptr) noexcept {
#if defined(__ANDROID__)
						// (02/12/2026, csharp-mobile-web-2) Pas de compilateur sur le téléphone : la bibliothèque PRÉCOMPILÉE
						// par l'export, sous le nom de l'empreinte du même texte (voir PrecompiledName).
						const NkString name = PrecompiledName(base, source, reference, others);
						const NkString asset = NkString::Format("%s/scripts/%s.dll", gAssets, name.CStr());
						const NkString dll = NkString::Format("%s/%s.dll", gInternal, name.CStr());
						char reason[400] = {};
						if (!CopyAsset(asset.CStr(), dll.CStr(), 0u, reason, sizeof(reason))) {
							// (03/12/2026, csharp-mobile-web-4) la raison de la copie (absent, écriture impossible) est dite
							SetError(NkString::Format("script C# non précompilé : %s (%s ; l'export pour Android le "
														 "compile)",
														 base != nullptr ? base : "script", reason)
											.CStr());
							return nullptr;
						}
#else
						const uint32 n = ++gCompilations;
						const unsigned int pid = static_cast<unsigned int>(::GetCurrentProcessId());
						// (02/12/2026, csharp-mobile-web-2) LA PRÉCOMPILATION (NkMonoSetPrecompiledOutput) : le fichier porte
						// l'empreinte du texte (« base_EMPREINTE.dll », son assemblage aussi), dans le dossier de sortie ; déjà
						// là, il est repris sans recompiler. Sans elle, rien ne change (le cache, au numéro du processus).
						const char *precompiled = PrecompiledOutput();
						// Une référence compilée HORS de la précompilation (le module d'une machine créée avant la pose
						// du dossier, une parente chargée avant) donnerait un nom que le téléphone ne calcule pas : refus
						// nommé, jamais un fichier faux en silence.
						const char *outsidePrecompilation = nullptr;
						if (precompiled != nullptr && reference != nullptr && !InFolder(reference, precompiled)) {
							outsidePrecompilation = reference;
						}
						for (usize k = 0u; precompiled != nullptr && others != nullptr && k < others->Size(); ++k) {
							if (outsidePrecompilation == nullptr && !InFolder((*others)[k].CStr(), precompiled)) {
								outsidePrecompilation = (*others)[k].CStr();
							}
						}
						if (outsidePrecompilation != nullptr && !NamedMutation("cmw2_precompile_sans_garde")) {
							SetError(NkString::Format("précompilation C# de %s : la bibliothèque référencée %s a été compilée "
														 "hors du dossier de précompilation %s (crée la machine, et charge les "
														 "parentes, APRÈS NkMonoPoserSortiePrecompilee)",
														 base != nullptr ? base : "script", outsidePrecompilation, precompiled)
											.CStr());
							return nullptr;
						}
						const NkString namePrecompiled =
							precompiled != nullptr ? PrecompiledName(base, source, reference, others) : NkString();
						// const NkString cs = NkString::Format("%s\\%s_%u_%u.cs", gCache, base, pid, static_cast<unsigned int>(n));
						// const NkString dll = NkString::Format("%s\\%s_%u_%u.dll", gCache, base, pid, static_cast<unsigned int>(n));
						// (avant le 02/12/2026, csharp-mobile-web-2 : toujours le cache)
						const NkString cs =
							precompiled != nullptr
								? NkString::Format("%s\\%s.cs", gCache, namePrecompiled.CStr())
								: NkString::Format("%s\\%s_%u_%u.cs", gCache, base, pid, static_cast<unsigned int>(n));
						const NkString dll =
							precompiled != nullptr
								? NkString::Format("%s\\%s.dll", precompiled, namePrecompiled.CStr())
								: NkString::Format("%s\\%s_%u_%u.dll", gCache, base, pid, static_cast<unsigned int>(n));
						if (precompiled == nullptr || !NkFile::Exists(dll.CStr())) {
							if (!CompileTo(cs, dll, source, reference, others)) {
								return nullptr;
							}
						}
#endif
						MonoAssembly *a = gM.mono_domain_assembly_open(gDomain, dll.CStr());
						MonoImage *img = a != nullptr ? gM.mono_assembly_get_image(a) : nullptr;
						if (img == nullptr) {
							SetError(NkString::Format("Mono ne charge pas %s", dll.CStr()).CStr());
							return nullptr;
						}
						CopyM(output, sizeOutput, dll.CStr());
						return img;
					}

#if !defined(__ANDROID__)
					/// (csharp-mobile-web-2) La compilation proprement dite (le corps de Compiler avant le 02/12) : `source`
					/// écrit dans `cs`, compilé par mcs en `dll`. Faux : l'erreur du compilateur est notée.
					bool CompileTo(const NkString &cs, const NkString &dll, const char *source, const char *reference,
									  const NkVector<NkString> *others) noexcept {
						if (!NkFile::WriteAllText(cs.CStr(), source)) {
							SetError(NkString::Format("le cache C# n'accepte pas l'écriture : %s", cs.CStr()).CStr());
							return false;
						}
						const NkString aOut = NkString::Format("-out:%s", dll.CStr());
						const NkString aRef = reference != nullptr ? NkString::Format("-r:%s", reference) : NkString();
						// const char *argv[5] = {"-target:library", "-warn:0", aOut.CStr(), cs.CStr(), aRef.CStr()};
						// const uint32 argc = reference != nullptr ? 5u : 4u; (avant le 02/12/2026, scripts-communs-11)
						constexpr uint32 kMaxOthers = kMaxOtherCs;
						NkString aOthers[kMaxOthers];
						const char *argv[5u + kMaxOthers] = {"-target:library", "-warn:0", aOut.CStr(), cs.CStr()};
						uint32 argc = 4u;
						if (reference != nullptr) {
							argv[argc++] = aRef.CStr();
						}
						for (usize k = 0u; others != nullptr && k < others->Size() && k < kMaxOthers; ++k) {
							aOthers[k] = NkString::Format("-r:%s", (*others)[k].CStr());
							argv[argc++] = aOthers[k].CStr();
						}
						MonoArray *tab = gM.mono_array_new(gDomain, gM.mono_get_string_class(), argc);
						for (uint32 i = 0u; tab != nullptr && i < argc; ++i) {
							MonoString *s = gM.mono_string_new(gDomain, argv[i]);
							void *slot = gM.mono_array_addr_with_size(tab, static_cast<int>(sizeof(void *)), i);
							gM.mono_gc_wbarrier_set_arrayref(tab, slot, reinterpret_cast<MonoObject *>(s));
						}
						MonoObject *writer = gM.mono_object_new(gDomain, gWriter);
						MonoObject *exc = nullptr;
						if (writer != nullptr) {
							(void)gM.mono_runtime_invoke(gNewWriter, writer, nullptr, &exc);
						}
						if (tab == nullptr || writer == nullptr || exc != nullptr) {
							SetError("Mono : le tableau d'arguments ou l'écrivain du compilateur n'a pas pu naître");
							return false;
						}
						void *params[2] = {tab, writer};
						MonoObject *r = gM.mono_runtime_invoke(gCompiler, nullptr, params, &exc);
						const bool compile = exc == nullptr && r != nullptr && *static_cast<uint8 *>(gM.mono_object_unbox(r)) != 0u;
						if (!compile) {
							TextOf(exc != nullptr ? exc : writer, mError, kErrorSize);
							return false;
						}
						// (csharp-mobile-web-2) le chargement (mono_domain_assembly_open) est resté dans Compiler.
						return true;
					}

					/// (csharp-mobile-web-2) Vrai si `chemin` est dans `dossier` (« / » et « \ » confondus, sans la casse).
					static bool InFolder(const char *path, const char *folder) noexcept {
						uint32 i = 0u;
						for (; folder[i] != '\0'; ++i) {
							char a = path[i];
							char b = folder[i];
							if (a == '\0') {
								return false;
							}
							a = a == '\\' ? '/' : (a >= 'A' && a <= 'Z' ? static_cast<char>(a - 'A' + 'a') : a);
							b = b == '\\' ? '/' : (b >= 'A' && b <= 'Z' ? static_cast<char>(b - 'A' + 'a') : b);
							if (a != b) {
								return false;
							}
						}
						return path[i] == '/' || path[i] == '\\' || (i > 0u && (folder[i - 1u] == '/' || folder[i - 1u] == '\\'));
					}

					/// (csharp-mobile-web-2) Le dossier de la précompilation : posé (NkMonoSetPrecompiledOutput), sinon
					/// NK_MONO_SORTIE_PRECOMPILEE ; créé au besoin. Nul : pas de précompilation.
					static const char *PrecompiledOutput() noexcept {
						const char *d = gPrecompiledOutput[0] != '\0' ? gPrecompiledOutput : env::GetEnvVar("NK_MONO_SORTIE_PRECOMPILEE");
						if (d == nullptr || d[0] == '\0') {
							return nullptr;
						}
						if (!NkDirectory::Exists(d)) {
							(void)NkDirectory::CreateRecursive(d);
						}
						return d;
					}
#endif

					MonoImage *mBridge = nullptr;
					MonoMethod *mCallMethod = nullptr;
					char mBridgePath[300] = {};
					// (scripts-communs-10) avant : `MonoImage *mImages[kMaxImages] = {}; uint32 mNbImages = 0u;` (64 places,
					// usées par chaque rechargement). Maintenant : une image par script DIFFÉRENT, avec le nom qui la désigne.
					struct ImageCs {
							MonoImage *image = nullptr;
							NkString section;
							NkString dll; ///< (scripts-communs-11) le fichier compilé : la référence d'un héritier
							/// (scripts-communs-11) les fichiers compilés de SES classes parentes (la parente d'abord, puis la
							/// sienne...) : un héritier de troisième rang doit les référencer TOUS (sinon CS0012).
							NkVector<NkString> ancestors;
					};
					NkVector<ImageCs> mImages;
					NkNative mNatives[kMaxNatives];
					uint32 mNativeCount = 0u;
					NkValue mArgs[kMaxArgs];
					uint32 mArgCount = 0u;
					NkValue mPosted[kMaxArgs];
					char *mPostedTexts[kMaxArgs] = {};
					uint32 mPostedCount = 0u;
					NkValue mRes;
					char mResultText[kErrorSize] = {};
					NkVector<CsSlot> mSlots;   // (scripts-communs-6) les instances
					NkVector<uint32> mFree;  // les cases libérées, à reprendre
			};

			// ── Les appels internes : des fonctions C, sur la machine courante ─────────────────────────────────────────
			void IcClear() {
				if (gCurrent != nullptr) {
					gCurrent->ClearPosted();
				}
			}
			void IcSet(int32 kind, float64 x, float64 y, int64 entity, MonoString *text) {
				if (gCurrent != nullptr) {
					gCurrent->Set(kind, x, y, entity, text);
				}
			}
			int32 IcNative(int32 k) {
				return gCurrent != nullptr ? gCurrent->Native(k) : -1;
			}
			float64 IcRes(int32 field) {
				return gCurrent != nullptr ? gCurrent->Res(field) : 0.0;
			}
			int64 IcResEntity() {
				return gCurrent != nullptr ? gCurrent->ResultEntity() : 0;
			}
			MonoString *IcResText() {
				return gCurrent != nullptr ? gCurrent->ResultText() : gM.mono_string_new(gDomain, "");
			}
			int32 IcArgCount() {
				return gCurrent != nullptr ? gCurrent->ArgCount() : 0;
			}
			int32 IcArgKind(int32 i) {
				const NkValue *v = gCurrent != nullptr ? gCurrent->Arg(i) : nullptr;
				return v != nullptr ? static_cast<int32>(v->kind) : 0;
			}
			float64 IcArgX(int32 i, int32 field) {
				const NkValue *v = gCurrent != nullptr ? gCurrent->Arg(i) : nullptr;
				return v != nullptr ? (field == 1 ? v->y : v->x) : 0.0;
			}
			int64 IcArgEntity(int32 i) {
				const NkValue *v = gCurrent != nullptr ? gCurrent->Arg(i) : nullptr;
				return v != nullptr ? static_cast<int64>(v->entity) : 0;
			}
			MonoString *IcArgText(int32 i) {
				const NkValue *v = gCurrent != nullptr ? gCurrent->Arg(i) : nullptr;
				return gM.mono_string_new(gDomain, v != nullptr && v->text != nullptr ? v->text : "");
			}
			void IcError(MonoString *m) {
				if (gCurrent != nullptr) {
					gCurrent->CsError(m);
				}
			}

			/// (02/12/2026, csharp-mobile-web-2) Les appels internes de NkScripting.Pont, pour Windows et Android (déplacés
			/// ici depuis l'initialisation de Windows, inchangés).
			void SetInternalCalls() noexcept {
				gM.mono_add_internal_call("NkScripting.Pont::Vider", reinterpret_cast<const void *>(&IcClear));
				gM.mono_add_internal_call("NkScripting.Pont::Poser", reinterpret_cast<const void *>(&IcSet));
				gM.mono_add_internal_call("NkScripting.Pont::Native", reinterpret_cast<const void *>(&IcNative));
				gM.mono_add_internal_call("NkScripting.Pont::Res", reinterpret_cast<const void *>(&IcRes));
				gM.mono_add_internal_call("NkScripting.Pont::ResEntite", reinterpret_cast<const void *>(&IcResEntity));
				gM.mono_add_internal_call("NkScripting.Pont::ResTexte", reinterpret_cast<const void *>(&IcResText));
				gM.mono_add_internal_call("NkScripting.Pont::NbArgs", reinterpret_cast<const void *>(&IcArgCount));
				gM.mono_add_internal_call("NkScripting.Pont::ArgGenre", reinterpret_cast<const void *>(&IcArgKind));
				gM.mono_add_internal_call("NkScripting.Pont::ArgX", reinterpret_cast<const void *>(&IcArgX));
				gM.mono_add_internal_call("NkScripting.Pont::ArgEntite", reinterpret_cast<const void *>(&IcArgEntity));
				gM.mono_add_internal_call("NkScripting.Pont::ArgTexte", reinterpret_cast<const void *>(&IcArgText));
				gM.mono_add_internal_call("NkScripting.Pont::Erreur", reinterpret_cast<const void *>(&IcError));
			}

#if defined(__ANDROID__)
			/// (02/12/2026, csharp-mobile-web-2) ANDROID : le Mono officiel de .NET 10, en INTERPRÉTEUR SEUL.
			/// 1. libmonosgen-2.0.so par son nom (s'il est dans lib/<abi>/ de l'APK), sinon sa copie interne ;
			/// 2. les fichiers de mono/android/<abi>/ (données du jeu) copiés vers le dossier interne (Mono lit des fichiers) ;
			/// 3. le dossier des assemblages, les propriétés de l'exécution (culture invariante : pas d'ICU sur Android),
			///    MONO_AOT_MODE_INTERP_ONLY (8), puis mono_jit_init.
			bool InitializeMono() noexcept {
				if (gMonoTried) {
					return gDomain != nullptr;
				}
				gMonoTried = true;
				if (kAbiAndroid[0] == '\0') {
					CopyM(gMonoError, sizeof(gMonoError),
							"C# : cette ABI Android n'a pas de Mono livré (x86_64 et arm64-v8a seulement) : le C# est refusé");
					return false;
				}
				CopyM(gAssets, sizeof(gAssets), gMonoFolderSet[0] != '\0' ? gMonoFolderSet : "mono");
				InternalFolder(gInternal, sizeof(gInternal));
				CopyM(gSearchPath, sizeof(gSearchPath), NkString::Format("%s:", gInternal).CStr());
				(void)NkDirectory::CreateRecursive(gInternal);
				void *h = ::dlopen("libmonosgen-2.0.so", RTLD_NOW | RTLD_GLOBAL);
				const char *const files[] = {"libmonosgen-2.0.so", "libSystem.Native.so", "System.Private.CoreLib.dll",
												"mscorlib.dll", "System.Runtime.dll"};
				for (uint32 i = 0u; i < 5u; ++i) {
					const NkString of = NkString::Format("%s/android/%s/%s", gAssets, kAbiAndroid, files[i]);
					const NkString to = NkString::Format("%s/%s", gInternal, files[i]);
					if (i < 2u && h != nullptr) {
						continue; // les .so sont dans lib/<abi>/ de l'APK : rien à copier
					}
					// (03/12/2026, csharp-mobile-web-4) par l'empreinte de la table (une autre version de Mono, ou un
					// fichier altéré, est recopié ou refusé en le disant) ; avant : CopyAsset(de, vers), la taille seule.
					char reason[400] = {};
					const uint64 expected = NkMonoAndroidFingerprint(kAbiAndroid, files[i], nullptr);
					if (!CopyAsset(of.CStr(), to.CStr(), expected, reason, sizeof(reason))) {
						CopyM(gMonoError, sizeof(gMonoError),
								NkString::Format("Mono pour Android incomplet : %s, non copié vers %s (l'export "
												 "le livre quand le jeu a un script C#) : le C# est refusé",
												 reason, gInternal)
									.CStr());
						return false;
					}
				}
				if (h == nullptr) {
					h = ::dlopen(NkString::Format("%s/libmonosgen-2.0.so", gInternal).CStr(), RTLD_NOW | RTLD_GLOBAL);
				}
				if (h == nullptr) {
					const char *e = ::dlerror();
					CopyM(gMonoError, sizeof(gMonoError),
							NkString::Format("Mono ne s'ouvre pas (%s/libmonosgen-2.0.so) : %s", gInternal, e != nullptr ? e : "?").CStr());
					return false;
				}
				const char *missing = nullptr;
#define NK_MONO_READ(r, n, a)                                                                                          \
	gM.n = reinterpret_cast<r(*) a>(::dlsym(h, #n));                                                                   \
	if (gM.n == nullptr && missing == nullptr) {                                                                        \
		missing = #n;                                                                                                   \
	}
				NK_MONO_FUNCTIONS(NK_MONO_READ)
				NK_MONO_FUNCTIONS_ANDROID(NK_MONO_READ)
#undef NK_MONO_READ
				if (missing != nullptr) {
					CopyM(gMonoError, sizeof(gMonoError), NkString::Format("Mono sans la fonction %s", missing).CStr());
					return false;
				}
				gM.mono_set_assemblies_path(gInternal);
				const char *keys[4] = {"APP_CONTEXT_BASE_DIRECTORY", "RUNTIME_IDENTIFIER", "System.Globalization.Invariant",
									   "NATIVE_DLL_SEARCH_DIRECTORIES"};
				const char *values[4] = {gInternal, kRidAndroid, "true", gSearchPath};
				(void)gM.monovm_initialize(4, keys, values);
				gM.mono_jit_set_aot_mode(8); // MONO_AOT_MODE_INTERP_ONLY (jit-types.h du paquet) : aucun code des scripts
				MonoDomain *d = gM.mono_jit_init("NkScripting");
				if (d == nullptr) {
					CopyM(gMonoError, sizeof(gMonoError), "mono_jit_init a échoué");
					return false;
				}
				SetInternalCalls();
				gDomain = d;
				return true;
			}
#else
			/// Le dossier de Mono : NK_MONO_DOSSIER, %LOCALAPPDATA%\Programs\Mono\Mono, C:\Program Files\Mono.
			bool FindMono(char *folder, uint32 size) noexcept {
				// (02/12/2026, scripts-communs-8) Le Mono livré avec le jeu, s'il l'a posé, avant tout autre.
				if (gMonoFolderSet[0] != '\0') {
					CopyM(folder, size, gMonoFolderSet);
					if (NkFile::Exists(NkString::Format("%s\\bin\\mono-2.0-sgen.dll", folder).CStr())) {
						return true;
					}
				}
				const char *v = env::GetEnvVar("NK_MONO_DOSSIER");
				if (v != nullptr && v[0] != '\0') {
					CopyM(folder, size, v);
					return NkFile::Exists(NkString::Format("%s\\bin\\mono-2.0-sgen.dll", folder).CStr());
				}
				const char *the = env::GetEnvVar("LOCALAPPDATA");
				if (the != nullptr) {
					const NkString d = NkString::Format("%s\\Programs\\Mono\\Mono", the);
					if (NkFile::Exists(NkString::Format("%s\\bin\\mono-2.0-sgen.dll", d.CStr()).CStr())) {
						CopyM(folder, size, d.CStr());
						return true;
					}
				}
				CopyM(folder, size, "C:\\Program Files\\Mono");
				return NkFile::Exists("C:\\Program Files\\Mono\\bin\\mono-2.0-sgen.dll");
			}

			bool InitializeMono() noexcept {
				if (gMonoTried) {
					return gDomain != nullptr;
				}
				gMonoTried = true;
				char folder[260];
				if (!FindMono(folder, sizeof(folder))) {
					CopyM(gMonoError, sizeof(gMonoError),
							NkString::Format("Mono introuvable (cherché : %s ; NK_MONO_DOSSIER le nomme) : le C# est refusé",
											 folder).CStr());
					return false;
				}
				const NkString dll = NkString::Format("%s\\bin\\mono-2.0-sgen.dll", folder);
				HMODULE h = ::LoadLibraryExA(dll.CStr(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
				if (h == nullptr) {
					CopyM(gMonoError, sizeof(gMonoError), NkString::Format("Mono ne s'ouvre pas : %s", dll.CStr()).CStr());
					return false;
				}
				const char *missing = nullptr;
#define NK_MONO_READ(r, n, a)                                                                                          \
	gM.n = reinterpret_cast<r(*) a>(reinterpret_cast<void *>(::GetProcAddress(h, #n)));                              \
	if (gM.n == nullptr && missing == nullptr) {                                                                        \
		missing = #n;                                                                                                   \
	}
				NK_MONO_FUNCTIONS(NK_MONO_READ)
#undef NK_MONO_READ
				if (missing != nullptr) {
					CopyM(gMonoError, sizeof(gMonoError), NkString::Format("Mono sans la fonction %s", missing).CStr());
					return false;
				}
				// Le cache des bibliothèques compilées.
				const char *cache = env::GetEnvVar("NK_SCRIPTS_CACHE");
				const char *temp = env::GetEnvVar("TEMP");
				const NkString c = (cache != nullptr && cache[0] != '\0')
									   ? NkString(cache)
									   : NkString::Format("%s\\nkscripting", temp != nullptr ? temp : ".");
				CopyM(gCache, sizeof(gCache), c.CStr());
				(void)NkDirectory::CreateRecursive(gCache);
				gM.mono_set_dirs(NkString::Format("%s\\lib", folder).CStr(), NkString::Format("%s\\etc", folder).CStr());
				gM.mono_config_parse(nullptr);
				MonoDomain *d = gM.mono_jit_init("NkScripting");
				if (d == nullptr) {
					CopyM(gMonoError, sizeof(gMonoError), "mono_jit_init a échoué");
					return false;
				}
				// Le compilateur (mcs.exe) et l'écrivain de ses messages.
				MonoAssembly *mcs = gM.mono_domain_assembly_open(d, NkString::Format("%s\\lib\\mono\\4.5\\mcs.exe", folder).CStr());
				MonoImage *imcs = mcs != nullptr ? gM.mono_assembly_get_image(mcs) : nullptr;
				MonoClass *entry = imcs != nullptr ? gM.mono_class_from_name(imcs, "Mono.CSharp", "CompilerCallableEntryPoint") : nullptr;
				gCompiler = entry != nullptr ? gM.mono_class_get_method_from_name(entry, "InvokeCompiler", 2) : nullptr;
				gWriter = gM.mono_class_from_name(gM.mono_get_corlib(), "System.IO", "StringWriter");
				gNewWriter = gWriter != nullptr ? gM.mono_class_get_method_from_name(gWriter, ".ctor", 0) : nullptr;
				if (gCompiler == nullptr || gNewWriter == nullptr) {
					CopyM(gMonoError, sizeof(gMonoError), "Mono sans son compilateur C# (lib\\mono\\4.5\\mcs.exe)");
					return false;
				}
				// (csharp-mobile-web-2) les douze mono_add_internal_call d'ici, déplacés tels quels dans SetInternalCalls
				// (commune à Android).
				SetInternalCalls();
				gDomain = d;
				return true;
			}
#endif

		} // namespace

		NkScriptMachine *NkCreateMonoMachine() noexcept {
			return new NkMonoMachine();
		}

#else // ni Windows ni Android : refusé en le disant

		namespace {
			class NkMissingMonoMachine final : public NkScriptMachine {
				public:
					NkMissingMonoMachine() noexcept {
						// SetError("C# : Mono chargé à l'exécution, Windows seulement pour l'instant"); (avant le 02/12/2026,
						// csharp-mobile-web-2 : Android s'y ajoute)
						SetError("C# : Mono chargé à l'exécution, Windows et Android seulement pour l'instant");
					}
					const char *Language() const noexcept override {
						return "cs";
					}
					bool IsReady() const noexcept override {
						return false;
					}
					bool SetNatives(const char *, const char *, const NkNative *, uint32) noexcept override {
						return false;
					}
					bool Load(const char *, const char *) noexcept override {
						return false;
					}
					bool HasClass(const char *) const noexcept override {
						return false;
					}
					void *Create(const char *) noexcept override {
						return nullptr;
					}
					void Release(void *) noexcept override {
					}
					NkCallResult Call(void *, const char *, const NkValue *, uint32) noexcept override {
						return NkCallResult::NK_CallResult_Missing;
					}
			};
		} // namespace

		NkScriptMachine *NkCreateMonoMachine() noexcept {
			return new NkMissingMonoMachine();
		}

#endif

		// ── (02/12/2026, scripts-communs-8) LIVRER Mono avec un jeu (voir NkMonoMachine.h) ──────────────────────────────
		namespace {
			void CopyDelivery(char *dst, uint32 size, const char *src) noexcept {
				if (dst == nullptr || size == 0u) {
					return;
				}
				uint32 i = 0u;
				for (; src != nullptr && src[i] != '\0' && i + 1u < size; ++i) {
					dst[i] = src[i];
				}
				dst[i] = '\0';
			}

			/// Le sous-ensemble MESURÉ le 02/12/2026 (19 Mo sur 612) : voir NkMonoMachine.h.
			const char *const kMonoDeliveredFiles[] = {
				"bin/mono-2.0-sgen.dll",
				"lib/mono/4.5/mscorlib.dll",
				"lib/mono/4.5/mcs.exe",
				"lib/mono/4.5/System.dll",
				"lib/mono/4.5/System.Core.dll",
				"lib/mono/4.5/System.Xml.dll",
				"etc/mono/config",
			};
			constexpr uint32 kMonoDeliveredFileCount =
				static_cast<uint32>(sizeof(kMonoDeliveredFiles) / sizeof(kMonoDeliveredFiles[0]));
		} // namespace

		void NkMonoSetFolder(const char *folder) noexcept {
			CopyDelivery(gMonoFolderSet, sizeof(gMonoFolderSet), folder);
		}

		bool NkMonoFindFolder(char *folder, uint32 size) noexcept {
#if defined(_WIN32)
			return FindMono(folder, size);
#else
			CopyDelivery(folder, size, "");
			return false;
#endif
		}

		uint32 NkMonoDeliveredFileCount() noexcept {
			return kMonoDeliveredFileCount;
		}

		const char *NkMonoDeliveredFile(uint32 i) noexcept {
			return i < kMonoDeliveredFileCount ? kMonoDeliveredFiles[i] : nullptr;
		}

		bool NkMonoDeliver(const char *destination, uint64 *bytes, char *error, uint32 size) noexcept {
			if (bytes != nullptr) {
				*bytes = 0u;
			}
			CopyDelivery(error, size, "");
			if (destination == nullptr || destination[0] == '\0') {
				CopyDelivery(error, size, "dossier de destination vide");
				return false;
			}
			char source[260] = {};
			if (!NkMonoFindFolder(source, sizeof(source))) {
				CopyDelivery(error, size,
								NkString::Format("Mono introuvable sur cette machine (cherche : %s ; NK_MONO_DOSSIER le nomme)",
												 source)
									.CStr());
				return false;
			}
			uint64 total = 0u;
			for (uint32 i = 0; i < kMonoDeliveredFileCount; ++i) {
				const NkString rel(kMonoDeliveredFiles[i]);
				const NkString of = NkString::Format("%s/%s", source, rel.CStr());
				const NkString to = NkString::Format("%s/%s", destination, rel.CStr());
				// Le dossier parent de `vers` : tout jusqu'au dernier « / ».
				usize end = 0u;
				for (usize k = 0; k < to.Length(); ++k) {
					end = to.CStr()[k] == '/' ? k : end;
				}
				(void)NkDirectory::CreateRecursive(NkString(to.CStr(), end).CStr());
				if (!NkFile::Copy(of.CStr(), to.CStr(), true)) {
					CopyDelivery(error, size, NkString::Format("copie impossible : %s -> %s", of.CStr(), to.CStr()).CStr());
					return false;
				}
				const nk_int64 n = NkFile::GetFileSize(to.CStr());
				total += n > 0 ? static_cast<uint64>(n) : 0u;
			}
			if (bytes != nullptr) {
				*bytes = total;
			}
			return true;
		}

		// ── (02/12/2026, csharp-mobile-web-2) LIVRER le C# à ANDROID (voir NkMonoMachine.h) ───────────────────────────────
		namespace {
			/// Les fichiers de Mono qu'un jeu Android emporte par ABI (mesurés le 02/12/2026 : avec eux seuls, les 13
			/// scripts C# du guide tournent en interpréteur seul dans l'émulateur).
			const char *const kMonoAndroidFiles[] = {
				"libmonosgen-2.0.so", "libSystem.Native.so", "System.Private.CoreLib.dll", "mscorlib.dll", "System.Runtime.dll",
			};
			constexpr uint32 kMonoAndroidFileCount =
				static_cast<uint32>(sizeof(kMonoAndroidFiles) / sizeof(kMonoAndroidFiles[0]));
			const char *const kAbisAndroid[] = {"arm64-v8a", "x86_64"};

			/// Vrai si `dossier`/`abi` a tous les fichiers de Mono pour Android.
			bool AbiAndroidComplete(const char *folder, const char *abi) noexcept {
				for (uint32 i = 0u; i < kMonoAndroidFileCount; ++i) {
					if (!NkFile::Exists(NkString::Format("%s/%s/%s", folder, abi, kMonoAndroidFiles[i]).CStr())) {
						return false;
					}
				}
				return true;
			}
		} // namespace

		void NkMonoSetPrecompiledOutput(const char *folder) noexcept {
			CopyDelivery(gPrecompiledOutput, sizeof(gPrecompiledOutput), folder);
		}

		namespace {
			// (03/12/2026, csharp-mobile-web-4) Le dossier de Mono pour Android livré avec l'éditeur (posé par lui).
			char gMonoAndroidSet[400] = {};
		} // namespace

		void NkMonoSetAndroidFolder(const char *folder) noexcept {
			CopyDelivery(gMonoAndroidSet, sizeof(gMonoAndroidSet), folder);
		}

		bool NkMonoFindAndroidFolder(char *folder, uint32 size) noexcept {
			const char *v = env::GetEnvVar("NK_MONO_ANDROID_DOSSIER");
			const char *the = env::GetEnvVar("LOCALAPPDATA");
			// Avant le 03/12/2026 (csharp-mobile-web-4) : la variable, sinon %LOCALAPPDATA% seul.
			const NkString profile = NkString::Format("%s/Nkentseu/mono-android/10.0.15", the != nullptr ? the : ".");
			if (v != nullptr && v[0] != '\0' && !MutationCmw4("cmw4_variable_non_souveraine")) {
				CopyDelivery(folder, size, v); // la variable est SEULE lue (un banc simule ainsi un Mono absent)
				return AbiAndroidComplete(v, kAbisAndroid[0]) || AbiAndroidComplete(v, kAbisAndroid[1]);
			}
			// Le dossier de l'éditeur (NkMonoSetAndroidFolder). Contre-épreuve : NK_WS_MUTATION=cmw4_sans_dossier_editeur.
			if (gMonoAndroidSet[0] != '\0' && !MutationCmw4("cmw4_sans_dossier_editeur")) {
				CopyDelivery(folder, size, gMonoAndroidSet);
				if (AbiAndroidComplete(gMonoAndroidSet, kAbisAndroid[0]) || AbiAndroidComplete(gMonoAndroidSet, kAbisAndroid[1])) {
					return true;
				}
			}
			const bool found = AbiAndroidComplete(profile.CStr(), kAbisAndroid[0]) || AbiAndroidComplete(profile.CStr(), kAbisAndroid[1]);
			if (found || gMonoAndroidSet[0] == '\0' || MutationCmw4("cmw4_sans_dossier_editeur")) {
				CopyDelivery(folder, size, profile.CStr());
			} else {
				// rien nulle part : le message nomme les deux dossiers cherchés
				CopyDelivery(folder, size, NkString::Format("%s, puis %s", gMonoAndroidSet, profile.CStr()).CStr());
			}
			return found;
		}

		uint64 NkMonoAndroidFingerprint(const char *abi, const char *file, uint64 *bytes) noexcept {
			for (uint32 i = 0u; i < kMonoAndroidFingerprintCount; ++i) {
				if (SameText(kMonoAndroidFingerprints[i].abi, abi) && SameText(kMonoAndroidFingerprints[i].file, file)) {
					if (bytes != nullptr) {
						*bytes = kMonoAndroidFingerprints[i].bytes;
					}
					return kMonoAndroidFingerprints[i].fnv;
				}
			}
			if (bytes != nullptr) {
				*bytes = 0u;
			}
			return 0u;
		}

		bool NkMonoCopyIfFingerprintDiffers(const char *of, const char *to, uint64 expected, char *reason,
											uint32 size) noexcept {
			CopyText(reason, size, "");
			const nk_int64 n = NkFile::GetFileSize(of);
			if (n <= 0) {
				CopyText(reason, size, NkString::Format("%s absent", of != nullptr ? of : "?").CStr());
				return false;
			}
			// Contre-épreuve NK_WS_MUTATION=cmw4_copie_par_taille : l'ancienne règle (la taille seule).
			if (MutationCmw4("cmw4_copie_par_taille") && NkFile::GetFileSize(to) == n) {
				return true;
			}
			const NkString log = NkString::Format("%s.fnv", to);
			NkVector<nk_uint8> bytes;
			uint64 wanted = expected;
			if (wanted == 0u) {
				bytes = NkFile::ReadAllBytes(of);
				if (static_cast<nk_int64>(bytes.Size()) != n) {
					CopyText(reason, size, NkString::Format("%s illisible", of).CStr());
					return false;
				}
				wanted = FnvOfBytes(bytes);
			}
			if (NkFile::GetFileSize(to) == n && NkFile::Exists(log.CStr())) {
				NkString logged = NkFile::ReadAllText(log.CStr());
				logged.Trim();
				if (logged == Hex16(wanted)) {
					return true; // même contenu, déjà copié : rien n'est relu ni réécrit
				}
			}
			if (bytes.Empty()) {
				bytes = NkFile::ReadAllBytes(of);
			}
			if (static_cast<nk_int64>(bytes.Size()) != n) {
				CopyText(reason, size, NkString::Format("%s illisible", of).CStr());
				return false;
			}
			const uint64 actual = FnvOfBytes(bytes);
			if (actual != wanted) {
				CopyText(reason, size,
							NkString::Format("%s : empreinte fausse (%s au lieu de %s)", of, Hex16(actual).CStr(), Hex16(wanted).CStr())
								.CStr());
				return false;
			}
			(void)NkFile::Delete(log.CStr()); // un carnet ne survit jamais à son fichier
			if (!NkFile::WriteAllBytes(to, bytes) || !NkFile::WriteAllText(log.CStr(), Hex16(wanted).CStr())) {
				CopyText(reason, size, NkString::Format("%s : écriture impossible", to != nullptr ? to : "?").CStr());
				return false;
			}
			return true;
		}

		uint32 NkMonoAndroidFileCount() noexcept {
			return kMonoAndroidFileCount;
		}

		const char *NkMonoAndroidFile(uint32 i) noexcept {
			return i < kMonoAndroidFileCount ? kMonoAndroidFiles[i] : nullptr;
		}

		bool NkMonoDeliverAndroid(const char *destination, const char *const *abis, uint32 countAbis, uint64 *bytes,
								 char *error, uint32 size) noexcept {
			if (bytes != nullptr) {
				*bytes = 0u;
			}
			CopyDelivery(error, size, "");
			if (destination == nullptr || destination[0] == '\0') {
				CopyDelivery(error, size, "dossier de destination vide");
				return false;
			}
			char source[260] = {};
			if (!NkMonoFindAndroidFolder(source, sizeof(source))) {
				CopyDelivery(error, size,
								NkString::Format("Mono pour Android introuvable sur cette machine (cherche : %s ; "
												 "NK_MONO_ANDROID_DOSSIER le nomme)",
												 source)
									.CStr());
				return false;
			}
			const char *const *list = abis != nullptr ? abis : kAbisAndroid;
			const uint32 count = abis != nullptr ? countAbis : 2u;
			uint64 total = 0u;
			for (uint32 a = 0u; a < count; ++a) {
				const char *abi = list[a] != nullptr ? list[a] : "";
				const NkString folder = NkString::Format("%s/android/%s", destination, abi);
				(void)NkDirectory::CreateRecursive(folder.CStr());
				for (uint32 i = 0u; i < kMonoAndroidFileCount; ++i) {
					const NkString of = NkString::Format("%s/%s/%s", source, abi, kMonoAndroidFiles[i]);
					const NkString to = NkString::Format("%s/%s", folder.CStr(), kMonoAndroidFiles[i]);
					// (03/12/2026, csharp-mobile-web-4) L'EMPREINTE avant la copie : la taille et le FNV-1a 64 du contenu
					// doivent être ceux de la table (le Mono officiel 10.0.15). Avant : NkFile::Copy(de, vers, true) sans
					// rien vérifier. Contre-épreuve : NK_WS_MUTATION=cmw4_sans_verif_empreinte.
					uint64 bytesExpected = 0u;
					const uint64 expected = NkMonoAndroidFingerprint(abi, kMonoAndroidFiles[i], &bytesExpected);
					const NkVector<nk_uint8> content = NkFile::ReadAllBytes(of.CStr());
					if (content.Empty()) {
						CopyDelivery(error, size,
										NkString::Format("Mono pour Android (%s) : %s absent ou illisible", abi, of.CStr()).CStr());
						return false;
					}
					const uint64 actual = FnvOfBytes(content);
					if (!MutationCmw4("cmw4_sans_verif_empreinte") &&
						(expected == 0u || actual != expected || static_cast<uint64>(content.Size()) != bytesExpected)) {
						CopyDelivery(error, size,
										NkString::Format("Mono pour Android (%s) : %s n'est pas le Mono 10.0.15 livre avec "
														 "l'editeur (empreinte %s, %llu octets ; attendue %s, %llu octets) : refuse",
														 abi, of.CStr(), Hex16(actual).CStr(),
														 static_cast<unsigned long long>(content.Size()), Hex16(expected).CStr(),
														 static_cast<unsigned long long>(bytesExpected))
											.CStr());
						return false;
					}
					if (!NkFile::WriteAllBytes(to.CStr(), content)) {
						CopyDelivery(error, size,
										NkString::Format("Mono pour Android (%s) : copie impossible : %s -> %s", abi, of.CStr(),
														 to.CStr())
											.CStr());
						return false;
					}
					total += static_cast<uint64>(content.Size());
				}
			}
			// (03/12/2026, csharp-mobile-web-4) LA LICENCE PART AVEC MONO (MIT : la notice dans toute copie) :
			// mono/android/LICENSE.TXT, et THIRD-PARTY-NOTICES.TXT s'il est livré.
			const char *const licenses[2] = {"LICENSE.TXT", "THIRD-PARTY-NOTICES.TXT"};
			for (uint32 l = 0u; l < 2u; ++l) {
				const NkString of = NkString::Format("%s/%s", source, licenses[l]);
				const NkString to = NkString::Format("%s/android/%s", destination, licenses[l]);
				if (!NkFile::Exists(of.CStr())) {
					if (l == 0u) {
						CopyDelivery(error, size,
										NkString::Format("Mono pour Android sans sa licence (%s absent) : refuse", of.CStr()).CStr());
						return false;
					}
					continue;
				}
				if (!NkFile::Copy(of.CStr(), to.CStr(), true)) {
					CopyDelivery(error, size, NkString::Format("copie impossible : %s -> %s", of.CStr(), to.CStr()).CStr());
					return false;
				}
				const nk_int64 n = NkFile::GetFileSize(to.CStr());
				total += n > 0 ? static_cast<uint64>(n) : 0u;
			}
			if (bytes != nullptr) {
				*bytes = total;
			}
			return true;
		}

	} // namespace scripting
} // namespace nkentseu
