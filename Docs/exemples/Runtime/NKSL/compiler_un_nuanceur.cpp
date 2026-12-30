/**
 * @file compiler_un_nuanceur.cpp
 * @brief Exemple de la documentation (NKSL) : un nuanceur NkSL compilé vers deux cibles, puis un texte fautif vérifié.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à compiler_un_nuanceur.attendu.
 *        Le texte généré change avec les générateurs : l'exemple n'affiche que des valeurs fixes ou des comparaisons.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKSL/Compiler/NkSLCompiler.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;

// Un nuanceur de sommets NkSL : la syntaxe de GLSL, avec des annotations @ pour les liaisons et l'étage.
static const char *kSommets = R"NKSL(
@binding(set=0, binding=0)
uniform Camera {
    mat4 viewProj;
} cam;

@location(0) in vec3 aPos;
@location(0) out vec3 vColor;

@stage(vertex)
@entry
void main() {
    vColor = aPos * 0.5 + 0.5;
    gl_Position = cam.viewProj * vec4(aPos, 1.0);
}
)NKSL";

int main() {
	// [extrait:compiler]
	// Un compilateur suffit pour toutes les cibles. Son cache rend un résultat déjà compilé ; ici on le coupe, pour que
	// chaque appel compile vraiment.
	NkSLCompiler compilateur;
	compilateur.EnableCache(false);

	// OpenGL : du GLSL 4.30, liaisons aplaties (layout(binding = N)).
	NkSLCompileResult gl = compilateur.Compile(NkString(kSommets), NkSLStage::NK_SLStage_Vertex, NkSLTarget::NK_SLTarget_GLSL);
	NkPrintln("GLSL réussi : {}", gl.success);
	NkPrintln("GLSL, erreurs : {}", gl.errors.Size());
	NkPrintln("GLSL, c'est du texte : {}", gl.IsText());
	NkPrintln("GLSL, contient main : {}", gl.source.Contains("main"));

	// DirectX 11 : du HLSL SM 5 ; gl_Position devient une sortie SV_Position.
	NkSLCompileResult dx = compilateur.Compile(NkString(kSommets), NkSLStage::NK_SLStage_Vertex, NkSLTarget::NK_SLTarget_HLSL_DX11);
	NkPrintln("HLSL DX11 réussi : {}", dx.success);
	NkPrintln("HLSL DX11, contient SV_Position : {}", dx.source.Contains("SV_Position"));
	// [/extrait]

	// [extrait:verifier]
	// Validate vérifie sans rien générer : prétraitement, syntaxe, sémantique. Ici, il manque un point-virgule.
	NkVector<NkSLCompileError> diagnostics = compilateur.Validate(NkString("void main() { float x = 1.0 }"));
	NkPrintln("texte fautif, diagnostics trouvés : {}", !diagnostics.IsEmpty());
	// [/extrait]
	return (gl.success && dx.success && !diagnostics.IsEmpty()) ? 0 : 1;
}
