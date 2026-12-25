// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
/**
 * @file NkLumiereVive.h
 * @brief La lumière indirecte qui suit les lampes et le soleil : les sondes et la grille de voxels se
 *        remplissent de nouveau quand l'éclairage change.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// =============================================================================
// NkLumiereVive.h — (21/12/2026, rendu-tr-socle-23) LA LUMIÈRE INDIRECTE SUIT LES LAMPES ET LE SOLEIL
//
// Le défaut (Rodolf, 21/12 : « noge coter lumiere eteint n'est pas sombre ») : les sondes et la grille de voxels étaient
// remplies au chargement, et plus jamais. Une lampe éteinte ensuite, un soleil bougé : la pièce gardait sa lumière d'avant.
//
// Ici, à chaque image (NkRrLumiereVive::ParImage), les lumières et le ciel sont comparés à ceux de la dernière cuisson :
//   rien n'a changé   : rien n'est refait (une comparaison) ;
//   un changement     : un fil de basse priorité refait la grille et ses sondes, avec ses propres fils (la moitié des cœurs) ;
//                       les images continuent avec la lumière d'avant ;
//   la cuisson finie  : le résultat monte par tranches (quelques centaines de Ko par image), puis les sondes changent d'un
//                       coup (deux textures) ; si la lumière a encore bougé, une nouvelle cuisson part.
// Avec une LUMIÈRE PRÉCALCULÉE : elle ne vaut que pour les lumières de sa cuisson. Un changement lui fait céder la place aux
// sondes de la grille ; elle revient, sans calcul, dès que les lumières reprennent leur état d'origine.
//
// NK_LUMIERE_VIVE=0 : la cuisson figée au chargement (l'avant, la contre-épreuve).
// =============================================================================

#include "NKCore/NkAtomic.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKThreading/NkThread.h"
#include "NKThreading/NkThreadPool.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"
#include "NKRenderer/Tools/Realiste/NkLumiereAppliquee.h"
#include "NKRenderer/Tools/Realiste/NkSceneRealiste.h"
#include "NKRenderer/Tools/VoxelAO/NkVoxelSondes.h"

namespace nkentseu {
	namespace renderer {

		/// Tout ce que lit une cuisson, copié sur le fil de l'image ; la suite ne touche plus au rendu.
		struct NkRrSondesDemande {
				NkVector<NkLightDesc> grille; ///< les lumières de la scène et les luminaires : l'injection des cônes
				NkVector<NkLightDesc> sondes; ///< les mêmes, à l'intensité de la grille
				NkSdGrille place;
				NkVxReglages reglages;
				NkVxCiel ciel;
				bool cielImage = false; ///< le ciel de l'image, par direction ; sinon la constante
				NkSkyParams image;
				math::NkVec3f teinte = {1.f, 1.f, 1.f}; ///< la teinte x la force de l'IBL x l'intensité de la grille
		};
		/// Faux : pas de grille, ou NK_SONDES_GRILLE=0. Sur le fil de l'image.
		bool NkRrSondesDemander(NkRenderer *r, const NkRrGrille &g, const float32 *bmn, const float32 *bmx,
								const NkVector<NkLightDesc> &lumieres, NkRrSondesDemande &d);
		/// Sur n'importe quel fil : la table du ciel, puis les sondes.
		bool NkRrSondesCuire(const NkVoxelAOSystem &v, NkRrSondesDemande &d, NkSdVolume &volume, NkVxBilan &b);

		class NkRrLumiereVive {
			public:
				/// Les etapes d'un ParImage, sur le fil de l'image : chacune a son pire cout (l'instrument de la saccade).
				enum class Cout : uint8 {
					NK_Cout_Comparer = 0,
					NK_Cout_Joindre = 1,
					NK_Cout_Grille = 2,
					NK_Cout_Ouvrir = 3,
					NK_Cout_Sondes = 4,
					NK_Cout_Lier = 5,
					NK_Cout_Lancer = 6,
					NK_Cout_Nombre = 7
				};
				/// Les moments de la derniere cuisson, dans l'ordre : l'heure ou chacun COMMENCE. L'instrument de l'a-coup : le banc date
				/// chaque image lente contre eux (EtapeA).
				enum class Moment : uint8 {
					NK_Moment_Vu = 0,		   ///< le changement vu, l'attente entre deux cuissons
					NK_Moment_Lancer = 1,	   ///< la demande, sur le fil de l'image
					NK_Moment_Injection = 2, ///< la grille des cones, en fond
					NK_Moment_Ciel = 3,
					NK_Moment_Faces = 4,
					NK_Moment_Rebonds = 5,
					NK_Moment_Sondes = 6,
					NK_Moment_Finie = 7, ///< le calcul attend l'image suivante
					NK_Moment_Montee = 8,
					NK_Moment_Montree = 9,
					NK_Moment_Nombre = 10
				};
				struct Bilan {
						uint32 cuissons = 0;		///< lancées depuis Armer
						uint32 posees = 0;			///< montées jusqu'au bout
						uint32 retours = 0;			///< retours à la lumière précalculée
						float32 delaiS = 0.f;		///< du changement vu à l'image juste, la dernière fois
						float32 cuissonS = 0.f;		///< dont le calcul en fond
						float32 pireMs = 0.f;		///< le plus long ParImage depuis Armer (le coût sur le fil de l'image)
						uint32 imagesMontee = 0;	///< les images de la dernière montée
						float32 pireEtape[(usize)Cout::NK_Cout_Nombre] = {0.f}; ///< le pire de chaque étape, en ms (Cout)
						float64 moments[(usize)Moment::NK_Moment_Nombre] = {0.0}; ///< l'heure de chaque Moment, en ms (NkChrono)
				};

				NkRrLumiereVive() = default;
				~NkRrLumiereVive();
				NkRrLumiereVive(const NkRrLumiereVive &) = delete;
				NkRrLumiereVive &operator=(const NkRrLumiereVive &) = delete;

				/// Après le chargement : la grille est remplie (NkRrGrilleRemplir) avec `lumieres`. `precalcul` : la lumière
				/// précalculée montée au rendu (nul : aucune) ; elle reste à l'application et doit vivre jusqu'à Desarmer.
				/// `origine` : les lumières de SA CUISSON, luminaires à part ; si elles ne sont pas toutes dans `lumieres`
				/// (Vaut), l'application a lié les sondes de la grille (NkRrSondesDeGrille) et le suivi part de là.
				bool Armer(NkRenderer *r, const NkRrGrille &g, const float32 *bmn, const float32 *bmx, const NkVector<NkLightDesc> &lumieres,
						   NkRrPrecalculApplique *precalcul = nullptr, const NkVector<NkLightDesc> &origine = NkVector<NkLightDesc>());
				/// Une lumière précalculée vaut tant que TOUTES les lumières de sa cuisson sont là, inchangées. Une lampe que le
				/// jeu ajoute ne la retire pas : son rebond manque, la lumière cuite reste juste pour les siennes.
				static bool Vaut(const NkVector<NkLightDesc> &origine, const NkVector<NkLightDesc> &lumieres);
				/// Le luminaire `k` de la grille (NkRrGrille::luminaires) : 1 allumé comme à la cuisson, 0 éteint.
				void PoserLuminaire(usize k, float32 facteur);
				/// Attend la cuisson en cours et oublie la scène. À appeler AVANT de toucher à la grille ou de décharger la scène.
				void Desarmer();
				/// À chaque image, sur le fil de l'image, avant le rendu : `lumieres`, celles de l'image.
				void ParImage(const NkVector<NkLightDesc> &lumieres);
				/// (22/12/2026, rendu-tr-socle-30) APRÈS ParImage (la cuisson ne doit pas les voir deux fois) : chaque luminaire ALLUMÉ de la
				/// grille armée rejoint `lumieres` en vraie lumière qui porte son ombre (NkLumiereDeLuminaire) ; un éteint, rien. 32 lumières au
				/// plus (le tampon du rendu). Rend le nombre ajouté. NK_LUMINAIRES_DIRECTS=0 : aucun (l'avant, au bit : la contre-épreuve).
				uint32 AjouterLuminairesDirects(NkVector<NkLightDesc> &lumieres) const;

				/// LES DEUX REGLES D'UNE CUISSON, lisibles par un banc : les fils qu'elle prend sur `coeurs` (la moitie, et toujours
				/// deux de libres, ceux de l'image), et le moment ou elle part (`depuisS` : depuis la derniere lancee).
				static uint32 FilsDeCuisson(uint32 coeurs);
				static bool DoitLancer(bool juste, bool repos, float64 depuisS);

				bool Armee() const noexcept {
					return mArmee;
				}
				/// Vrai : la lumière montrée est celle des lumières de la dernière image.
				bool AJour() const noexcept {
					return mAJour;
				}
				const Bilan &GetBilan() const noexcept {
					return mBilan;
				}
				/// L'INSTRUMENT DE L'A-COUP, le meme dans tous les bancs, une fois la lumiere juste : `durees` (ms) et `fins` (l'heure, ms,
				/// NkChrono) des images depuis le changement ; chaque image a plus de 5 ms de `repos` est datee contre le Moment en cours.
				void DireACoups(const char *nom, const NkVector<float32> &durees, const NkVector<float64> &fins, float32 repos) const;

			private:
				enum class Etape : uint8 {
					NK_Etape_Repos = 0,
					NK_Etape_Cuisson = 1,
					NK_Etape_Montee = 2
				};
				/// L'état d'une lumière : ce qui change une cuisson.
				struct Etat {
						NkVector<NkLightDesc> lumieres;
						NkVector<NkLightDesc> luminaires;
						NkSkyParams ciel;
						math::NkVec3f teinte = {0.f, 0.f, 0.f};
						float32 force = 0.f;
						bool connu = false;
				};
				bool MemeFond(const Etat &e) const; ///< les luminaires et le ciel
				bool Memes(const Etat &e, const NkVector<NkLightDesc> &lumieres) const;
				void Relever(Etat &e, const NkVector<NkLightDesc> &lumieres) const;
				/// La lumiere montree est celle de `lumieres` : les sondes (ou la lumiere precalculee, `origine`) et la grille des cones.
				bool Juste(bool origine, const NkVector<NkLightDesc> &lumieres) const;
				void Lancer(const NkVector<NkLightDesc> &lumieres, bool seuleGrille);
				void Cuire(); ///< sur le fil de fond
				bool Monter();
				usize MomentA(float64 ms) const; ///< le Moment de la derniere cuisson a cette heure
				void Compter(Cout c, float64 &t); ///< l'étape finie : son temps depuis `t`, qui repart
				void Marquer(Moment m, float64 s) noexcept {
					mBilan.moments[(usize)m] = s * 1e3;
				}
				void Attendre();
				static void AttendreDepuisLaGrille(void *moi);

				NkRenderer *mRendu = nullptr;
				NkRrGrille mGrille;					///< ses luminaires portent leur facteur (PoserLuminaire)
				NkVector<NkLightDesc> mLuminaires;	///< ceux de la cuisson, intacts
				float32 mMn[3] = {0.f, 0.f, 0.f}, mMx[3] = {0.f, 0.f, 0.f};
				NkRrPrecalculApplique *mApplique = nullptr;
				bool mCielOrigine = false;			///< le ciel de l'origine est relevé (la première image à ses lumières)
				bool mArmee = false, mPrecalcul = false, mPrecalculMontre = false, mAJour = true, mJuste = false;
				bool mTard = false; ///< NK_LUMIERE_VIVE=tard : les textures a la premiere cuisson
				Etape mEtape = Etape::NK_Etape_Repos;
				Etat mMontree;	///< la lumière montrée par les sondes de la grille
				Etat mOrigine;	///< celle de la lumière précalculée
				Etat mRefusee;	///< une cuisson refusee : pas redemandee tant que rien ne change
				bool mSeuleGrille = false; ///< la cuisson en cours : la grille des cones seule (la lumiere precalculee est montree)
				uint32 mAnnonce = 0;
				Etat mEnCours;	///< celle de la cuisson en cours

				NkRrSondesDemande mDemande;
				NkSdVolume mVolume;
				NkVxBilan mBilanVx;
				bool mGrilleOk = false, mSondesOk = false;
				threading::NkThreadPool *mGroupe = nullptr;
				threading::NkThread mFil;
				NkAtomic<int32> mFini;

				NkRrSondesGPU mGpu[2]; ///< l'une montrée, l'autre remplie
				int32 mMontre = 0;
				uint32 mTrancheGrille = 0, mTrancheSondes = 0;
				float64 mVuA = 0.0;		///< l'heure du changement
				float64 mLanceeA = -1e9; ///< celle de la dernière cuisson : une au plus toutes les demi-secondes
				Bilan mBilan;
		};
	} // namespace renderer
} // namespace nkentseu
