/**
 * @file marche.cpp
 * @brief Exemple de la documentation (NKAnima) : une piste de clés, puis un clip de marche joué par NkAnimationPlayer.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à marche.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKAnima/Clip/NkAnimation.h"
#include "NKMath/NkFunctions.h"
#include "NKMemory/NkAllocator.h"
#include "NKContainers/String/NkPrint.h"

using namespace nkentseu;
using namespace nkentseu::anim;

// Le nombre de marqueurs atteints, compté par la fonction de rappel du lecteur.
static int32 gMarqueurs = 0;

int main() {
	// [extrait:piste]
	// Une piste de nombres : trois clés, triées par temps quel que soit l'ordre d'ajout.
	NkAnimationTrack<float32> hauteur;
	hauteur.AddKey(1.f, 2.f);
	hauteur.AddKey(0.f, 0.f, NkInterpMode::NK_InterpMode_Ease_In_Out);
	hauteur.AddKey(2.f, 4.f, NkInterpMode::NK_InterpMode_Step);
	NkPrintln("piste : {} clés, durée {:.2f} s", hauteur.KeyCount(), hauteur.GetDuration());
	NkPrintln("t = 0,25 s : {:.4f} (entrée et sortie douces)", hauteur.Evaluate(0.25f));
	NkPrintln("t = 0,50 s : {:.4f}", hauteur.Evaluate(0.5f));
	NkPrintln("t = 1,50 s : {:.4f} (segment linéaire)", hauteur.Evaluate(1.5f));
	NkPrintln("t = 9,00 s : {:.4f} (après la dernière clé : sa valeur)", hauteur.Evaluate(9.f));
	NkPrintln("clé au temps 1 : indice {}", hauteur.FindKeyAtTime(1.f));
	// [/extrait]

	// [extrait:clip]
	// Un clip de démonstration : 4 os qui oscillent sur un cycle d'une seconde. Le clip est alloué par
	// l'allocateur par défaut : c'est à nous de le libérer.
	NkAnimationClip *marche = NkAnimationClip::MakeProceduralWalk(4, 1.f);
	NkPrintln("clip « {} » : {} os, durée {:.2f} s, {} clés sur l'os 0", marche->name.CStr(), marche->boneCount,
			  marche->duration, marche->boneTracks[0].KeyCount());
	// [/extrait]

	// [extrait:lecteur]
	// Le lecteur ne possède pas le clip : il le lit. Un marqueur « pas » est posé à mi-cycle.
	NkAnimationPlayer lecteur;
	lecteur.SetClip(marche);
	lecteur.AddMarker(0.5f, "pas");
	lecteur.SetMarkerCallback([](const NkString &nom) {
		++gMarqueurs;
		NkPrintln("  marqueur « {} » atteint", nom.CStr());
	});
	lecteur.Play(NkPlayMode::NK_PlayMode_Loop);
	for (int32 pas = 0; pas < 3; ++pas) {
		lecteur.Update(0.25f);
		// L'os 1 tourne autour de Y (son lacet) et reste à sa hauteur : 1 x 0,15.
		const NkMat4f &os1 = lecteur.GetState().boneMatrices[1];
		const float32 lacet = math::NkDegreesFromRadians(math::NkAtan2(os1[0][2], os1[0][0]));
		NkPrintln("temps {:.2f} s, image {}, cycle {:.2f} : os 1 à la hauteur {:.2f}, lacet {:.2f} degrés",
				  lecteur.GetTime(), lecteur.GetFrame(), lecteur.GetNormTime(), os1[3][1], lacet);
	}
	NkPrintln("marqueurs atteints : {}", gMarqueurs);
	lecteur.Stop();
	NkPrintln("après Stop : en lecture {}, temps {:.2f} s", lecteur.IsPlaying() ? "oui" : "non", lecteur.GetTime());
	// [/extrait]

	// [extrait:liberation]
	// Le clip vit plus longtemps que le lecteur qui le lit ; on le libère par le même allocateur.
	lecteur.SetClip(nullptr);
	memory::NkGetDefaultAllocator().Delete(marche);
	NkPrintln("clip libéré");
	// [/extrait]
	return 0;
}
