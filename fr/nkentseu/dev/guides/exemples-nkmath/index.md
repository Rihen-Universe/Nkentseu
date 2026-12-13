# Les exemples de NKMath

Des programmes complets, compilés et exécutés à chaque construction de la documentation, avec ce qu'ils affichent.


Chaque exemple est un fichier de `Docs/exemples/Foundation/NKMath/`. Jenga le construit comme un programme console, puis `jenga docs exemples` le lance et compare sa sortie à ce qui est attendu. Un exemple qui ne compile plus, ou qui n'affiche plus la même chose, bloque la construction du site.

## Les vecteurs

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMath) : les vecteurs NkVec2f, NkVec3f et NkVec4f.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à vecteurs.attendu.

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	const NkVec3f position(1.0f, 2.0f, 3.0f);
	const NkVec3f vitesse(0.5f, 0.0f, -1.0f);
	const NkVec3f rien;                 // sans argument : (0, 0, 0)
	const NkVec3f partout(7.0f);        // un seul nombre : (7, 7, 7)
	NkPrintln("position : {:.1f} {:.1f} {:.1f}", position.x, position.y, position.z);
	NkPrintln("rien : {:.1f} {:.1f} {:.1f}", rien.x, rien.y, rien.z);
	NkPrintln("partout : {:.1f} {:.1f} {:.1f}", partout.x, partout.y, partout.z);

	const NkVec3f apres = position + vitesse * 2.0f; // où sera l'objet après 2 secondes
	NkPrintln("après 2 s : {:.1f} {:.1f} {:.1f}", apres.x, apres.y, apres.z);
	NkPrintln("vitesse : longueur {:.3f}, longueur au carré {:.2f}", vitesse.Len(), vitesse.LenSq());
	NkPrintln("distance entre position et apres : {:.2f}", position.Distance(apres));

	const NkVec3f direction = NkVec3f(3.0f, 0.0f, 4.0f).Normalized(); // même sens, longueur 1
	NkPrintln("direction : {:.1f} {:.1f} {:.1f}, longueur {:.1f}", direction.x, direction.y, direction.z, direction.Len());
	NkVec3f modifie(0.0f, 10.0f, 0.0f);
	modifie.Normalize(); // change le vecteur lui-même
	NkPrintln("modifié sur place : {:.1f} {:.1f} {:.1f}", modifie.x, modifie.y, modifie.z);

	const NkVec3f droite = NkVec3f::Right();
	const NkVec3f haut = NkVec3f::Up();
	NkPrintln("produit scalaire droite . haut : {:.1f}", droite.Dot(haut)); // 0 : les deux sont perpendiculaires
	const NkVec3f devant = droite.Cross(haut); // un vecteur perpendiculaire aux deux
	NkPrintln("produit vectoriel droite x haut : {:.1f} {:.1f} {:.1f}", devant.x, devant.y, devant.z);

	const NkVec3f depart(0.0f, 0.0f, 0.0f);
	const NkVec3f arrivee(10.0f, 20.0f, 0.0f);
	const NkVec3f quart = depart.Lerp(arrivee, 0.25f); // t = 0 donne depart, t = 1 donne arrivee
	NkPrintln("au quart du chemin : {:.1f} {:.1f} {:.1f}", quart.x, quart.y, quart.z);
	const NkVec3f rebond = NkVec3f(1.0f, -1.0f, 0.0f).Reflect(NkVec3f::Up()); // rebond sur un sol horizontal
	NkPrintln("rebond sur le sol : {:.1f} {:.1f} {:.1f}", rebond.x, rebond.y, rebond.z);

	const NkVec2f plan(3.0f, 4.0f);
	NkPrintln("vecteur 2D de longueur {:.1f}", plan.Len());
	const NkVec2f tourne = NkVec2f(2.0f, 3.0f).Rotate90();
	NkPrintln("(2, 3) tourné de 90 degrés : {:.1f} {:.1f}", tourne.x, tourne.y);
	const NkVec4f point; // sans argument, w vaut 1 (et non 0) : c'est un point
	NkPrintln("vecteur 4D par défaut : {:.1f} {:.1f} {:.1f} {:.1f}", point.x, point.y, point.z, point.w);
	const NkVec2i cellule(4, 7);                       // des entiers, par exemple pour une grille
	NkPrintln("cellule : {} {}", cellule.x, cellule.y);

	return 0;
}
```

Sortie :

```text
position : 1.0 2.0 3.0
rien : 0.0 0.0 0.0
partout : 7.0 7.0 7.0
après 2 s : 2.0 2.0 1.0
vitesse : longueur 1.118, longueur au carré 1.25
distance entre position et apres : 2.24
direction : 0.6 0.0 0.8, longueur 1.0
modifié sur place : 0.0 1.0 0.0
produit scalaire droite . haut : 0.0
produit vectoriel droite x haut : 0.0 0.0 1.0
au quart du chemin : 2.5 5.0 0.0
rebond sur le sol : 1.0 1.0 0.0
vecteur 2D de longueur 5.0
(2, 3) tourné de 90 degrés : -3.0 2.0
vecteur 4D par défaut : 0.0 0.0 0.0 1.0
cellule : 4 7
```


## Les angles et les fonctions de calcul

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMath) : les angles et les fonctions mathématiques de tous les jours.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à angles_et_fonctions.attendu.

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	const NkAngle quart = NkAngle::FromDeg(90.0f);
	NkPrintln("90 degrés valent {:.4f} radians", quart.Rad());
	const NkAngle demi = NkAngle::FromRad(NK_PI_F);
	NkPrintln("pi radians valent {:.1f} degrés", demi.Deg());
	const NkAngle somme = quart + demi;
	NkPrintln("90 + 180 degrés : {:.1f}", somme.Deg());

	// Un NkAngle ramène toujours sa valeur dans un tour : 370 degrés et 10 degrés sont le même angle.
	const NkAngle tour(370.0f);
	NkPrintln("370 degrés devient {:.1f}", tour.Deg());
	const NkAngle negatif(-90.0f);
	NkPrintln("-90 degrés devient {:.1f}", negatif.Deg());

	// Trois angles pour orienter un objet : tangage (axe X), lacet (axe Y), roulis (axe Z).
	const NkEulerAngle orientation(NkAngle::FromDeg(10.0f), NkAngle::FromDeg(45.0f), NkAngle::FromDeg(0.0f));
	NkPrintln("tangage {:.0f}, lacet {:.0f}, roulis {:.0f}", orientation.pitch.Deg(), orientation.yaw.Deg(), orientation.roll.Deg());

	NkPrintln("NkClamp(15, 0, 10) : {}", NkClamp(15, 0, 10)); // reste dans l'intervalle
	NkPrintln("NkClamp(-2.5, 0, 1) : {:.1f}", NkClamp(-2.5f, 0.0f, 1.0f));
	NkPrintln("NkSaturate(1.7) : {:.1f}", NkSaturate(1.7f));  // comme NkClamp entre 0 et 1
	NkPrintln("NkMin(3, 8) : {}, NkMax(3, 8) : {}", NkMin(3, 8), NkMax(3, 8));
	NkPrintln("NkAbs(-4) : {}", NkAbs(-4));

	NkPrintln("NkLerp(10, 20, 0.5) : {:.1f}", NkLerp(10.0f, 20.0f, 0.5f));      // à mi-chemin
	NkPrintln("NkSmoothstep(0.25) : {:.4f}", NkSmoothstep(0.25f));              // démarre et finit en douceur
	NkPrintln("NkSmoothstep(-1) : {:.1f}, NkSmoothstep(2) : {:.1f}", NkSmoothstep(-1.0f), NkSmoothstep(2.0f));

	NkPrintln("NkSqrt(81) : {:.1f}", NkSqrt(81.0f));
	NkPrintln("NkPow(2, 10) : {:.1f}", NkPow(2.0f, 10.0f));
	NkPrintln("NkCbrt(27) : {:.1f}", NkCbrt(27.0f));
	NkPrintln("NkFloor(2.7) : {:.1f}, NkCeil(2.2) : {:.1f}, NkRound(2.5) : {:.1f}", NkFloor(2.7f), NkCeil(2.2f), NkRound(2.5f));
	NkPrintln("NkSin(pi/2) : {:.1f}, NkCos(0) : {:.1f}", NkSin(NK_PI_2_F), NkCos(0.0f));

	// Deux nombres à virgule qui devraient être égaux ne le sont presque jamais exactement.
	const nk_float64 a = 0.1 + 0.2; // en base 2, 0.1 et 0.2 n'ont pas d'écriture exacte
	NkPrintln("0.1 + 0.2 == 0.3 : {}", a == 0.3 ? "oui" : "non");
	NkPrintln("NkNearlyEqual(0.1 + 0.2, 0.3) : {}", NkNearlyEqual(a, 0.3) ? "oui" : "non");
	NkPrintln("NkIsNearlyZero(0.0000001) : {}", NkIsNearlyZero(0.0000001f) ? "oui" : "non");

	NkPrintln("NkGcd(12, 18) : {}", NkGcd(12u, 18u));
	NkPrintln("NkIsPowerOf2(64) : {}, NkNextPowerOf2(100) : {}", NkIsPowerOf2(64u) ? "oui" : "non", NkNextPowerOf2(100u));

	return 0;
}
```

Sortie :

```text
90 degrés valent 1.5708 radians
pi radians valent 180.0 degrés
90 + 180 degrés : -90.0
370 degrés devient 10.0
-90 degrés devient -90.0
tangage 10, lacet 45, roulis 0
NkClamp(15, 0, 10) : 10
NkClamp(-2.5, 0, 1) : 0.0
NkSaturate(1.7) : 1.0
NkMin(3, 8) : 3, NkMax(3, 8) : 8
NkAbs(-4) : 4
NkLerp(10, 20, 0.5) : 15.0
NkSmoothstep(0.25) : 0.1562
NkSmoothstep(-1) : 0.0, NkSmoothstep(2) : 1.0
NkSqrt(81) : 9.0
NkPow(2, 10) : 1024.0
NkCbrt(27) : 3.0
NkFloor(2.7) : 2.0, NkCeil(2.2) : 3.0, NkRound(2.5) : 3.0
NkSin(pi/2) : 1.0, NkCos(0) : 1.0
0.1 + 0.2 == 0.3 : non
NkNearlyEqual(0.1 + 0.2, 0.3) : oui
NkIsNearlyZero(0.0000001) : oui
NkGcd(12, 18) : 6
NkIsPowerOf2(64) : oui, NkNextPowerOf2(100) : 128
```


## Les matrices

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMath) : les matrices 4x4 NkMat4f, pour placer, tourner et agrandir des objets.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à matrices.attendu.

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	const NkMat4f neutre = NkMat4f::Identity(); // ne change rien
	const NkVec3f point(1.0f, 2.0f, 3.0f);
	const NkVec3f inchange = neutre.TransformPoint(point);
	NkPrintln("identité : {:.1f} {:.1f} {:.1f}", inchange.x, inchange.y, inchange.z);

	const NkMat4f deplacement = NkMat4f::Translation(NkVec3f(10.0f, 0.0f, 0.0f));
	const NkMat4f quartDeTour = NkMat4f::RotationZ(NkAngle::FromDeg(90.0f));
	const NkMat4f agrandir = NkMat4f::Scaling(NkVec3f(2.0f, 2.0f, 2.0f));

	const NkVec3f deplace = deplacement.TransformPoint(NkVec3f(1.0f, 0.0f, 0.0f));
	NkPrintln("déplacé de 10 en x : {:.1f} {:.1f} {:.1f}", deplace.x, deplace.y, deplace.z);
	const NkVec3f tourne = quartDeTour.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
	NkPrintln("tourné de 90 degrés autour de Z : {:.1f} {:.1f} {:.1f}", tourne.x, tourne.y, tourne.z);
	const NkVec3f agrandi = agrandir.TransformPoint(NkVec3f(1.0f, 2.0f, 3.0f));
	NkPrintln("agrandi deux fois : {:.1f} {:.1f} {:.1f}", agrandi.x, agrandi.y, agrandi.z);

	// Un produit de matrices s'applique de droite à gauche : ici on tourne d'abord, on déplace ensuite.
	const NkMat4f tournerPuisDeplacer = deplacement * quartDeTour;
	const NkMat4f deplacerPuisTourner = quartDeTour * deplacement;
	const NkVec3f a = tournerPuisDeplacer.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
	const NkVec3f b = deplacerPuisTourner.TransformPoint(NkVec3f(2.0f, 1.0f, 0.0f));
	NkPrintln("tourner puis déplacer : {:.1f} {:.1f} {:.1f}", a.x, a.y, a.z);
	NkPrintln("déplacer puis tourner : {:.1f} {:.1f} {:.1f}", b.x, b.y, b.z);

	// TRS range « position, rotation, échelle » dans une seule matrice : c'est la matrice d'un objet du monde.
	const NkQuatf rotation(NkAngle::FromDeg(90.0f), NkVec3f::Up());
	const NkMat4f monde = NkMat4f::TRS(NkVec3f(5.0f, 0.0f, 0.0f), rotation, NkVec3f(2.0f, 2.0f, 2.0f));
	const NkVec3f coin = monde.TransformPoint(NkVec3f(0.0f, 0.0f, 1.0f));
	NkPrintln("un point de l'objet, placé dans le monde : {:.1f} {:.1f} {:.1f}", coin.x, coin.y, coin.z);

	// L'inverse défait la transformation : du monde vers l'objet.
	const NkMat4f retour = monde.Inverse();
	const NkVec3f retrouve = retour.TransformPoint(coin);
	NkPrintln("retrouvé dans l'objet : {:.1f} {:.1f} {:.1f}", retrouve.x, retrouve.y, retrouve.z);
	NkPrintln("déterminant de l'identité : {:.1f}", neutre.Determinant());
	NkPrintln("déterminant d'un agrandissement par 2 : {:.1f}", agrandir.Determinant());

	// Une caméra : la matrice de vue place le monde devant l'oeil, la matrice de projection fait la perspective.
	const NkMat4f vue = NkMat4f::LookAt(NkVec3f(0.0f, 0.0f, 10.0f), NkVec3f(0.0f, 0.0f, 0.0f), NkVec3f::Up());
	const NkVec3f devantCamera = vue.TransformPoint(NkVec3f(0.0f, 0.0f, 0.0f));
	NkPrintln("l'origine vue depuis la caméra : {:.1f} {:.1f} {:.1f}", devantCamera.x, devantCamera.y, devantCamera.z);
	const NkMat4f projection = NkMat4f::Perspective(NkAngle::FromDeg(60.0f), 16.0f / 9.0f, 0.1f, 100.0f);
	NkPrintln("projection : première valeur {:.4f}", projection.mat[0][0]);

	return 0;
}
```

Sortie :

```text
identité : 1.0 2.0 3.0
déplacé de 10 en x : 11.0 0.0 0.0
tourné de 90 degrés autour de Z : -1.0 2.0 0.0
agrandi deux fois : 2.0 4.0 6.0
tourner puis déplacer : 9.0 2.0 0.0
déplacer puis tourner : -1.0 12.0 0.0
un point de l'objet, placé dans le monde : 7.0 0.0 0.0
retrouvé dans l'objet : 0.0 0.0 1.0
déterminant de l'identité : 1.0
déterminant d'un agrandissement par 2 : 8.0
l'origine vue depuis la caméra : 0.0 0.0 -10.0
projection : première valeur 0.9743
```


## Les quaternions

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMath) : les quaternions NkQuatf, pour tourner sans blocage et mélanger deux rotations.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à quaternions.attendu.

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// Un quaternion se crée avec un angle PUIS un axe.
	const NkQuatf quartDeTour(NkAngle::FromDeg(90.0f), NkVec3f::Up());
	const NkQuatf rien; // sans argument : l'identité, qui ne tourne pas
	NkPrintln("angle de la rotation : {:.1f} degrés", quartDeTour.Angle().Deg());
	NkPrintln("angle de l'identité : {:.1f} degrés", rien.Angle().Deg());
	NkPrintln("longueur : {:.1f}", quartDeTour.Len()); // un quaternion de rotation a la longueur 1

	// Multiplier un quaternion par un vecteur tourne le vecteur.
	const NkVec3f devant = NkVec3f::Forward(); // (0, 0, 1)
	const NkVec3f tourne = quartDeTour * devant;
	NkPrintln("devant tourné de 90 degrés autour de Y : {:.1f} {:.1f} {:.1f}", tourne.x, tourne.y, tourne.z);
	// Le quaternion sait aussi dire où est son « devant ».
	const NkVec3f regard = quartDeTour.Forward();
	NkPrintln("son devant : {:.1f} {:.1f} {:.1f}", regard.x, regard.y, regard.z);

	// Deux rotations se composent par une multiplication ; l'inverse défait une rotation.
	const NkQuatf autourDeX(NkAngle::FromDeg(90.0f), NkVec3f::Right());
	const NkQuatf deuxRotations = quartDeTour * autourDeX;
	const NkVec3f resultat = deuxRotations * NkVec3f::Forward();
	NkPrintln("deux rotations de suite : {:.1f} {:.1f} {:.1f}", resultat.x, resultat.y, resultat.z);
	const NkVec3f defait = quartDeTour.Inverse() * tourne;
	NkPrintln("rotation défaite : {:.1f} {:.1f} {:.1f}", defait.x, defait.y, defait.z);

	// SLerp mélange deux rotations : t = 0 donne la première, t = 1 la seconde. À t = 0.5, la rotation à mi-chemin.
	const NkQuatf milieu = rien.SLerp(quartDeTour, 0.5f);
	NkPrintln("à mi-chemin : {:.1f} degrés", milieu.Angle().Deg());

	const NkEulerAngle euler(NkAngle::FromDeg(0.0f), NkAngle::FromDeg(30.0f), NkAngle::FromDeg(0.0f));
	const NkQuatf depuisEuler(euler);
	NkPrintln("depuis trois angles : {:.1f} degrés autour de Y", depuisEuler.Angle().Deg());
	const NkEulerAngle retour = static_cast<NkEulerAngle>(depuisEuler);
	NkPrintln("et retour aux trois angles : lacet {:.1f}", retour.yaw.Deg());
	const NkMat4f matrice = quartDeTour.ToMat4();
	const NkVec3f parMatrice = matrice.TransformPoint(NkVec3f::Forward());
	NkPrintln("par la matrice : {:.1f} {:.1f} {:.1f}", parMatrice.x, parMatrice.y, parMatrice.z);

	// Faire regarder un objet dans une direction horizontale : la direction, puis le haut du monde.
	const NkQuatf vers = NkQuatf::LookAt(NkVec3f(1.0f, 0.0f, 1.0f).Normalized(), NkVec3f::Up());
	const NkVec3f cap = vers.Forward();
	NkPrintln("un objet qui regarde en diagonale : {:.1f} {:.1f} {:.1f}", cap.x, cap.y, cap.z);

	// Pour une direction inclinée, compose un cap (autour de Y) et une inclinaison (autour de X, négative vers le haut).
	const NkQuatf cap90(NkAngle::FromDeg(90.0f), NkVec3f::Up());
	const NkQuatf monte(NkAngle::FromDeg(-45.0f), NkVec3f::Right());
	const NkVec3f incline = (cap90 * monte).Forward();
	NkPrintln("vers la droite et vers le haut : {:.1f} {:.1f} {:.1f}", incline.x, incline.y, incline.z);

	return 0;
}
```

Sortie :

```text
angle de la rotation : 90.0 degrés
angle de l'identité : 0.0 degrés
longueur : 1.0
devant tourné de 90 degrés autour de Y : 1.0 0.0 0.0
son devant : 1.0 0.0 0.0
deux rotations de suite : 0.0 -1.0 0.0
rotation défaite : 0.0 0.0 1.0
à mi-chemin : 45.0 degrés
depuis trois angles : 30.0 degrés autour de Y
et retour aux trois angles : lacet 30.0
par la matrice : 1.0 0.0 0.0
un objet qui regarde en diagonale : 0.7 0.0 0.7
vers la droite et vers le haut : 0.7 0.7 0.0
```


## Les couleurs

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMath) : les couleurs NkColor (huit bits par canal), NkColorF et NkHSV.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à couleurs.attendu.

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	const NkColor orange(255, 128, 0);          // rouge, vert, bleu ; l'opacité vaut 255 par défaut
	const NkColor fantome(255, 255, 255, 64);   // blanc, presque transparent
	NkPrintln("orange : {} {} {} opacité {}", static_cast<nk_uint32>(orange.r), static_cast<nk_uint32>(orange.g),
	          static_cast<nk_uint32>(orange.b), static_cast<nk_uint32>(orange.a));
	NkPrintln("fantôme : opacité {}", static_cast<nk_uint32>(fantome.a));
	const NkColor rouge = NkColor::Red; // des couleurs toutes faites
	NkPrintln("rouge : {} {} {}", static_cast<nk_uint32>(rouge.r), static_cast<nk_uint32>(rouge.g), static_cast<nk_uint32>(rouge.b));

	// Avec des nombres entre 0 et 1, comme dans un shader.
	const NkColor moitie = NkColor::RGBf(0.5f, 0.5f, 0.5f);
	NkPrintln("gris moitié : {}", static_cast<nk_uint32>(moitie.r));
	const NkColorF enReel = moitie.ToColorF();
	NkPrintln("en réel : {:.2f}", enReel.r);

	const NkColor clair = rouge.Lighten(0.5f);
	const NkColor sombre = rouge.Darken(0.5f);
	NkPrintln("rouge éclairci : {} {} {}", static_cast<nk_uint32>(clair.r), static_cast<nk_uint32>(clair.g), static_cast<nk_uint32>(clair.b));
	NkPrintln("rouge assombri : {} {} {}", static_cast<nk_uint32>(sombre.r), static_cast<nk_uint32>(sombre.g), static_cast<nk_uint32>(sombre.b));
	const NkColor transparent = rouge.WithAlpha(100);
	NkPrintln("rouge à moitié transparent : opacité {}", static_cast<nk_uint32>(transparent.a));
	const NkColor gris = orange.ToGrayscale();
	NkPrintln("orange en gris : r = g = b : {}", (gris.r == gris.g && gris.g == gris.b) ? "oui" : "non");

	const NkColor bleu = NkColor::Blue;
	const NkColor milieu = rouge.Lerp(bleu, 0.5f); // à mi-chemin entre rouge et bleu
	NkPrintln("rouge et bleu à parts égales : {} {} {}", static_cast<nk_uint32>(milieu.r), static_cast<nk_uint32>(milieu.g),
	          static_cast<nk_uint32>(milieu.b));

	// Teinte, saturation, valeur : pratique pour faire tourner les couleurs d'un arc-en-ciel.
	const NkHSV vert = NkColor::Green.ToHSV();
	NkPrintln("le vert a la teinte {:.0f} degrés", vert.hue);
	const NkColor tourne = NkColor::FromHSV(NkHSV(240.0f, 100.0f, 100.0f));
	NkPrintln("teinte 240, saturation 100, valeur 100 : {} {} {}", static_cast<nk_uint32>(tourne.r), static_cast<nk_uint32>(tourne.g),
	          static_cast<nk_uint32>(tourne.b));

	return 0;
}
```

Sortie :

```text
orange : 255 128 0 opacité 255
fantôme : opacité 64
rouge : 255 0 0
gris moitié : 127
en réel : 0.50
rouge éclairci : 255 127 127
rouge assombri : 127 0 0
rouge à moitié transparent : opacité 100
orange en gris : r = g = b : oui
rouge et bleu à parts égales : 127 0 127
le vert a la teinte 120 degrés
teinte 240, saturation 100, valeur 100 : 0 0 255
```


## Le hasard

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMath) : les nombres au hasard, NkRandom (hasard libre) et NkLcg32 (hasard rejouable).
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à aleatoire.attendu.

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// NkRand donne des nombres différents à chaque lancement du programme.
	// L'exemple ne montre donc que ce qui est vrai à chaque fois : la valeur reste dans ses bornes.
	bool toutBon = true;
	for (int essai = 0; essai < 1000; ++essai) {
		const nk_int32 de = NkRand.NextInt32(1, 7);          // de 1 à 6 : la borne haute est exclue
		const nk_float32 reel = NkRand.NextFloat32(-1.0f, 1.0f); // dans [-1, 1[
		if (de < 1 || de > 6 || reel < -1.0f || reel >= 1.0f) {
			toutBon = false;
		}
	}
	NkPrintln("1000 tirages dans leurs bornes : {}", toutBon ? "oui" : "non");

	// NkLcg32 part d'une graine : la même graine redonne toujours la même suite, sur toutes les machines.
	NkLcg32 premier(42u);
	NkLcg32 second(42u);
	NkPrintln("même graine, premier nombre : {} et {}", premier.NextUInt32(), second.NextUInt32());
	NkPrintln("même graine, deuxième nombre : {} et {}", premier.NextUInt32(), second.NextUInt32());

	NkLcg32 autre(43u);
	NkPrintln("graine 43, premier nombre : {}", autre.NextUInt32());

	// Seed ramène le générateur au début ; State garde sa position pour reprendre plus tard.
	NkLcg32 monde(7u);
	const nk_uint32 a = monde.NextUInt32();
	monde.Seed(7u);
	const nk_uint32 b = monde.NextUInt32();
	NkPrintln("après Seed(7), on retrouve le même premier nombre : {}", a == b ? "oui" : "non");
	const nk_float32 reel = monde.NextFloat32(); // dans [0, 1[
	NkPrintln("un réel dans [0, 1[ : {}", (reel >= 0.0f && reel < 1.0f) ? "oui" : "non");
	NkPrintln("un entier dans [0, 6[ : {}", monde.NextUInt32(6u) < 6u ? "oui" : "non");

	return 0;
}
```

Sortie :

```text
1000 tirages dans leurs bornes : oui
même graine, premier nombre : 1083814273 et 1083814273
même graine, deuxième nombre : 378494188 et 378494188
graine 43, premier nombre : 1085478798
après Seed(7), on retrouve le même premier nombre : oui
un réel dans [0, 1[ : oui
un entier dans [0, 6[ : oui
```


## Rectangles, segments et plages

```cpp
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// Exemple de la documentation (NKMath) : les rectangles (NkRect2i, NkRect2f), les segments et les plages de valeurs.
// Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à formes_2d.attendu.

#include "NKMath/NKMath.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::math;

	// Un rectangle : sa position (x, y) est son coin en haut à gauche, puis sa largeur et sa hauteur.
	const NkRect2i bouton(10, 20, 100, 50);
	NkPrintln("bouton : x {} y {} largeur {} hauteur {}", bouton.x, bouton.y, bouton.width, bouton.height);
	NkPrintln("le point (20, 40) est dedans : {}", bouton.Contains(20, 40) ? "oui" : "non");
	NkPrintln("le point (200, 40) est dedans : {}", bouton.Contains(200, 40) ? "oui" : "non");
	NkPrintln("le coin bas droit (110, 70) est dedans : {}", bouton.Contains(110, 70) ? "oui" : "non"); // le bord bas et droit est exclu
	const NkVec2i milieu = bouton.GetCenter();
	NkPrintln("centre : {} {}", milieu.x, milieu.y);

	const NkSegment ligne(0.0f, 0.0f, 3.0f, 4.0f); // du point (0, 0) au point (3, 4)
	NkPrintln("longueur du segment : {:.1f}", ligne.Length());
	NkPrintln("début : {:.1f} {:.1f}, fin : {:.1f} {:.1f}", ligne.points[0].x, ligne.points[0].y, ligne.points[1].x, ligne.points[1].y);

	// Une plage va d'un minimum à un maximum. Si tu donnes les bornes à l'envers, elle les remet dans l'ordre.
	const NkRange vie(0.0f, 100.0f);
	NkPrintln("longueur {:.0f}, centre {:.0f}", vie.Length(), vie.Center());
	NkPrintln("42 est dans la plage : {}", vie.Contains(42.0f) ? "oui" : "non");
	NkPrintln("150 ramené dans la plage : {:.0f}", vie.Clamp(150.0f));
	const NkRange renversee(10.0f, 2.0f);
	NkPrintln("plage (10, 2) : de {:.0f} à {:.0f}", renversee.GetMin(), renversee.GetMax());
	const NkRange autre(50.0f, 200.0f);
	NkPrintln("les deux plages se touchent : {}", vie.Overlaps(autre) ? "oui" : "non");
	const NkRange commun = NkRange::Intersect(vie, autre);
	NkPrintln("partie commune : de {:.0f} à {:.0f}", commun.GetMin(), commun.GetMax());

	return 0;
}
```

Sortie :

```text
bouton : x 10 y 20 largeur 100 hauteur 50
le point (20, 40) est dedans : oui
le point (200, 40) est dedans : non
le coin bas droit (110, 70) est dedans : non
centre : 60 45
longueur du segment : 5.0
début : 0.0 0.0, fin : 3.0 4.0
longueur 100, centre 50
42 est dans la plage : oui
150 ramené dans la plage : 100
plage (10, 2) : de 2 à 10
les deux plages se touchent : oui
partie commune : de 50 à 100
```

