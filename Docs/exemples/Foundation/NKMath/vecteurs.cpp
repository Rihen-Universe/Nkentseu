/**
 * @file vecteurs.cpp
 * @brief Exemple de la documentation (NKMath) : les vecteurs NkVec2f, NkVec3f et NkVec4f.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à vecteurs.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// [extrait:creer]
	const NkVec3f position(1.0f, 2.0f, 3.0f);
	const NkVec3f vitesse(0.5f, 0.0f, -1.0f);
	const NkVec3f rien;                 // sans argument : (0, 0, 0)
	const NkVec3f partout(7.0f);        // un seul nombre : (7, 7, 7)
	NkPrintln("position : {:.1f} {:.1f} {:.1f}", position.x, position.y, position.z);
	NkPrintln("rien : {:.1f} {:.1f} {:.1f}", rien.x, rien.y, rien.z);
	NkPrintln("partout : {:.1f} {:.1f} {:.1f}", partout.x, partout.y, partout.z);
	// [/extrait]

	// [extrait:calculer]
	const NkVec3f apres = position + vitesse * 2.0f; // où sera l'objet après 2 secondes
	NkPrintln("après 2 s : {:.1f} {:.1f} {:.1f}", apres.x, apres.y, apres.z);
	NkPrintln("vitesse : longueur {:.3f}, longueur au carré {:.2f}", vitesse.Len(), vitesse.LenSq());
	NkPrintln("distance entre position et apres : {:.2f}", position.Distance(apres));
	// [/extrait]

	// [extrait:normaliser]
	const NkVec3f direction = NkVec3f(3.0f, 0.0f, 4.0f).Normalized(); // même sens, longueur 1
	NkPrintln("direction : {:.1f} {:.1f} {:.1f}, longueur {:.1f}", direction.x, direction.y, direction.z, direction.Len());
	NkVec3f modifie(0.0f, 10.0f, 0.0f);
	modifie.Normalize(); // change le vecteur lui-même
	NkPrintln("modifié sur place : {:.1f} {:.1f} {:.1f}", modifie.x, modifie.y, modifie.z);
	// [/extrait]

	// [extrait:produits]
	const NkVec3f droite = NkVec3f::Right();
	const NkVec3f haut = NkVec3f::Up();
	NkPrintln("produit scalaire droite . haut : {:.1f}", droite.Dot(haut)); // 0 : les deux sont perpendiculaires
	const NkVec3f devant = droite.Cross(haut); // un vecteur perpendiculaire aux deux
	NkPrintln("produit vectoriel droite x haut : {:.1f} {:.1f} {:.1f}", devant.x, devant.y, devant.z);
	// [/extrait]

	// [extrait:milieu]
	const NkVec3f depart(0.0f, 0.0f, 0.0f);
	const NkVec3f arrivee(10.0f, 20.0f, 0.0f);
	const NkVec3f quart = depart.Lerp(arrivee, 0.25f); // t = 0 donne depart, t = 1 donne arrivee
	NkPrintln("au quart du chemin : {:.1f} {:.1f} {:.1f}", quart.x, quart.y, quart.z);
	const NkVec3f rebond = NkVec3f(1.0f, -1.0f, 0.0f).Reflect(NkVec3f::Up()); // rebond sur un sol horizontal
	NkPrintln("rebond sur le sol : {:.1f} {:.1f} {:.1f}", rebond.x, rebond.y, rebond.z);
	// [/extrait]

	// [extrait:autres]
	const NkVec2f plan(3.0f, 4.0f);
	NkPrintln("vecteur 2D de longueur {:.1f}", plan.Len());
	const NkVec2f tourne = NkVec2f(2.0f, 3.0f).Rotate90();
	NkPrintln("(2, 3) tourné de 90 degrés : {:.1f} {:.1f}", tourne.x, tourne.y);
	const NkVec4f point; // sans argument, w vaut 1 (et non 0) : c'est un point
	NkPrintln("vecteur 4D par défaut : {:.1f} {:.1f} {:.1f} {:.1f}", point.x, point.y, point.z, point.w);
	const NkVec2i cellule(4, 7);                       // des entiers, par exemple pour une grille
	NkPrintln("cellule : {} {}", cellule.x, cellule.y);
	// [/extrait]

	return 0;
}
