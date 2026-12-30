/**
 * @file premiers_pas.cpp
 * @brief Exemple de la documentation (NKCollision) : un monde de collision, deux sphères qui se touchent, leurs
 *        événements d'entrée, de séjour et de sortie, puis un rayon.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à premiers_pas.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKCollision/NKCollision.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::collision;

	// [extrait:monde]
	// Un monde, deux sphères de rayon 1 : leurs centres sont à 1,5 l'un de l'autre, elles se chevauchent de 0,5.
	NkWorld world;
	const uint32 a = world.AddBody(NkShape::Sphere({0.f, 0.f, 0.f}, 1.f));
	const uint32 b = world.AddBody(NkShape::Sphere({1.5f, 0.f, 0.f}, 1.f));
	NkPrintln("corps : {} et {}", a, b);

	// Step cherche les paires en contact. La normale va du plus petit identifiant (a) vers l'autre (b).
	world.Step();
	for (uint32 i = 0; i < (uint32)world.Pairs().Size(); ++i) {
		const NkCollisionPair &p = world.Pairs()[i];
		NkPrintln("paire {} - {} : normale ({:.1f}, {:.1f}, {:.1f}), profondeur {:.2f}", p.a, p.b,
				  p.manifold.normal.x, p.manifold.normal.y, p.manifold.normal.z, p.manifold.points[0].depth);
	}
	NkPrintln("pas 1 : entrées {}, séjours {}, sorties {}", (uint32)world.EnterEvents().Size(),
			  (uint32)world.StayEvents().Size(), (uint32)world.ExitEvents().Size());

	// Au pas suivant, la même paire est un séjour.
	world.Step();
	NkPrintln("pas 2 : entrées {}, séjours {}, sorties {}", (uint32)world.EnterEvents().Size(),
			  (uint32)world.StayEvents().Size(), (uint32)world.ExitEvents().Size());

	// On éloigne b par SetShape (qui tient la phase large à jour) : la paire sort.
	world.SetShape(b, NkShape::Sphere({5.f, 0.f, 0.f}, 1.f));
	world.Step();
	NkPrintln("pas 3 : entrées {}, séjours {}, sorties {}", (uint32)world.EnterEvents().Size(),
			  (uint32)world.StayEvents().Size(), (uint32)world.ExitEvents().Size());
	// [/extrait]

	// [extrait:rayon]
	// Un rayon part de x = -5 vers +x : il touche d'abord la sphère a, sur sa face gauche.
	NkRay3D rayon;
	rayon.origin = {-5.f, 0.f, 0.f};
	rayon.dir = {1.f, 0.f, 0.f};
	NkRayHit3D touche;
	if (world.Raycast3D(rayon, touche)) {
		NkPrintln("rayon : corps {}, distance {:.2f}, point ({:.1f}, {:.1f}, {:.1f})", touche.bodyId, touche.t,
				  touche.point.x, touche.point.y, touche.point.z);
	}
	// [/extrait]

	return 0;
}
