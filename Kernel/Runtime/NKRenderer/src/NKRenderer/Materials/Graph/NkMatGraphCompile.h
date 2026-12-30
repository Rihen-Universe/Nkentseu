/**
 * @file NkMatGraphCompile.h
 * @brief Le compilateur des graphes de matériau : un graphe devient du NkSL, qui sert ensuite OpenGL, Vulkan,
 *        DX11 et DX12.
 * @details POURQUOI IL EMET DU NkSL ET PAS DU GLSL
 *            `Kernel/Runtime/NKSL` porte Frontend, Compiler, CodeGen, Reflection,
 *            ShaderConvert et VM, et tourne sur cinq backends sur six. Un graphe qui emet
 *            du NkSL herite donc GRATUITEMENT d'OpenGL, Vulkan, DX11 et DX12. Emettre du
 *            GLSL a la main creerait un second generateur de shaders a maintenir en
 *            parallele, et il divergerait. **Le graphe est un frontend de plus pour NkSL.**
 *
 *          ⚠️ CE QU'UN RASTERISEUR PEUT ET NE PEUT PAS FAIRE : la question de Rodolf
 *            « mixer les shader BSDF » n'a pas le meme sens selon le moteur :
 *              Cycles (tracage de chemins) melange des CLOSURES : il tire une lobe au
 *                hasard par rayon, ponderee par le facteur ;
 *              EEVEE (rasteriseur)        APPROXIME : il melange les parametres avant
 *                ombrage, ou les resultats apres.
 *            NKRenderer est un rasteriseur. `Mix Shader` melange donc ici les PARAMETRES,
 *            composante par composante. Ce n'est pas un renoncement : c'est ce que font
 *            EEVEE, Unreal et Unity. La FORME du graphe est celle de Blender ; seule son
 *            execution differe, et l'execution n'est pas l'affaire du graphe.
 *
 *          ⚠️ TROIS CONTRAINTES DU DIALECTE NkSL, relevees dans `layeredv1.frag.nksl` et
 *            qui cadrent tout ce fichier. Aucune n'est devinable :
 *              1. PAS de variable locale de type struct utilisateur. Un « shader » ne peut
 *                 donc pas etre une struct : il est emis en QUATRE LOCALES SCALAIRES ou
 *                 vectorielles (albedo, metallic, roughness, emission). C'est exactement
 *                 le motif de l'accumulateur de LayeredV1.
 *              2. PAS de retour de struct depuis un helper.
 *              3. JAMAIS de varying referencee dans un helper : elle se passe en
 *                 parametre, sinon le generateur HLSL sort un `input.xxx` hors de l'entree
 *                 et DX refuse le shader (X3004). Ce compilateur n'emet aucun helper : il
 *                 met tout dans l'entree, ce qui rend la contrainte 3 sans objet.
 *
 *          EN-TETE PUR, sans cible de build : comme NkNodeGraph et NkMatGraphTypes.h. Le
 *            banc l'exerce sans lier NKRenderer.
 *
 *          ZERO-STL : NkString / NkVector, aucun `std::`.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKRenderer/Materials/Graph/NkMatGraphTypes.h"
// ⚠️ LE PLAFOND DE TEXTURES ET LES SLOTS VIENNENT D'ICI, ET DE NULLE PART
// AILLEURS. Un compilateur qui autoriserait 8 slots quand le layout en
// declare 6 ecrirait sur deux bindings inexistants : sans erreur, sans
// journal, sans difference d'image. C'est la panne mesuree le 22/08.
#include "NKRenderer/Materials/NkMaterialBindings.h"

#include <math.h>  // powf : la seule fonction transcendante de l evaluateur processeur
#include <stdio.h> // snprintf : formatage des litteraux, pas de flux

namespace nkentseu {
	namespace renderer {
		namespace matgraph {

			/// @brief Un parametre expose, tel que le MOTEUR doit le voir.
			///
			/// ⚠️ IL PORTE SON DECALAGE, PAS SON RANG. En `std140` un `vec3`
			/// s'aligne sur 16 octets et en occupe 12 : trois reels a la suite
			/// n'occupent PAS trois emplacements contigus. Un moteur qui deduirait
			/// les positions de l'ordre de declaration ecrirait a cote des le
			/// premier `vec3` : sans erreur, avec une valeur credible.
			struct NkMatParamExpose {
					NkString name; ///< le nom PUBLIC, celui qu'emploie le code du jeu
					NkTypeId type = NK_TYPE_INVALID; ///< Type du paramètre exposé.
					uint32 offset = 0; ///< en octets, depuis le debut du bloc
					/// @brief ⚠️ REMPLISSAGE A EMETTRE AVANT CE MEMBRE, en nombre de reels.
					///
					/// Il est RANGE ici et non recalcule a l emission. Deux calculs d une
					/// meme disposition finissent toujours par diverger, et celle-ci est
					/// precisement celle dont le desaccord ne se voit pas : le shader lirait
					/// a un endroit, le moteur ecrirait a un autre, et le pixel resterait
					/// parfaitement plausible.
					uint32 fillBefore = 0;
					uint32 size = 0; ///< en octets
					/// @brief ⚠️ LE DEFAUT EST CELUI DE LA PRISE, recopie ici pour que le
					/// moteur n'ait pas a retraverser le graphe. Il n'existe PAS de
					/// seconde valeur : deux sources pour une meme chose divergent,
					/// et c'est alors l'editeur qui montre l'une pendant que le
					/// moteur envoie l'autre.
					NkGraphValue fallback;
					bool bornes = false; ///< Vrai si le paramètre porte des bornes.
					/// @brief Bornes basse et haute du paramètre, lues seulement si bornes est vrai.
					float32 minBound = 0.f, maxBound = 0.f;
					/// @brief D'ou il vient, pour qu'un message d'erreur puisse le designer.
					NkNodeId node = NK_NODE_INVALID;
					NkString socket; ///< Nom de la prise qui porte le paramètre.
			};

			// ── (a) UNE SORTIE NOMMEE, PAR MATERIAU, COTE PROCESSEUR ─────────
			//
			/// @brief Ce que le code de jeu recupere : un nom, un nombre de composantes,
			/// une valeur. Rien d'autre : pas de handle, pas de pointeur dans le
			/// graphe, parce que le graphe peut etre recompile et cette valeur doit
			/// survivre.
			struct NkMatMaterialOutput {
					NkString name;		   ///< le nom PUBLIC, celui qu'emploie le code de jeu
					NkString etage;		   ///< le MOT choisi par l'auteur, recopie tel quel
					uint32 components = 0; ///< 1 (un reel) ou 3 (une couleur)
					float32 value[3] = {0.f, 0.f, 0.f}; ///< Valeur de la sortie, sur trois composantes.

					/// @brief ⚠️ LA VALEUR CI-DESSUS N'EXISTE QUE POUR L'ETAGE (a).
					///
					/// Une sortie « par_pixel_cible » n'a AUCUNE valeur cote
					/// processeur : la sienne est calculee dans le shader, pixel
					/// par pixel, et se lit dans la seconde cible de rendu. Le
					/// tableau reste alors a zero -- et ce zero est exactement le
					/// mensonge qu'on refuse partout ailleurs : il se lit comme
					/// « la valeur vaut zero » alors qu'il veut dire « il n'y a pas
					/// de valeur ici ».
					///
					/// C'est le MEME piege que le canal alpha de la seconde cible,
					/// un etage plus haut, et il se repare de la meme facon : par
					/// un drapeau qui dit si la valeur veut dire quelque chose.
					/// `etage` permettrait de le deduire ; ce drapeau evite d'avoir
					/// a le savoir, et un lecteur qui l'ignore ne peut pas se
					/// tromper en silence -- il lira `false` et devra s'en occuper.
					bool knownValue = false;

					/// @brief ⚠️ CE DONT LA VALEUR DEPEND, ET POURQUOI CE CHAMP EXISTE.
					///
					/// L'etage (a) est « evalue une fois a la compilation OU AU
					/// CHANGEMENT DE PARAMETRE ». Sans cette liste, la seconde
					/// moitie de la phrase est inapplicable : le moteur ne saurait
					/// pas QUAND reevaluer, et devrait soit tout recalculer a
					/// chaque image : ce qui detruit l'argument « cout quasi nul »
					/// soit ne jamais recalculer, et la sortie se figerait sur la
					/// valeur du jour de la compilation pendant que le parametre
					/// bouge sous elle. Le second defaut est silencieux : la valeur
					/// reste PLAUSIBLE, simplement perimee.
					///
					/// Vide = constante pour toujours, aucune reevaluation.
					NkVector<NkString> dependDe;

					NkNodeId node = NK_NODE_INVALID; ///< pour qu'un message puisse la designer
			};

			/// @brief Résultat de la compilation d'un graphe de matériau.
			struct NkMatCompileResult {
					bool ok = false; ///< Vrai si la compilation a réussi.
					NkString source; ///< le NkSL emis
					NkString error;	 ///< renseigne SEULEMENT si ok == false

					// ── L'API PUBLIQUE ───────────────────────────────────────
					/// @brief La disposition du bloc uniforme, decrite ICI et NULLE PART
					/// AILLEURS. A deux endroits, le moteur ecrirait a un decalage
					/// et le shader lirait a un autre : ni erreur, ni journal, et
					/// une valeur credible.
					NkVector<NkMatParamExpose> params;
					uint32 sizeParams = 0; ///< taille totale du bloc, en octets

					/// @brief ⚠️ JETON DE COMPILATION. Recompiler un graphe EDITE peut
					/// reordonner le bloc ; du code de jeu ayant retenu un decalage
					/// ecrirait alors dans le mauvais parametre : sans erreur, avec
					/// une valeur credible. **L'API du moteur est par NOM**, et tout
					/// cache de decalage doit porter ce jeton et se jeter quand il
					/// change.
					uint64 token = 0;

					/// @brief Les sorties nommees d'etage (a). Vide quand le graphe n'en
					/// declare aucune : le cas de tous les graphes existants.
					NkVector<NkMatMaterialOutput> outputs;

					/// @brief Cherche un paramètre exposé par son nom.
					/// @param name Nom du paramètre.
					/// @return Le paramètre, ou nul s'il n'existe pas.
					const NkMatParamExpose *FindParam(const char *name) const;
					/// @brief Cherche une sortie du matériau par son nom.
					/// @param name Nom de la sortie.
					/// @return La sortie, ou nul si elle n'existe pas.
					const NkMatMaterialOutput *FindOutput(const char *name) const;
			};

			// ⚠️ L'API DU MOTEUR EST PAR NOM. Un decalage retenu par du code de jeu
			// devient faux des que le graphe est reedite et recompile ; le nom, lui,
			// ne ment pas. Tout cache de decalage doit porter le `jeton` et se
			// jeter quand il change.
			inline const NkMatParamExpose *NkMatCompileResult::FindParam(const char *name) const {
				if (!name)
					return nullptr;
				for (uint32 i = 0; i < (uint32)params.Size(); ++i) {
					const char *a = params[i].name.CStr();
					const char *b = name;
					while (*a && *a == *b) {
						++a;
						++b;
					}
					if (!*a && !*b)
						return &params[i];
				}
				return nullptr;
			}

			// Meme discipline que pour les parametres : PAR NOM. Un rang dans le
			// tableau se decale des qu'on ajoute une sortie au graphe.
			inline const NkMatMaterialOutput *NkMatCompileResult::FindOutput(const char *name) const {
				if (!name)
					return nullptr;
				for (uint32 i = 0; i < (uint32)outputs.Size(); ++i) {
					const char *a = outputs[i].name.CStr();
					const char *b = name;
					while (*a && *a == *b) {
						++a;
						++b;
					}
					if (!*a && !*b)
						return &outputs[i];
				}
				return nullptr;
			}

		} // namespace matgraph
	} // namespace renderer
} // namespace nkentseu

// La suite de cet en-tête, dans l'ordre de ses dépendances.
#include "NKRenderer/Materials/Graph/NkMatGraphCompileHelpers.h"
#include "NKRenderer/Materials/Graph/NkMatGraphCompileToNkSL.h"
