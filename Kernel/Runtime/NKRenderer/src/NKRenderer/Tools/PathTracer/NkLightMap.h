/**
 * @file NkLightMap.h
 * @brief La carte de lumière cuite par le traceur : l'éclairement direct de chaque surface, rangé en texels.
 * @details Les sondes d'irradiance (NkIrradianceProbes.h) ne portent que la lumiere qui REVIENT des surfaces : un rayon ne
 *          touche jamais une source ponctuelle. Dans un interieur a centaines de petites lampes (gorges, rubans, lustre,
 *          spots), la lumiere DIRECTE manquait donc au temps reel, qui ne sait poser que 32 lumieres.
 *          Ici, chaque surface recoit un rectangle de texels ; chaque texel garde l'eclairement E de son point :
 *            - le DIRECT de toutes les sources, avec leurs ombres (NkTcEclairementDirect, au processeur) ;
 *            - l'INDIRECT (le ciel, les rebonds) : des rayons du traceur dans l'hemisphere, en cosinus (sur la carte graphique
 *              si elle est donnee), lisse entre points voisins de meme normale ; le direct, lui, n'est jamais lisse.
 *          Le soleil direct reste celui du temps reel.
 *          LE RANGEMENT : des TRANCHES AJOUTEES au volume des sondes (memes W et H, la profondeur grandit) : aucune liaison de
 *          plus. uv2 du sommet, en TEXELS : x = colonne + 0,5 ; y = (2 ny + tranche) x H + ligne + 0,5. Un sommet sans carte
 *          garde uv2 = 0 : il lit les sondes, comme avant. Les coins d'un triangle tombent au CENTRE de texels : le filtrage
 *          ne sort jamais de son rectangle (aucune marge).
 *          Le nuanceur qui la lit : Resources/NKRenderer/Shaders/Include/NkSondes.glsli (NkCarteLumiereLire).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKLIGHTMAP_H__
#define __NKENTSEU_NKRENDERER_NKLIGHTMAP_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Tools/PathTracer/NkIrradianceProbes.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Un maillage du monde (sommets NON partages entre triangles) ; `uv2` y est ecrit par NkClPlace.
		struct NkClMesh {
				NkVertex3D *vertices = nullptr; ///< Les sommets.
				usize vertexCount = 0; ///< Leur nombre.
				const uint32 *indices = nullptr; ///< Les indices.
				usize nIndices = 0; ///< Leur nombre.
				bool excluded = false; ///< garde les sondes (feuillage, verre, matiere emissive)
		};

		/// @brief Les réglages de la cuisson d'une carte de lumière.
		struct NkClSettings {
				float32 texel = 0.04f;	///< metres par texel vises (le plus petit, avec `parMetre`)
				int32 rays = 128;		///< rayons de l'indirect par point
				int32 tranchesMax = 96; ///< au-dela, le texel est elargi
				float32 threshold =
					0.002f; ///< une source sous cette part de l'eclairement n'a pas son propre rayon d'ombre
				/// @brief LE TEXEL SUIT LA DISTANCE : `parMetre` x la distance de la surface a l'oeil le plus proche de
				///        `yeux`
				/// (trois flottants par oeil : les vues, les etapes d'une visite), entre `texel` et `texelMax`. 0 : un
				/// seul texel.
				float32 parMetre = 0.f;
				float32 texelMax = 0.16f; ///< Taille maximale d'un texel.
				NkVector<float32> yeux; ///< Positions des yeux qui guident la résolution.
				/// @brief le lissage de l'indirect, en texels (0 : aucun) : borne a `lisseParDistance` x la distance
				///        moyenne
				/// des surfaces vues (l'eclairement change plus vite pres d'un angle)
				float32 lisse = 5.f;
				float32 lisseParDistance = 0.3f; ///< Lissage selon la distance.
				/// @brief LES PICS DE L'INDIRECT : pres d'un ruban de petites lampes, un rayon sur quelques centaines
				///        tombe a
				/// deux centimetres de l'une d'elles et pese cent fois les autres ; le lissage en fait des PATES (au
				/// sol sous un comptoir, au plafond). `pic` : un rayon est borne a `pic` fois la moyenne des AUTRES
				/// rayons de son tour (le plus fort mis a part). 0 : pas de borne. `lampes` : les candidates du tirage
				/// des lampes aux impacts (0 : celles du traceur, 8).
				float32 pic = 0.f;
				int32 lampes = 0; ///< Lampes prises en compte.
				/// @brief LES FUITES. `murs` : deux points que la geometrie separe ne se lissent pas l'un l'autre, et
				///        la ou un
				/// mur pose sur un sol coupe un rectangle, le texel partage prend le cote SOMBRE (une fuite est claire,
				/// jamais sombre). Il en faut un des que `lisse` depasse l'epaisseur d'un mur. Faux : la cuisson
				/// d'avant, et sa cle.
				bool murs = false;
				/// @brief (21/12/2026) LES FESTONS DES JOINTS. Pres d'une arete (mur et plafond, mur et mur), la
				///        distance
				/// des surfaces vues tombe et le lissage avec elle, a un texel et demi : le bruit du tirage restait sur
				/// les deux lignes de texels du bord (3,3 % contre 0,05 % ailleurs, mesure sur la piece d'essai) et
				/// dessinait des bosses. Vrai : un point pres d'une arete se lisse LE LONG d'elle, sur toute la portee
				/// de `lisse` (en travers, comme avant), entre points a la meme distance de la meme arete ; et ces
				/// points ont jusqu'a quatre fois plus de rayons. Faux (le defaut) : la cuisson d'avant, au bit, et sa
				/// cle.
				bool aretes = false;
				/// @brief (09/12/2026) LE DIAGNOSTIC DE LA CUISSON EN DES POINTS, sans effet sur la carte ni sur la cle
				///        :
				/// `diag` = nDiag x 6 flottants (un point du monde, sa normale). Pour les points de la carte a moins de
				/// `radiusDiagnostic` metres de chacun (normale a moins de 45 degres), NkClBake dit au journal
				/// l'eclairement a chaque etape (direct, indirect brut, apres le lissage, texels ecrits ; la part des
				/// points enfermes), puis relance les rayons de l'indirect de ces points (memes graines, meme traceur)
				/// et range chacun : ciel libre, ciel a travers une vitre, surface vue de face, arriere d'une surface.
				/// Fermeture : la somme relancee doit rendre l'indirect brut de la cuisson. `diagMutation`
				/// (contre-epreuve) : les graines decalees d'un cran, la fermeture doit echouer.
				const float32 *diag = nullptr;
				int32 nDiag = 0; ///< Nombre de points de diagnostic.
				float32 radiusDiagnostic = 0.06f; ///< Rayon du diagnostic.
				bool diagMutation = false; ///< Vrai pour la contre-épreuve du diagnostic.
		};

		/// @brief La borne d'un tour de `n` rayons (`rad` : 3 flottants chacun) : `facteur` x la moyenne de leurs
		///        luminances,
		/// la plus forte mise a part. Partagee avec les sondes de reflet.
		float32 NkClClampPeaks(const float32 *rad, int32 n, float32 factor);

		/// @brief Un rectangle de l'atlas.
		struct NkClRect {
				/// @brief Position, tranche et taille du rectangle dans l'atlas.
				int32 x = 0, y = 0, slice = 0, nu = 0, nv = 0;
				usize first = 0; ///< la place de son premier texel dans NkClAtlas::point
		};

		/// @brief L'atlas d'une carte de lumière.
		struct NkClAtlas {
				int32 W = 0, H = 0, tranches = 0, base = 0; ///< `base` : 2 ny, la premiere tranche de la carte
				float32 texel = 0.f;						///< le texel retenu
				NkVector<NkClRect> rects; ///< Les rectangles.
				NkVector<int32> point; ///< par texel des rectangles : l'index de son point
				NkVector<float32> pos, nor; ///< Positions et normales des texels.
				NkVector<float32> tx; ///< par point : le texel de sa surface (m)

				/// @brief Dit si l'atlas est prêt.
				/// @return Vrai si oui.
				bool Ready() const {
					return tranches > 0 && point.Size() > 0u;
				}
		};

		/// @brief Les mesures d'une cuisson.
		struct NkClStats {
				/// @brief Temps du direct, de l'indirect et de la finition, en millisecondes.
				float64 msDirect = 0.0, msIndirect = 0.0, msEnd = 0.0;
				uint64 directRays = 0, indirectRays = 0; ///< Rayons directs et indirects.
				usize points = 0, texels = 0, caches = 0; ///< caches : points enfermes, repris de leurs voisins
				float64 partPics = 0.0; ///< la part de l'indirect que la borne des pics a retiree (NkClSettings::pic)
		};

		/// @brief Coupe les faces dont un cote depasse `cote` metres (un rectangle ne depasse pas une tranche : sans
		///        cela, le
		/// texel d'un grand plafond grossit). Sommets NON partages, en entree comme en sortie ; un maillage a sommets
		/// partages reste tel quel. Rend le nombre de triangles ajoutes.
		usize NkClDiviser(NkVector<NkVertex3D> &vertices, NkVector<uint32> &indices, float32 side);

		/// @brief Range les surfaces dans l'atlas et ecrit uv2. `g` : la grille que les sondes auront (W, H et la base
		///        en
		/// viennent).
		bool NkClPlace(const NkSdGrid &g, NkClMesh *m, usize n, const NkClSettings &r, NkClAtlas &a);

		/// @brief Cuit la carte sur la scene PREPAREE du traceur et l'AJOUTE au volume des sondes deja cuit (`v.D`
		///        grandit).
		/// `batchRays` : le traceur de la carte graphique (NkTcSondesGPU) ; nul ou refuse : le processeur.
		bool NkClBake(const NkClAtlas &a, const NkClSettings &r, const NkSdSettings &sondes,
					  bool (*batchRays)(const float32 *, int32, const float32 *, int32, const uint64 *, float32,
										const NkTcSettings &, float32 *, float32 *, uint8 *, uint64 *),
					  NkSdVolume &v, NkClStats *st, threading::NkThreadPool *group = nullptr);

		/// @brief LE BANC DU DIRECT, sur `n` points de l'atlas : par orientation (0 plafonds, 1 sols, 2 murs), la somme
		///        de la
		/// luminance de reference (`tirages` points par source), de la cuisson, et de la cuisson mutee (`coin` de
		/// NkTcEclairementDirect : la contre-epreuve). Critere : cuit / reference dans [0,97 ; 1,03] partout, la
		/// mutation dehors. Rend faux sans scene preparee.
		struct NkClBench {
				/// @brief Moyennes de référence, cuites et muettes.
				float64 reference[3] = {0.0, 0.0, 0.0}, baked[3] = {0.0, 0.0, 0.0}, mute[3] = {0.0, 0.0, 0.0};
				usize points[3] = {0, 0, 0}; ///< Nombre de points comparés.
		};

		/// @brief Compare l'éclairement direct cuit à une référence.
		/// @param a L'atlas.
		/// @param r Réglages.
		/// @param n Nombre de points.
		/// @param tirages Nombre de tirages.
		/// @param b Reçoit la mesure.
		/// @param group Groupe de fils.
		/// @return Faux si la comparaison est impossible.
		bool NkClDirectBench(const NkClAtlas &a, const NkClSettings &r, usize n, int32 tirages, NkClBench &b,
							threading::NkThreadPool *group = nullptr);

		/// @brief LE FICHIER DE LA CARTE (une cuisson de plusieurs minutes ne se refait pas a chaque lancement). La cle
		///        porte
		/// tout ce que la cuisson lit : les points, les reglages, la geometrie, les matieres, les sources, le soleil,
		/// le ciel (le contenu des images des cartes n'y est pas : seulement leur chemin).
		uint64 NkClKey(const NkClAtlas &a, const NkClSettings &r, const NkSdSettings &sondes, const NkScArchviz &s);
		/// @brief Écrit une carte de lumière sur disque.
		/// @param path Chemin.
		/// @param key Clé de la scène.
		/// @param a L'atlas.
		/// @param v Volume des sondes.
		/// @return Faux en cas d'échec.
		bool NkClWrite(const char *path, uint64 key, const NkClAtlas &a, const NkSdVolume &v);
		/// @brief Ajoute la carte du fichier au volume des sondes (comme NkClBake) ; faux si absente, d'une autre cle
		///        ou
		/// tronquee.
		bool NkClReadBack(const char *path, uint64 key, const NkClAtlas &a, NkSdVolume &v);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKLIGHTMAP_H__
