/**
 * @file premiers_pas.cpp
 * @brief Exemple de la documentation (NKPhysics) : une bille qui tombe et repose sur un sol, la combinaison de deux
 *        matériaux, et les matériaux des particules 2D.
 *        Compilé et exécuté à chaque construction de la documentation ; sa sortie est comparée à premiers_pas.attendu.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPhysics/NKPhysics.h"
#include "NKContainers/String/NkPrint.h"

int main() {
	using namespace nkentseu;
	using namespace nkentseu::physics;

	// [extrait:monde]
	// Un monde à la gravité terrestre, un sol statique dont le dessus est à y = 1, et une bille de rayon 0,5
	// lâchée de y = 5. La forme est donnée en coordonnées du monde, à la position du corps.
	NkPhysicsWorld world(NkPhysicsConfig{{0.f, -9.81f, 0.f}});
	NkBodyDef sol;
	sol.type = NkBodyType::NK_BodyType_Static;
	world.CreateBody(sol, collision::NkShape::Box3D({0.f, 0.f, 0.f}, {10.f, 1.f, 10.f}));

	NkBodyDef bille;
	bille.type = NkBodyType::NK_BodyType_Dynamic;
	bille.position = {0.f, 5.f, 0.f};
	const NkBodyId id = world.CreateBody(bille, collision::NkShape::Sphere({0.f, 5.f, 0.f}, 0.5f));

	// Quatre secondes à pas fixe de 1/60 s.
	for (int32 i = 0; i < 240; ++i) {
		world.Step(1.f / 60.f);
	}
	const NkRigidBody *b = world.GetBody(id);
	const float32 y = b ? b->position.y : 0.f;
	const float32 vy = b ? b->linearVelocity.y : 0.f;
	NkPrintln("la bille ne traverse pas le sol : {}", (b && y > 1.f) ? "oui" : "non");
	NkPrintln("elle repose, centre vers y = 1,5 : {}", (b && y > 1.44f && y < 1.56f) ? "oui" : "non");
	NkPrintln("sa vitesse verticale est presque nulle : {}", (b && vy > -0.2f && vy < 0.2f) ? "oui" : "non");
	// [/extrait]

	// [extrait:materiaux]
	// Le frottement de deux matériaux se combine selon le mode du PREMIER : NK_Combine_Multiply par défaut (a x b,
	// sans racine), NK_Combine_Average pour la moyenne. La restitution prend le maximum par défaut.
	NkPhysicsMaterial glace;
	glace.dynamicFriction = 0.05f;
	NkPhysicsMaterial caoutchouc;
	caoutchouc.dynamicFriction = 0.9f;
	caoutchouc.restitution = 0.8f;
	NkPrintln("frottement glace / caoutchouc (produit) : {:.3f}", NkMixFriction(glace, caoutchouc));
	glace.frictionMode = NkCombine::NK_Combine_Average;
	NkPrintln("frottement glace / caoutchouc (moyenne) : {:.3f}", NkMixFriction(glace, caoutchouc));
	NkPrintln("restitution glace / caoutchouc (maximum) : {:.2f}", NkMixRestitution(glace, caoutchouc));
	// [/extrait]

	// [extrait:particules]
	// Les matériaux des particules 2D : leur nom pour l'interface, et ceux qui sont traités en fluide.
	const NkMaterialP2D materiaux[] = {NkMaterialP2D::NK_MaterialP2D_Water, NkMaterialP2D::NK_MaterialP2D_Honey,
									   NkMaterialP2D::NK_MaterialP2D_Sand};
	for (const NkMaterialP2D m : materiaux) {
		NkPrintln("{} : fluide {}", NkMaterialP2DName(m), NkIsFluidP2D(m) ? "oui" : "non");
	}
	// [/extrait]

	return 0;
}
