/**
 * @file quaternions.cpp
 * @brief Exemple de la documentation (NKMath) : les quaternions NkQuatf, pour tourner sans blocage et mélanger deux rotations.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à quaternions.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// [extrait:creer]
	// Un quaternion se crée avec un angle PUIS un axe.
	const NkQuatf quartDeTour(NkAngle::FromDeg(90.0f), NkVec3f::Up());
	const NkQuatf rien; // sans argument : l'identité, qui ne tourne pas
	NkPrintln("angle de la rotation : {:.1f} degrés", quartDeTour.Angle().Deg());
	NkPrintln("angle de l'identité : {:.1f} degrés", rien.Angle().Deg());
	NkPrintln("longueur : {:.1f}", quartDeTour.Len()); // un quaternion de rotation a la longueur 1
	// [/extrait]

	// [extrait:tourner]
	// Multiplier un quaternion par un vecteur tourne le vecteur.
	const NkVec3f devant = NkVec3f::Forward(); // (0, 0, 1)
	const NkVec3f tourne = quartDeTour * devant;
	NkPrintln("devant tourné de 90 degrés autour de Y : {:.1f} {:.1f} {:.1f}", tourne.x, tourne.y, tourne.z);
	// Le quaternion sait aussi dire où est son « devant ».
	const NkVec3f regard = quartDeTour.Forward();
	NkPrintln("son devant : {:.1f} {:.1f} {:.1f}", regard.x, regard.y, regard.z);
	// [/extrait]

	// [extrait:composer]
	// Deux rotations se composent par une multiplication ; l'inverse défait une rotation.
	const NkQuatf autourDeX(NkAngle::FromDeg(90.0f), NkVec3f::Right());
	const NkQuatf deuxRotations = quartDeTour * autourDeX;
	const NkVec3f resultat = deuxRotations * NkVec3f::Forward();
	NkPrintln("deux rotations de suite : {:.1f} {:.1f} {:.1f}", resultat.x, resultat.y, resultat.z);
	const NkVec3f defait = quartDeTour.Inverse() * tourne;
	NkPrintln("rotation défaite : {:.1f} {:.1f} {:.1f}", defait.x, defait.y, defait.z);
	// [/extrait]

	// [extrait:melanger]
	// SLerp mélange deux rotations : t = 0 donne la première, t = 1 la seconde. À t = 0.5, la rotation à mi-chemin.
	const NkQuatf milieu = rien.SLerp(quartDeTour, 0.5f);
	NkPrintln("à mi-chemin : {:.1f} degrés", milieu.Angle().Deg());
	// [/extrait]

	// [extrait:conversions]
	const NkEulerAngle euler(NkAngle::FromDeg(0.0f), NkAngle::FromDeg(30.0f), NkAngle::FromDeg(0.0f));
	const NkQuatf depuisEuler(euler);
	NkPrintln("depuis trois angles : {:.1f} degrés autour de Y", depuisEuler.Angle().Deg());
	const NkEulerAngle retour = static_cast<NkEulerAngle>(depuisEuler);
	NkPrintln("et retour aux trois angles : lacet {:.1f}", retour.yaw.Deg());
	const NkMat4f matrice = quartDeTour.ToMat4();
	const NkVec3f parMatrice = matrice.TransformPoint(NkVec3f::Forward());
	NkPrintln("par la matrice : {:.1f} {:.1f} {:.1f}", parMatrice.x, parMatrice.y, parMatrice.z);
	// [/extrait]

	// [extrait:regarder]
	// Faire regarder un objet dans une direction horizontale : la direction, puis le haut du monde.
	const NkQuatf vers = NkQuatf::LookAt(NkVec3f(1.0f, 0.0f, 1.0f).Normalized(), NkVec3f::Up());
	const NkVec3f cap = vers.Forward();
	NkPrintln("un objet qui regarde en diagonale : {:.1f} {:.1f} {:.1f}", cap.x, cap.y, cap.z);

	// Pour une direction inclinée, compose un cap (autour de Y) et une inclinaison (autour de X, négative vers le haut).
	const NkQuatf cap90(NkAngle::FromDeg(90.0f), NkVec3f::Up());
	const NkQuatf monte(NkAngle::FromDeg(-45.0f), NkVec3f::Right());
	const NkVec3f incline = (cap90 * monte).Forward();
	NkPrintln("vers la droite et vers le haut : {:.1f} {:.1f} {:.1f}", incline.x, incline.y, incline.z);
	// [/extrait]

	return 0;
}
