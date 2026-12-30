/**
 * @file NkGarment.h
 * @brief Vêtements procéduraux sur un squelette (cape, foulard, jupe, t-shirt, chemise, robe, pantalon, chapeau) :
 *        mesures du corps, construction en panneaux de tissu cousus et épinglés aux os.
 * @details VÊTEMENTS PROCÉDURAUX sur un squelette (2026-09-05).
 *          Rodolf : « tu génères des vêtements : robe, jupe, pantalon, chemise, t-shirt,
 *          foulard, chapeau, cape ». Chaque vêtement est UNE fonction qui prend les
 *          MESURES du corps (lues sur les os et les capsules du mannequin : largeur
 *          d'épaules, rayon de taille, longueur de jambe...) et rend un NkCloth déjà
 *          ÉPINGLÉ aux bons os (épingles à cible : la rangée épinglée suit l'os
 *          rigidement, le reste est simulé).
 *
 *          CONSTRUCTIONS, du simple au complexe :
 *            cape      rectangle derrière le dos, rangée haute épinglée à la POITRINE
 *            foulard   anneau autour du cou (tube fermé, évasé sur les épaules), rangée
 *                      haute épinglée au COU
 *            jupe      tube fermé de la taille à l'ourlet (évasé), rangée haute épinglée
 *                      aux HANCHES, ourlet libre
 *            t-shirt   tube du corps (épaules -> hanches, épinglé à la POITRINE) + deux
 *                      manches courtes (tubes autour du bras), COUSUES au corps : la
 *                      couture = contraintes de distance entre bords (rangée haute de la
 *                      manche <-> particules les plus proches du corps), rien d'épinglé
 *                      sur la manche -- elle tient par la couture et le bras
 *            chemise   t-shirt à manches longues (jusqu'au poignet), corps plus long
 *            robe      corsage (tube épinglé à la poitrine) + jupe NON épinglée, cousue
 *                      au bas du corsage : la jupe pend de la couture
 *            pantalon  ceinture (tube épinglé aux hanches) + deux jambes (tubes autour
 *                      de chaque jambe, de la ceinture à la cheville) cousues à la
 *                      ceinture ; pas de panneau d'entrejambe : les deux tubes se
 *                      recouvrent entre les cuisses (nommé, non fait : le fond)
 *            chapeau   RIGIDE, attaché à la tête (NkHat) : pas de simulation
 *
 *          Un vêtement = plusieurs PANNEAUX dans un seul NkCloth (AppendPanel), donc une
 *          seule liste de colliders, une seule auto-collision, un seul pas.
 *
 *          Ce qui attend les mannequins de Rodolf (homme et femme) : les mesures sont
 *          lues sur le squelette, donc un rig Mixamo ou CesiumMan les fournit déjà ; ce
 *          qui manque est l'ajustement fin (aisance par zone, pinces, ourlets, un vrai
 *          patron) et les tissus par matière (compliances, densité) -- nommé.
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKGARMENT_H__
#define __NKENTSEU_NKPHYSICS_NKGARMENT_H__
#include "NKPhysics/NkCloth.h"
#include "NKPhysics/NkMannequin.h"

namespace nkentseu {
	namespace physics {

		// Les mesures d'un corps au repos, dans le monde. Tout ce que les vêtements lisent.
		/**
		 * @brief Mesures d'un corps au repos, en repère monde : repère du corps (haut, droite, avant), positions des
		 *        joints utiles, longueurs (taille, épaules, hanches, torse, jambe, bras) et rayons lus sur les capsules
		 *        du mannequin. C'est tout ce que les vêtements lisent du corps.
		 * @ingroup PhysicsModule
		 */
		struct NkBodyMeasures {
				bool valid = false; ///< Vrai si les mesures sont exploitables.
				/// @brief repère du corps : haut, droite (de l'épaule gauche vers la droite), avant (up x right)
				NkVec3f up{0.f, 1.f, 0.f}, right{-1.f, 0.f, 0.f}, forward{0.f, 0.f, 1.f};
				/// @brief positions de joints (monde, repos)
				NkVec3f hips, chest, neck, head, headTop;
				/// @brief Positions des épaules, bras, coudes et mains (gauche, droite).
				NkVec3f lShoulder, rShoulder, lUpperArm, rUpperArm, lElbow, rElbow, lHand, rHand;
				/// @brief Positions des cuisses, genoux et pieds (gauche, droite).
				NkVec3f lUpLeg, rUpLeg, lKnee, rKnee, lFoot, rFoot;
				// longueurs (m)
				float32 height = 0.f;		 ///< sommet du squelette - bas
				float32 shoulderWidth = 0.f; ///< |épaule G - épaule D| (bras si pas d'épaule)
				float32 hipWidth = 0.f;		 ///< |cuisse G - cuisse D|
				float32 torsoLength = 0.f;	 ///< cou - hanches
				float32 legLength = 0.f;	 ///< cuisse - pied
				float32 armLength = 0.f;	 ///< bras - main
				/// @brief rayons (m), lus sur les capsules du mannequin
				float32 waistRadius = 0.f, chestRadius = 0.f, neckRadius = 0.f, headRadius = 0.f;
				/// @brief Rayons des cuisses, mollets, bras et avant-bras.
				float32 thighRadius = 0.f, calfRadius = 0.f, upperArmRadius = 0.f, forearmRadius = 0.f;
				float32 pelvisRadius = 0.f; ///< capsules hanches -> cuisses : ce que le bassin occupe sous les hanches
		};

		// Lit les mesures. Faux si la carte ne suffit pas (Resolve faux) ; les rayons manquants
		// sont estimés depuis la taille (dits dans `estimatedRadii`).
		/**
		 * @brief Lit les mesures d'un corps au repos. Les joints absents de la carte sont remplacés par des voisins ou
		 *        des proportions de la taille ; un rayon que le mannequin ne donne pas est estimé comme une fraction de
		 *        la taille.
		 * @param mannequin Mannequin dont les capsules donnent les rayons.
		 * @param map Carte humanoïde ; hanches, poitrine, bras et cuisses (gauches et droits) y sont obligatoires.
		 * @param skel Squelette au repos (positions des joints en monde).
		 * @param out Mesures écrites ; out.valid vaut true en cas de réussite.
		 * @param estimatedRadii Si non nul, reçoit le nombre de rayons estimés depuis la taille.
		 * @return false si un joint obligatoire manque à la carte ; true sinon.
		 */
		bool NkMeasureBody(const NkMannequin &mannequin, const NkHumanoidMap &map, const NkSkeletonBind &skel,
						   NkBodyMeasures &out, uint32 *estimatedRadii = nullptr);

		/**
		 * @brief Sortes de vêtements simulés : cape, foulard, jupe, t-shirt, chemise, robe, pantalon
		 *        (NK_GarmentKind_Count en donne le nombre).
		 * @ingroup PhysicsModule
		 */
		enum NkGarmentKind : uint8 {
			NK_GarmentKind_Cape = 0, ///< Cape.
			NK_GarmentKind_Scarf, ///< Écharpe.
			NK_GarmentKind_Skirt, ///< Jupe.
			NK_GarmentKind_Tshirt, ///< T-shirt.
			NK_GarmentKind_Shirt, ///< Chemise.
			NK_GarmentKind_Dress, ///< Robe.
			NK_GarmentKind_Trousers, ///< Pantalon.
			NK_GarmentKind_Count ///< Nombre de sortes de vêtements.
		};

		/**
		 * @brief Nom court d'une sorte de vêtement.
		 * @param k Sorte de vêtement.
		 * @return « cape », « foulard », « jupe », « tshirt », « chemise », « robe » ou « pantalon » ; « ? » hors
		 *         bornes.
		 */
		const char *NkGarmentName(NkGarmentKind k) noexcept;
		// "cape" / "jupe" / ... -> genre ; faux si inconnu
		/**
		 * @brief Retrouve la sorte de vêtement d'après son nom court (celui de NkGarmentName) ; « t-shirt » est aussi
		 *        accepté.
		 * @param name Nom à reconnaître (sensible à la casse).
		 * @param out Reçoit la sorte trouvée ; inchangé sinon.
		 * @return true si le nom est reconnu ; false sinon, ou si name est nul.
		 */
		bool NkGarmentFromName(const char *name, NkGarmentKind &out) noexcept;

		// COMMENT CE VÊTEMENT VOIT LE CORPS. Mesuré le 2026-09-05 dans les deux sens, sur la même
		// course : un grand vêtement LÂCHE (cape) va deux fois mieux avec la distance exacte au
		// maillage (étirement moyen 3,03 % -> 1,58 %) parce qu'un champ à cellule finie « respire »
		// d'une image à l'autre ; un vêtement SERRÉ et compact (foulard) va vingt fois mieux avec un
		// champ fin sur sa boîte (0,18 % contre 28,93 %) parce que ses particules touchent en
		// permanence et que la normale exacte saute d'un triangle à l'autre là où le champ lisse.
		// Ce n'est donc pas un réglage global : c'est une propriété DE LA PIÈCE.
		/**
		 * @brief Manière dont un vêtement voit le corps pour ses collisions : NK_GarmentCollision_Auto (décidée sur le
		 *        serrage mesuré au repos), NK_GarmentCollision_Field (champ de distance fin sur la boîte du vêtement),
		 *        NK_GarmentCollision_Exact (distance exacte au maillage, par particule). C'est une propriété de la
		 *        pièce, pas un réglage global.
		 * @ingroup PhysicsModule
		 */
		enum class NkGarmentCollision : uint8 {
			NK_GarmentCollision_Auto = 0,  ///< décidé sur le SERRAGE mesuré au repos (voir NkGarmentAutoCollision)
			NK_GarmentCollision_Field = 1, ///< champ de distance fin sur la boîte du vêtement
			NK_GarmentCollision_Exact = 2, ///< distance exacte au maillage, par particule
		};
		/**
		 * @brief Nom lisible d'une manière de collision.
		 * @param c Manière de collision.
		 * @return « champ fin », « distance exacte » ou « auto ».
		 */
		const char *NkGarmentCollisionName(NkGarmentCollision c) noexcept;
		// Le défaut de chaque pièce, avant toute mesure : serré -> champ, lâche -> exact.
		/**
		 * @brief Manière de collision par défaut d'une sorte de vêtement, avant toute mesure.
		 * @param k Sorte de vêtement.
		 * @return NK_GarmentCollision_Field pour le foulard, NK_GarmentCollision_Exact pour la cape, la jupe et la
		 *        robe, NK_GarmentCollision_Auto pour les autres.
		 */
		NkGarmentCollision NkGarmentDefaultCollision(NkGarmentKind k) noexcept;
		// La règle d'`NK_GarmentCollision_Auto`, à partir du SERRAGE (distance moyenne des particules libres au corps,
		// en mètres, mesurée au repos par l'appelant qui a le corps) : sous le seuil, le vêtement
		// touche en permanence et veut un champ ; au-dessus, il pend et veut la distance exacte.
		// Seuil mesuré : foulard 0,006 m -> champ ; cape 0,05 m -> exact.
		/**
		 * @brief Règle de NK_GarmentCollision_Auto : un vêtement serré (sous le seuil) touche sans cesse le corps et
		 *        prend le champ ; un vêtement lâche pend et prend la distance exacte.
		 * @param meanClearance Serrage : distance moyenne des particules libres au corps, en mètres, mesurée au repos
		 *                      par l'appelant.
		 * @param threshold Seuil, en mètres (0,02 par défaut).
		 * @return NK_GarmentCollision_Field si meanClearance est sous le seuil ; NK_GarmentCollision_Exact sinon.
		 */
		NkGarmentCollision NkGarmentAutoCollision(float32 meanClearance, float32 threshold = 0.02f) noexcept;

		/**
		 * @brief Réglages de construction d'un vêtement : espacement des particules, densité surfacique, aisance,
		 *        épaisseur, frottement, amortissement, sous-pas et itérations du tissu, auto-collision.
		 * @ingroup PhysicsModule
		 */
		struct NkGarmentParams {
				float32 spacing = 0.03f;	///< m entre particules
				float32 areaDensity = 0.2f; ///< kg/m² (coton léger 0,15-0,25)
				float32 ease = 0.02f;		///< m d'aisance entre le corps et le tissu
				float32 thickness = 0.006f; ///< rayon d'une particule (NkClothParams::thickness)
				float32 friction = 0.3f; ///< Frottement du tissu.
				float32 damping = 1.f; ///< Amortissement.
				// 32 x 2 : mesuré (h4) / (h7) -- à 16 x 2 une jupe de 20 rangées pendue à sa ceinture
				// s'étire de 4,3 % au repos et 7 % en marche (la charge ne se propage pas assez le
				// long des colonnes, en-tête de NkCloth) ; à 32 x 2 elle passe sous 1 % / 2 %.
				// 32 x 4 : une jupe de 20 rangées pendue à sa ceinture restait à 1,03 % au repos et 4,7 %
				// en marche à 32 x 2 ; le coût est mesuré dans la sonde (échanges, DECISIONS).
				// (25/12/2026) 128 x 1 : le même nombre de résolutions par image que 32 x 4, mais
				// quatre fois plus de départs (la charge entrée à chaque sous-pas, g h², est seize fois plus petite).
				// N'est stable qu'avec stiffConvergence (sans les balayages près des épingles, la robe explose à
				// 128 x 1 : 72 %, essais m_noring). Avant : uint32 substeps = 32, iterations = 4;
				uint32 substeps = 128, iterations = 1; ///< Sous-pas et itérations par image.
				bool selfCollision = false; ///< Active l'auto-collision.
				/// @brief LA CONVERGENCE DES CONTRAINTES RAIDES (25/12/2026). Les six vêtements rouges (h4
				/// chemise, robe, pantalon ; h7 jupe, t-shirt, pantalon) ne l'étaient pas par le contact : aucune
				/// particule rapide n'y touche une forme (DIAG). Le tissu inextensible, résolu par Gauss-Seidel, garde
				/// un reste d'allongement (le poids de la jupe sur la couture de la taille, 1,6 % au repos, immobile)
				/// et ce reste, devenu vitesse, nourrit une vibration transverse. vrai : la résolution ordonnée des
				/// bords vers les épingles, 4 balayages en plus des raides à 6 anneaux ou moins d'une épingle, la
				/// borne raide des paires de flexion, la projection des vitesses et l'amortissement de la flèche
				/// (NkClothParams, « la convergence des contraintes raides » et bendDamping) ; faux = l'ancien
				/// réglage (à utiliser avec 32 x 4).
				bool stiffConvergence = true;
		};

		// Une épingle : la particule suit `bone` rigidement (offset dans le repère de l'os au repos).
		/**
		 * @brief Épingle d'un vêtement : la particule suit l'os rigidement, à la position local exprimée dans le repère
		 *        de l'os au repos.
		 * @ingroup PhysicsModule
		 */
		struct NkGarmentPin {
				uint32 particle = 0; ///< Particule épinglée.
				int32 bone = -1; ///< Os qui la porte (-1 : aucun).
				NkVec3f local; ///< Position dans le repère de l'os.
		};

		/**
		 * @brief Vêtement simulé : un NkCloth fait d'un ou plusieurs panneaux cousus, épinglé aux os, avec sa manière
		 *        de collision, son nombre de coutures, de panneaux et sa masse.
		 * @ingroup PhysicsModule
		 */
		class NkGarment {
			public:
				NkGarmentKind kind = NK_GarmentKind_Cape; ///< Sorte de vêtement.
				NkCloth cloth; ///< Le tissu simulé.
				NkVector<NkGarmentPin> pins; ///< Les épingles au corps.
				NkGarmentCollision collision = NkGarmentCollision::NK_GarmentCollision_Auto; ///< comment il voit le corps
				uint32 seams = 0;	///< contraintes de couture (entre panneaux)
				uint32 pieces = 0;	///< panneaux
				float32 mass = 0.f; ///< kg

				/** @brief Un vêtement vide : aucun panneau, masse nulle. */
				NkGarment() = default;
				/** @brief La copie est interdite. */
				NkGarment(const NkGarment &) = delete;
				/** @brief L'affectation par copie est interdite. */
				NkGarment &operator=(const NkGarment &) = delete;

				// Construit le vêtement sur le corps au repos et l'épingle. Avec le mannequin, chaque
				// panneau est AJUSTÉ HORS DU CORPS avant que ses longueurs de repos soient prises
				// (mesuré : un anneau épinglé posé dans la sphère de la tête ou dans la clavicule
				// donnait 16 / 55 mm de pénétration permanente et 100-290 % d'étirement -- une
				// épingle dans une capsule n'en sort jamais). L'ajustement est DIRECTIONNEL : un anneau
				// est poussé le long de son rayon, une nappe le long de sa normale, jusqu'à sortir --
				// pousser vers la surface la plus proche projetait des voisines sur le même point
				// (mesuré : arêtes de repos 0 mm à l'aisselle et à l'entrejambe, 3 000 % d'étirement).
				// Une manche ne s'ajuste que contre son bras, une jambe contre sa jambe. Les capsules
				// au repos sont aussi copiées dans cloth.colliders.
				// `bodyMesh` (facultatif, la peau au REPOS) : le patron est aussi poussé hors du
				// MAILLAGE, pas seulement hors des capsules. Mesuré le 05/09 sur XBot (28 374
				// sommets) : avec les capsules seules, une jupe garde 136-142 particules sur 1 302
				// À L'INTÉRIEUR du corps en permanence -- la capsule du bassin (quantile 0,9 : 144 mm,
				// quantile 1,0 : 164 mm) est plus mince que le ventre et les fesses, et passer le
				// quantile de 0,9 à 1,0 ne fait tomber le compte que de 142 à 136. Le rayon d'une
				// capsule ne peut pas décrire une section qui n'est pas un disque : c'est le maillage
				// qui tranche.
				/**
				 * @brief Construit le vêtement sur le corps au repos, l'ajuste hors du corps (le long du rayon d'un
				 *        anneau, de la normale d'une nappe ; une manche contre son bras, une jambe contre sa jambe),
				 *        puis l'épingle. Les capsules du mannequin au repos sont copiées dans cloth.colliders. Remplace
				 *        tout vêtement construit avant.
				 * @param k Sorte de vêtement.
				 * @param body Mesures du corps ; elles doivent être valides.
				 * @param map Carte humanoïde.
				 * @param skel Squelette au repos.
				 * @param params Réglages de construction.
				 * @param mannequin Mannequin facultatif : avec lui, chaque panneau est poussé hors des capsules avant
				 *                  que ses longueurs de repos soient prises.
				 * @param bodyMesh Peau au repos facultative : le patron est aussi poussé hors du maillage, pas
				 *                 seulement hors des capsules.
				 * @return true si le vêtement a au moins une particule ; false si les mesures ne sont pas valides ou si
				 *         la sorte est inconnue.
				 */
				bool Build(NkGarmentKind k, const NkBodyMeasures &body, const NkHumanoidMap &map,
						   const NkSkeletonBind &skel, const NkGarmentParams &params,
						   const NkMannequin *mannequin = nullptr, const NkMeshInsideTester *bodyMesh = nullptr);
				// Chaque image, AVANT cloth.Step : les cibles des épingles depuis la pose courante.
				/**
				 * @brief Met à jour les cibles des épingles depuis la pose courante ; à appeler à chaque image, avant
				 *        cloth.Step.
				 * @param jointWorld Matrices monde des joints, pose courante.
				 * @param jointCount Nombre de matrices ; une épingle dont l'os est hors bornes est ignorée.
				 */
				void UpdatePins(const math::NkMat4f *jointWorld, uint32 jointCount);
				// Une fois, au repos : pose les épingles exactement (sans trajet).
				/**
				 * @brief Pose les épingles exactement sur leur cible (position et cible), sans trajet ; à appeler une
				 *        fois, au repos.
				 * @param jointWorld Matrices monde des joints.
				 * @param jointCount Nombre de matrices ; une épingle dont l'os est hors bornes est ignorée.
				 */
				void SnapPins(const math::NkMat4f *jointWorld, uint32 jointCount);

			private:
				// `tilt` : composante vers le HAUT de la direction d'ajustement (0 = radial pur ; 1 = à 45°,
				// pour un col qui doit passer AU-DESSUS des épaules sans que deux rangées convergent)
				uint32 Tube(const NkVec3f &top, const NkVec3f &axisDown, const NkVec3f &e1, const NkVec3f &e2,
							float32 rTop, float32 rBot, float32 length, const NkGarmentParams &p, uint32 &nAround,
							uint32 &nDown, float32 tilt = 0.f);
				// tube À TROUS : keep(i, j, position) dit si la case existe ; `indexOf` reçoit la carte
				template <class Keep>
				uint32 TubeMasked(const NkVec3f &top, const NkVec3f &axisDown, const NkVec3f &e1, const NkVec3f &e2,
								  float32 rTop, float32 rBot, float32 length, const NkGarmentParams &p, uint32 &nAround,
								  uint32 &nDown, Keep keep, NkVector<int32> &indexOf);
				// coud les particules d'une liste aux plus proches d'une autre (rest = distance courante)
				uint32 SewLists(const NkVector<uint32> &a, const NkVector<uint32> &b);
				// pousse chaque position le long de SA direction jusqu'à sortir des capsules retenues ;
				// au-delà de 15 cm de marche (la direction suit l'axe d'un os : mesuré, un anneau
				// d'épaules marchait jusqu'à la main), repli : projection vers la surface la plus proche
				void FitOutside(NkVec3f *pts, const NkVec3f *dirs, uint32 count) const;
				bool InsideAny(const NkVec3f &p, NkVec3f *outNearest = nullptr) const;
				const NkMeshInsideTester *mFitMesh = nullptr;
				// anneaux d'un tube : positions et directions radiales
				void RingRows(const NkVec3f &top, const NkVec3f &axisDown, const NkVec3f &e1, const NkVec3f &e2,
							  float32 rTop, float32 rBot, float32 length, float32 spacing, uint32 &nAround,
							  uint32 &nDown, NkVector<NkVec3f> &rows, NkVector<NkVec3f> &dirs,
							  float32 tilt = 0.f) const;
				// retient les capsules d'un membre (joint = racine du membre ou un de ses descendants),
				// ou toutes (root < 0), MOINS deux sous-arbres (le tronc ne s'ajuste pas contre les bras :
				// mesuré, la marche radiale d'un anneau d'épaules suivait l'axe du bras jusqu'à la main)
				void FitAgainst(int32 rootJoint, const NkSkeletonBind &skel, int32 excludeA = -1, int32 excludeB = -1);
				NkVector<collision::NkShape> mFitShapes; // capsules de repos (même ordre que le mannequin)
				NkVector<int32> mFitJoint;				 // joint d'arrivée de chaque capsule
				NkVector<uint8> mFitOn;					 // 1 = retenue pour l'ajustement en cours
				float32 mFitMargin = 0.f;
				void PinRow(uint32 first, uint32 count, int32 bone, const NkSkeletonBind &skel);
				uint32 Sew(uint32 firstA, uint32 countA, uint32 firstB, uint32 countB);
		};

		// Chapeau rigide : un cylindre attaché à la tête.
		/**
		 * @brief Chapeau rigide, sans simulation : un cylindre attaché à l'os de la tête.
		 * @ingroup PhysicsModule
		 */
		struct NkHat {
				int32 bone = -1; ///< Os qui porte le chapeau (-1 : aucun).
				math::NkMat4f local = math::NkMat4f::Identity(); ///< repère du chapeau dans celui de la tête (repos)
				float32 radius = 0.f, height = 0.f; ///< Rayon et hauteur.
				/**
				 * @brief Place le chapeau : os de la tête (ou du cou à défaut), rayon de la tête plus 2 cm, hauteur 12
				 *        cm, posé sur le sommet du crâne.
				 * @param body Mesures du corps ; elles doivent être valides.
				 * @param map Carte humanoïde (tête ou cou).
				 * @param skel Squelette au repos.
				 * @return false si les mesures ne sont pas valides ou si aucun os de tête ou de cou n'est trouvé ; true
				 *         sinon.
				 */
				bool Build(const NkBodyMeasures &body, const NkHumanoidMap &map, const NkSkeletonBind &skel);
				/**
				 * @brief Matrice monde du chapeau dans la pose courante.
				 * @param jointWorld Matrices monde des joints, pose courante.
				 * @param jointCount Nombre de matrices.
				 * @return La matrice monde du chapeau ; l'identité si son os est hors bornes.
				 */
				math::NkMat4f World(const math::NkMat4f *jointWorld, uint32 jointCount) const;
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKGARMENT_H__
