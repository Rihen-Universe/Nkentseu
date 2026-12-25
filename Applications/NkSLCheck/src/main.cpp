// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkSLCheck — valide que les shaders instanciés NkSL se convertissent vers chaque
// backend. Compile VS + FS via le VRAI NkSLCompiler vers GL / Vulkan-GLSL /
// HLSL-DX11 / HLSL-DX12 et imprime succès + code généré complet. Pas de GPU requis.
// Sert à diagnostiquer : (A) éclairage FS cassé GL/DX, (B) instancing DX11.
//
// VERDICT (2026-08-22) : ce banc RENDAIT 0 inconditionnellement alors que sa
// propre sortie portait « success=0 » deux fois. Un banc qui échoue en rendant
// « tout va bien » est pire qu'absent : il éteint l'alarme au lieu de la poser.
// Il compte désormais ses échecs et rend 1 dès qu'il y en a un.
// =============================================================================
#include "NKSL/Compiler/NkSLCompiler.h"
#include "NKSL/Core/NkSLTypes.h"
#include "NKFileSystem/NkFile.h"
#include "NKFileSystem/NkDirectory.h" // (15/12/2026, rendu-tr-socle-11) CasBlocsEntreEtages
#include <cstdio>
#include <cstring> // (15/12/2026) strstr, le cas de l'indice sur une matrice

using namespace nkentseu;

// VS instancié — copie EXACTE de instanced.vert.nksl (set=1 binding=2 instances).
static const char *kInstancedVS = R"NKSL(
@binding(set=0, binding=0)
uniform CameraUBO {
    mat4 view; mat4 proj; mat4 viewProj; mat4 invViewProj;
    vec4 camPos; vec4 camDir; vec2 viewport; float time; float deltaTime;
} cam;

@binding(set=1, binding=2)
uniform InstanceUBO {
    mat4 models[128];
    vec4 tints[128];
} inst;

@location(0) in vec3 aPos;
@location(1) in vec3 aNormal;
@location(2) in vec3 aTangent;
@location(3) in vec2 aUV;
@location(4) in vec2 aUV2;
@location(5) in vec4 aColor;

@location(0) out vec3 vWorldPos;
@location(1) out vec3 vNormal;
@location(2) out vec3 vTangent;
@location(3) out vec2 vUV;
@location(4) out vec4 vColor;

@stage(vertex)
@entry
void main() {
    mat4 m        = inst.models[gl_InstanceID];
    vec4 worldPos = m * vec4(aPos, 1.0);
    vWorldPos     = worldPos.xyz;
    mat3 nm       = mat3(transpose(inverse(m)));
    vNormal       = normalize(nm * aNormal);
    vTangent      = normalize(nm * aTangent);
    vUV           = aUV;
    vColor        = inst.tints[gl_InstanceID];
    gl_Position   = cam.viewProj * worldPos;
}
)NKSL";

// FS instancié — copie EXACTE de instanced.frag.nksl (autonome, tint+éclairage).
static const char *kInstancedFS = R"NKSL(
@location(0) in vec3 vWorldPos;
@location(1) in vec3 vNormal;
@location(3) in vec2 vUV;
@location(4) in vec4 vColor;

@location(0) out vec4 fragColor;

@stage(fragment)
@entry
void main() {
    vec3 albedo = vColor.rgb;
    vec3 N = normalize(vNormal);
    vec3 L = normalize(vec3(0.4, 0.8, 0.5));
    float diff = max(dot(N, L), 0.0);
    float hemi = 0.5 + 0.5 * N.y;
    vec3 lit = albedo * (vec3(0.30) + vec3(0.40) * hemi + vec3(0.85) * diff);
    fragColor = vec4(lit, 1.0);
}
)NKSL";

// Nombre de contrôles tombés. Toute sortie « success=0 », toute source générée
// vide et tout fichier d'entrée manquant l'incrémentent. C'est LUI qui fait le
// code de sortie : aucun chemin de ce main ne rend 0 en ayant compté un échec.
static int gFail  = 0;
static int gTotal = 0;

// Un seul endroit décide qu'un résultat de compilation est bon, pour que le
// diagnostic PBR et les huit conversions soient jugés par la même règle.
static bool Juge(const NkSLCompileResult &r, const char *name) {
	++gTotal;
	if (!r.success) {
		++gFail;
		printf("  [FAIL] %s : la compilation a échoué (success=0)\n", name);
		for (const auto &e : r.errors)
			printf("    ERREUR ligne %u: %s\n", e.line, e.message.CStr());
		return false;
	}
	// Une compilation « réussie » qui ne produit aucun octet est le même
	// mensonge d'un cran plus bas : success=1, et rien à donner au backend.
	if (r.source.Empty()) {
		++gFail;
		printf("  [FAIL] %s : success=1 mais source générée VIDE (0 octet)\n", name);
		return false;
	}
	return true;
}

static void Check(NkSLCompiler &c, NkSLTarget t, NkSLStage stage, const char *src, const char *name) {
	NkSLCompileResult r = c.Compile(NkString(src), stage, t);
	printf("\n========================= %s : success=%d =========================\n", name, r.success ? 1 : 0);
	if (!Juge(r, name))
		return;
	printf("%s\n", r.source.CStr());
}

static NkString ReadAll(const char *path) {
	FILE *f = fopen(path, "rb");
	if (!f) {
		printf("  [!] introuvable: %s\n", path);
		return NkString("");
	}
	fseek(f, 0, SEEK_END);
	long sz = ftell(f);
	fseek(f, 0, SEEK_SET);
	NkString s;
	s.Resize((uint32)sz);
	fread(s.Data(), 1, (size_t)sz, f);
	fclose(f);
	return s;
}

// (15/12/2026, rendu-tr-socle-9) L'INDICE SUR UNE MATRICE EN HLSL DX11. En GLSL, M[i] est la COLONNE i ; le HLSL
// genere (column_major, M * v -> mul(M, v)) lisait la LIGNE i : le plan du reflet (normalMatrix[3]) etait faux sous DX11.
// Le generateur emet desormais transpose(M)[i]. Ce cas LIT le HLSL genere : chaque indice sur une matrice seule y passe
// par transpose(...), le tableau de matrices models[k] n'est PAS transpose (seul son element l'est), et un indice suivi
// d'un produit (view[0] * s) reste un produit membre a membre (jamais mul). Contre-epreuve : NK_MUTATION_INDICE_LIGNE=1
// (l'ancienne traduction) le rend ROUGE.
static const char *kIndiceMatriceVS = R"NKSL(
@binding(set=0, binding=0)
uniform CamIdx {
    mat4 view; mat4 proj; mat4 models[4];
} cam;

@location(0) in vec3 aPos;
@location(0) out vec4 vA;
@location(1) out vec4 vB;

@stage(vertex)
@entry
void main() {
    mat3 loc = mat3(cam.view[0].xyz, cam.view[1].xyz, cam.view[2].xyz);
    vA = cam.view[3] + vec4(cam.proj[2][0], cam.proj[1][1], loc[2].x, cam.models[1][3].y);
    vB = cam.view[0] * aPos.x;
    gl_Position = cam.proj * vec4(aPos, 1.0);
}
)NKSL";

// (15/12/2026, rendu-tr-socle-10) le MEME cas pour DX12 (arbitrage du coordinateur : meme correctif, meme mutant, meme cas
// sur sa sortie). `nom` : « DX11 » ou « DX12 ». Ancienne signature : CasIndiceMatrice(NkSLCompiler &c), DX11 seul.
static void CasIndiceMatrice(NkSLCompiler &c, NkSLTarget cible, const char *nom) {
	printf("\n\n=== NkSL -> HLSL-%s : l'indice sur une matrice lit la COLONNE ===\n", nom);
	NkSLCompileResult r = c.Compile(NkString(kIndiceMatriceVS), NkSLStage::NK_SLStage_Vertex, cible);
	char titre[64];
	snprintf(titre, sizeof(titre), "indice-matrice %s", nom);
	if (!Juge(r, titre))
		return;
	const char *s = r.source.CStr();
	struct Attendu {
		const char *texte;
		bool present;
		const char *sens;
	} kAttendus[] = {
		{"view)[3]", true, "cam.view[3] : la colonne 3 par transpose(view)"},
		{"view)[0].xyz", true, "mat3(view[0].xyz, ...) : les colonnes par transpose(view)"},
		{"proj)[2][0]", true, "cam.proj[2][0] : la ligne 0 de la colonne 2"},
		{"proj)[1][1]", true, "cam.proj[1][1] : la diagonale (inchangee en valeur)"},
		{"transpose(loc)[2]", true, "la locale mat3 loc[2]"},
		{"models[1])[3]", true, "cam.models[1][3] : l'element du tableau, puis sa colonne"},
		{"models)[", false, "le TABLEAU models n'est jamais transpose"},
		{"mul(transpose(", false, "view[0] * s reste un produit membre a membre (pas mul)"},
	};
	int ok = 0, n = 0;
	for (const auto &a : kAttendus) {
		++n;
		const bool vu = strstr(s, a.texte) != nullptr;
		if (vu == a.present)
			++ok;
		else
			printf("  [FAIL] indice-matrice %s : « %s » %s (%s)\n", nom, a.texte, a.present ? "ABSENT" : "PRESENT", a.sens);
	}
	++gTotal;
	if (ok != n) {
		++gFail;
		printf("  [FAIL] indice-matrice %s : %d/%d attendus. HLSL genere :\n%s\n", nom, ok, n, s);
	} else
		printf("  [OK] indice-matrice %s : %d/%d attendus (M[i] = colonne i)\n", nom, ok, n);
}

// (15/12/2026, rendu-tr-socle-10) atan A UN ET A DEUX ARGUMENTS EN HLSL : atan(x) reste atan, atan(y, x) devient atan2. Le
// generateur DX12 traduisait les deux en atan2 : le PBR ne compilait pas sous DX12. Ce cas lit le HLSL genere : un seul
// atan2, et atan(...) present. Contre-epreuve : NK_MUTATION_ATAN2=1 (l'ancienne traduction DX12) le rend ROUGE sous DX12.
static const char *kAtanFS = R"NKSL(
@location(0) in vec2 vUV;
@location(0) out vec4 oCol;

@stage(fragment)
@entry
void main() {
    float un = atan(vUV.x);
    float deux = atan(vUV.y, vUV.x);
    oCol = vec4(un, deux, 0.0, 1.0);
}
)NKSL";

static void CasAtan(NkSLCompiler &c, NkSLTarget cible, const char *nom) {
	printf("\n\n=== NkSL -> HLSL-%s : atan a un et a deux arguments ===\n", nom);
	NkSLCompileResult r = c.Compile(NkString(kAtanFS), NkSLStage::NK_SLStage_Fragment, cible);
	char titre[64];
	snprintf(titre, sizeof(titre), "atan %s", nom);
	if (!Juge(r, titre))
		return;
	const char *s = r.source.CStr();
	int deux = 0;
	for (const char *p = strstr(s, "atan2("); p; p = strstr(p + 1, "atan2("))
		++deux;
	const bool un = strstr(s, "atan(") != nullptr;
	++gTotal;
	if (deux != 1 || !un) {
		++gFail;
		printf("  [FAIL] atan %s : %d atan2 (1 attendu), atan a un argument %s\n", nom, deux, un ? "present" : "ABSENT");
	} else
		printf("  [OK] atan %s : atan(x) reste atan, atan(y, x) devient atan2\n", nom);
}

// (15/12/2026, rendu-tr-socle-11) L'ECHANTILLONNEUR DU DESCRIPTEUR SOUS DX11 : une texture 2D « wrap » au binding < 12 lit
// s<binding> ; celle du binding 12, la « clamp » (tHdr) et le cube lisent le bassin ; une texture passee a une fonction
// emporte son echantillonneur. Contre-epreuve : NK_MUTATION_BASSIN=1 (le bassin partout) rend ce cas ROUGE.
static const char *kEchantillonneurFS = R"(
@binding(set=2, binding=3)  uniform sampler2D tAlbedo;
@binding(set=2, binding=12) uniform sampler2D tLoin;
@binding(set=0, binding=2)  uniform sampler2D tHdr;
@binding(set=0, binding=9)  uniform samplerCube tCube;
@location(0) in vec2 vUV;
@location(0) out vec4 fragColor;
vec4 DeuxPrises(sampler2D nMap, vec2 uv) { return texture(nMap, uv) + textureLod(nMap, uv, 1.0); }
@stage(fragment)
@entry
void main() {
    fragColor = texture(tAlbedo, vUV) + textureLod(tAlbedo, vUV, 2.0) + texture(tLoin, vUV) + texture(tHdr, vUV)
              + textureLod(tCube, vec3(vUV, 1.0), 0.0) + DeuxPrises(tAlbedo, vUV) + DeuxPrises(tLoin, vUV);
}
)";

static void CasEchantillonneur(NkSLCompiler &c) {
	printf("\n\n=== NkSL -> HLSL-DX11 : l'echantillonneur du descripteur ===\n");
	NkSLCompileResult r = c.Compile(NkString(kEchantillonneurFS), NkSLStage::NK_SLStage_Fragment, NkSLTarget::NK_SLTarget_HLSL_DX11);
	if (!Juge(r, "echantillonneur DX11"))
		return;
	const char *s = r.source.CStr();
	struct {
			const char *texte;
			bool attendu;
	} cas[] = {
		{"SamplerState talbedo_smp : register(s3);", true},	  {"talbedo_tex.Sample(talbedo_smp", true},
		{"talbedo_tex.SampleLevel(talbedo_smp", true},		  {"tloin_smp", false},
		{"tloin_tex.Sample(nksl_smp_wrap", true},			  {"thdr_tex.Sample(nksl_smp_clamp", true},
		{"tcube_tex.SampleLevel(nksl_smp_clamp", true},		  {"nmap, SamplerState nmap_smp", true},
		{"nmap.Sample(nmap_smp", true},						  {"nmap.SampleLevel(nmap_smp", true},
		{"DeuxPrises(talbedo_tex, talbedo_smp, ", true},	  {"DeuxPrises(tloin_tex, nksl_smp_wrap, ", true},
	};
	for (const auto &k : cas) {
		const bool vu = strstr(s, k.texte) != nullptr;
		++gTotal;
		if (vu != k.attendu) {
			++gFail;
			printf("  [FAIL] echantillonneur DX11 : « %s » %s\n", k.texte, vu ? "PRESENT (non attendu)" : "ABSENT");
		} else
			printf("  [OK] « %s » %s\n", k.texte, vu ? "present" : "absent");
	}
}

// (15/12/2026, rendu-tr-socle-11) texelFetch sur une texture MULTI-ECHANTILLONS : Texture2DMS::Load(int2, echantillon) ; sur une
// texture simple : Load(int3(coord, niveau)). Contre-epreuve (DX12) : NK_MUTATION_CHARGE_MS=1 le rend ROUGE.
static const char *kChargeMsFS = R"(
@binding(set=0, binding=0) uniform sampler2DMS tMs;
@binding(set=0, binding=1) uniform sampler2D tSimple;
@location(0) out vec4 fragColor;
@stage(fragment)
@entry
void main() {
    ivec2 px = ivec2(gl_FragCoord.xy);
    fragColor = texelFetch(tMs, px, 2) + texelFetch(tSimple, px, 0);
}
)";

static void CasChargeMs(NkSLCompiler &c, NkSLTarget cible, const char *nom) {
	printf("\n\n=== NkSL -> HLSL-%s : texelFetch multi-echantillons ===\n", nom);
	NkSLCompileResult r = c.Compile(NkString(kChargeMsFS), NkSLStage::NK_SLStage_Fragment, cible);
	if (!Juge(r, nom))
		return;
	const char *s = r.source.CStr();
	const bool ms = strstr(s, "tms_tex.Load(int2(px), 2)") != nullptr;
	const bool simple = strstr(s, "tsimple_tex.Load(int3(px, 0))") != nullptr;
	++gTotal;
	if (!ms || !simple) {
		++gFail;
		printf("  [FAIL] texelFetch %s : multi-echantillons %s, simple %s\n", nom, ms ? "juste" : "FAUX", simple ? "juste" : "FAUX");
	} else
		printf("  [OK] texelFetch %s : Load(int2, echantillon) et Load(int3)\n", nom);
}

// (15/12/2026, rendu-tr-socle-11) UN BLOC, UNE SEULE FORME DANS LES DEUX ETAGES. OpenGL refuse de lier un programme dont un
// bloc uniforme n'a pas les memes membres cote sommets et cote fragments ; Vulkan et DirectX ne disent rien. Le 09/12,
// EauSurface (le reflet des vitres et de l'eau) a recu des membres de CameraUBO dans son seul fragment : sous GL, son
// programme ne se liait plus et le reflet manquait, sans que personne le voie. Ce cas lit TOUS les couples du dossier
// (jamais une liste ecrite a la main) et compare les blocs de meme nom dans le GLSL genere. Contre-epreuve :
// NK_MUTATION_BLOC_ETAGE=1 retire le dernier membre du premier bloc commun de chaque couple, il doit etre ROUGE.
static NkString CorpsDuBloc(const NkString &src, const char *nom) {
	char cle[160];
	snprintf(cle, sizeof(cle), "uniform %s\n{", nom);
	const char *d = strstr(src.CStr(), cle);
	if (!d)
		return NkString("");
	d += strlen(cle);
	const char *f = strchr(d, '}');
	NkString r;
	for (const char *q = d; f && q < f; ++q)
		r += *q;
	return r;
}

static NkString LireNuanceur(NkSLCompiler &c, const NkString &chemin) {
	NkString s = ReadAll(chemin.CStr());
	// un alias (ou une variante : des #define puis l'inclusion) nomme un autre nuanceur par son chemin depuis la racine :
	// son texte prend la place de la ligne, et ses propres « Include/... » se resolvent alors comme les siens
	const char *kInc = "#include \"Resources/";
	const NkString::SizeType at = s.Find(kInc);
	if (at != NkString::npos) {
		const NkString::SizeType d = at + 10; // apres #include "
		const NkString::SizeType f = s.Find("\"", d);
		if (f != NkString::npos) {
			const NkString autre = s.SubStr(d, f - d);
			s.Replace(at, f + 1 - at, ReadAll(autre.CStr()).CStr());
		}
	}
	NkVector<NkSLCompileError> err;
	return c.Preprocess(s, NkString("Resources/NKRenderer/Shaders"), &err);
}

static void CasBlocsEntreEtages(NkSLCompiler &c) {
	printf("\n\n=== Les blocs uniformes, identiques entre sommets et fragments (liaison OpenGL) ===\n");
	const char *mut = getenv("NK_MUTATION_BLOC_ETAGE");
	const bool mutant = mut && mut[0] == '1';
	int couples = 0, blocs = 0, faux = 0;
	NkVector<NkString> dossiers = NkDirectory::GetDirectories("Resources/NKRenderer/Shaders");
	for (const NkString &d0 : dossiers) {
		NkString nom = d0;
		for (NkString::SizeType at = nom.Find("\\"); at != NkString::npos; at = nom.Find("\\"))
			nom.Replace(at, 1, "/");
		const char *fin = strrchr(nom.CStr(), '/');
		const NkString court(fin ? fin + 1 : nom.CStr());
		NkString bas = court;
		bas.ToLower();
		const NkString base = NkString("Resources/NKRenderer/Shaders/") + court + "/NkSL/" + bas;
		const NkString fv = base + ".vert.nksl", ff = base + ".frag.nksl";
		if (!NkFile::Exists(fv.CStr()) || !NkFile::Exists(ff.CStr()))
			continue;
		const NkSLCompileResult v = c.Compile(LireNuanceur(c, fv), NkSLStage::NK_SLStage_Vertex, NkSLTarget::NK_SLTarget_GLSL);
		const NkSLCompileResult f = c.Compile(LireNuanceur(c, ff), NkSLStage::NK_SLStage_Fragment, NkSLTarget::NK_SLTarget_GLSL);
		if (!v.success || !f.success) {
			++gTotal;
			++gFail;
			const NkVector<NkSLCompileError> &er = v.success ? f.errors : v.errors;
			printf("  [FAIL] %s : l'etage %s ne se traduit pas en GLSL (%s)\n", court.CStr(),
				   v.success ? "fragment" : "sommet", er.Empty() ? "sans message" : er[0].message.CStr());
			continue;
		}
		++couples;
		// chaque bloc « uniform Nom\n{ » du sommet
		for (const char *q = strstr(v.source.CStr(), "uniform "); q; q = strstr(q + 1, "uniform ")) {
			char nb[128];
			int n = 0;
			const char *r = q + 8;
			while (n < 127 && *r && *r != '\n' && *r != ' ' && *r != ';')
				nb[n++] = *r++;
			nb[n] = 0;
			if (r[0] != '\n' || r[1] != '{')
				continue; // une texture, pas un bloc
			NkString a = CorpsDuBloc(v.source, nb);
			const NkString b = CorpsDuBloc(f.source, nb);
			if (b.Empty())
				continue; // le fragment ne declare pas ce bloc
			if (mutant && a.Size() > 4)
				a.Resize(a.Size() - 4);
			++blocs;
			++gTotal;
			if (strcmp(a.CStr(), b.CStr()) != 0) {
				++gFail;
				++faux;
				printf("  [FAIL] %s : le bloc %s differe entre les deux etages (%u et %u octets) : OpenGL ne lie pas\n",
					   court.CStr(), nb, (unsigned)a.Size(), (unsigned)b.Size());
			}
		}
	}
	++gTotal;
	if (couples < 20 || blocs < 20) { // le temoin du banc : un dossier introuvable ne doit pas rendre vert
		++gFail;
		printf("  [FAIL] seulement %d couples et %d blocs compares\n", couples, blocs);
	} else
		printf("  %s %d couples, %d blocs communs compares, %d differents\n", faux ? "[..]" : "[OK]", couples, blocs, faux);
}

int main() {
	NkSLCompiler c;

	// Diagnostic ciblé : compare l'émission d'entrée d'un shader QUI MARCHE (PBR,
	// nommé main) vs le shader instancié, en HLSL-DX12. Cherche 'main(' vs 'vertmain'.
	printf("=== DIAGNOSTIC : PBR fragment — lumières GL vs VK ===\n");
	{
		NkString pbrFS = ReadAll("Resources/NKRenderer/Shaders/PBR/NkSL/pbr.frag.nksl");
		// Le shader est VERSIONNÉ (git le suit) : son absence est un échec du
		// banc, pas une raison de sauter le contrôle en silence.
		if (pbrFS.Empty()) {
			++gFail;
			printf("  [FAIL] pbr.frag.nksl introuvable ou vide — fichier suivi par git : "
				   "lance le banc depuis la RACINE du dépôt\n");
		} else {
			// Les .nksl du moteur portent des « #include "Include/*.glsli" », résolus
			// relativement à Resources/NKRenderer/Shaders (convention documentée dans
			// NkShaderIncludeResolver.h). Compile() ne connaît PAS ce dossier : sans ce
			// Preprocess explicite, le banc mesurait l'absence de chemin de recherche
			// DANS LE BANC et l'imputait à NkSL. Un instrument qui accuse son sujet à la
			// place de son propre montage est la faute que ce chantier existe pour ôter.
			NkVector<NkSLCompileError> incErr;
			const NkString pbrSrc = c.Preprocess(pbrFS, NkString("Resources/NKRenderer/Shaders"), &incErr);
			for (const auto &e : incErr) {
				++gFail;
				printf("  [FAIL] pbr.frag.nksl ligne %u : %s\n", e.line, e.message.CStr());
			}

			NkSLCompileResult gl = c.Compile(pbrSrc, NkSLStage::NK_SLStage_Fragment, NkSLTarget::NK_SLTarget_GLSL);
			NkSLCompileResult vk = c.Compile(pbrSrc, NkSLStage::NK_SLStage_Fragment, NkSLTarget::NK_SLTarget_GLSL_Vulkan);
			printf("\n----- PBR FS GLSL-OpenGL (success=%d, %u octets) -----\n%s\n", gl.success ? 1 : 0,
				   (unsigned)gl.source.Size(), gl.source.CStr());
			printf("\n----- PBR FS GLSL-Vulkan (success=%d, %u octets) -----\n%s\n", vk.success ? 1 : 0,
				   (unsigned)vk.source.Size(), vk.source.CStr());
			Juge(gl, "PBR FS GLSL-OpenGL");
			Juge(vk, "PBR FS GLSL-Vulkan");
		}
	}
	printf("\n\n");
	printf("=== NkSL -> backends : VERTEX instancié ===\n");
	Check(c, NkSLTarget::NK_SLTarget_GLSL, NkSLStage::NK_SLStage_Vertex, kInstancedVS, "VS GLSL-OpenGL");
	Check(c, NkSLTarget::NK_SLTarget_GLSL_Vulkan, NkSLStage::NK_SLStage_Vertex, kInstancedVS, "VS GLSL-Vulkan");
	Check(c, NkSLTarget::NK_SLTarget_HLSL_DX11, NkSLStage::NK_SLStage_Vertex, kInstancedVS, "VS HLSL-DX11");
	Check(c, NkSLTarget::NK_SLTarget_HLSL_DX12, NkSLStage::NK_SLStage_Vertex, kInstancedVS, "VS HLSL-DX12");

	printf("\n\n=== NkSL -> backends : FRAGMENT éclairé ===\n");
	Check(c, NkSLTarget::NK_SLTarget_GLSL, NkSLStage::NK_SLStage_Fragment, kInstancedFS, "FS GLSL-OpenGL");
	Check(c, NkSLTarget::NK_SLTarget_GLSL_Vulkan, NkSLStage::NK_SLStage_Fragment, kInstancedFS, "FS GLSL-Vulkan");
	Check(c, NkSLTarget::NK_SLTarget_HLSL_DX11, NkSLStage::NK_SLStage_Fragment, kInstancedFS, "FS HLSL-DX11");
	Check(c, NkSLTarget::NK_SLTarget_HLSL_DX12, NkSLStage::NK_SLStage_Fragment, kInstancedFS, "FS HLSL-DX12");

	CasIndiceMatrice(c, NkSLTarget::NK_SLTarget_HLSL_DX11, "DX11");
	CasIndiceMatrice(c, NkSLTarget::NK_SLTarget_HLSL_DX12, "DX12"); // (15/12/2026, rendu-tr-socle-10)
	CasAtan(c, NkSLTarget::NK_SLTarget_HLSL_DX11, "DX11"); // (15/12/2026, rendu-tr-socle-10)
	CasAtan(c, NkSLTarget::NK_SLTarget_HLSL_DX12, "DX12");
	CasEchantillonneur(c); // (15/12/2026, rendu-tr-socle-11)
	CasChargeMs(c, NkSLTarget::NK_SLTarget_HLSL_DX11, "DX11");
	CasChargeMs(c, NkSLTarget::NK_SLTarget_HLSL_DX12, "DX12");
	CasBlocsEntreEtages(c);

	// LE VERDICT. Avant le 22/08 cette ligne était « return 0; » : le banc
	// affichait success=0 deux fois et rendait « tout va bien ».
	printf("\n=== FIN : %d contrôles, %d en échec ===\n", gTotal, gFail);
	if (gFail != 0) {
		printf("[ECHEC] NkSLCheck : %d/%d conversions NkSL ne passent pas.\n", gFail, gTotal);
		return 1;
	}
	printf("[OK] NkSLCheck : les %d conversions passent.\n", gTotal);
	return 0;
}
