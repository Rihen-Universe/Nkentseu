/**
 * @file matrices.cpp
 * @brief Exemple de la documentation (NKMath) : les matrices 4x4 NkMat4f, pour placer, tourner et agrandir des objets.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à matrices.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// [extrait:identite]
	const NkMat4f neutre = NkMat4f::Identity(); // ne change rien
	const NkVec3f point(1.0f, 2.0f, 3.0f);
	const NkVec3f inchange = neutre.TransformPoint(point);
	NkPrintln("identité : {:.1f} {:.1f} {:.1f}", inchange.x, inchange.y, inchange.z);
	// [/extrait]

	// [extrait:transformer]
	const NkMat4f deplacement = NkMat4f::Translation(NkVec3f(10.0f, 0.0f, 0.0f));
	const NkMat4f quartDeTour = NkMat4f::RotationZ(NkAngle::FromDeg(90.0f));
	const NkMat4f agrandir = NkMat4f::Scaling(NkVec3f(2.0f, 2.0f, 2.0f));

	const NkVec3f deplace = deplacement.TransformPoint(NkVec3f(1.0f, 0.0f, 0.0f));
	NkPrintln("déplacé de 10 en x : {:.1f} {:.1f} {:.1f}", deplace.x, deplace.y, deplace.z);
	const NkVec3f tourne = quartDeTour.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
	NkPrintln("tourné de 90 degrés autour de Z : {:.1f} {:.1f} {:.1f}", tourne.x, tourne.y, tourne.z);
	const NkVec3f agrandi = agrandir.TransformPoint(NkVec3f(1.0f, 2.0f, 3.0f));
	NkPrintln("agrandi deux fois : {:.1f} {:.1f} {:.1f}", agrandi.x, agrandi.y, agrandi.z);
	// [/extrait]

	// [extrait:ordre]
	// Un produit de matrices s'applique de droite à gauche : ici on tourne d'abord, on déplace ensuite.
	const NkMat4f tournerPuisDeplacer = deplacement * quartDeTour;
	const NkMat4f deplacerPuisTourner = quartDeTour * deplacement;
	const NkVec3f a = tournerPuisDeplacer.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
	const NkVec3f b = deplacerPuisTourner.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
	NkPrintln("tourner puis déplacer : {:.1f} {:.1f} {:.1f}", a.x, a.y, a.z);
	NkPrintln("déplacer puis tourner : {:.1f} {:.1f} {:.1f}", b.x, b.y, b.z);
	// [/extrait]

	// [extrait:trs]
	// TRS range « position, rotation, échelle » dans une seule matrice : c'est la matrice d'un objet du monde.
	const NkQuatf rotation(NkAngle::FromDeg(90.0f), NkVec3f::Up());
	const NkMat4f monde = NkMat4f::TRS(NkVec3f(5.0f, 0.0f, 0.0f), rotation, NkVec3f(2.0f, 2.0f, 2.0f));
	const NkVec3f coin = monde.TransformPoint(NkVec3f(0.0f, 0.0f, 1.0f));
	NkPrintln("un point de l'objet, placé dans le monde : {:.1f} {:.1f} {:.1f}", coin.x, coin.y, coin.z);
	// [/extrait]

	// [extrait:inverse]
	// L'inverse défait la transformation : du monde vers l'objet.
	const NkMat4f retour = monde.Inverse();
	const NkVec3f retrouve = retour.TransformPoint(coin);
	NkPrintln("retrouvé dans l'objet : {:.1f} {:.1f} {:.1f}", retrouve.x, retrouve.y, retrouve.z);
	NkPrintln("déterminant de l'identité : {:.1f}", neutre.Determinant());
	NkPrintln("déterminant d'un agrandissement par 2 : {:.1f}", agrandir.Determinant());
	// [/extrait]

	// [extrait:camera]
	// Une caméra : la matrice de vue place le monde devant l'oeil, la matrice de projection fait la perspective.
	const NkMat4f vue = NkMat4f::LookAt(NkVec3f(0.0f, 0.0f, 10.0f), NkVec3f(0.0f, 0.0f, 0.0f), NkVec3f::Up());
	const NkVec3f devantCamera = vue.TransformPoint(NkVec3f(0.0f, 0.0f, 0.0f));
	NkPrintln("l'origine vue depuis la caméra : {:.1f} {:.1f} {:.1f}", devantCamera.x, devantCamera.y, devantCamera.z);
	const NkMat4f projection = NkMat4f::Perspective(NkAngle::FromDeg(60.0f), 16.0f / 9.0f, 0.1f, 100.0f);
	NkPrintln("projection : première valeur {:.4f}", projection.mat[0][0]);
	// [/extrait]

	return 0;
}
