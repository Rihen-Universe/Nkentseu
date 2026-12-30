/**
 * @file NkShaderLibrary.h
 * @brief Le cache des shaders compilés, avec rechargement à chaud pendant le développement.
 * @details NKRenderer v4.0  (Shader/)
 *          Cache de shaders compilés, hot-reload en développement.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSHADERLIBRARY_H__
#define __NKENTSEU_NKRENDERER_NKSHADERLIBRARY_H__
#include "NkShaderBackend.h"
#include "NKRHI/Core/NkIDevice.h"
#include "NKContainers/Associative/NkHashMap.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Un programme de shaders compilé.
		struct NkShaderProgram {
				// ATTENTION : `NkShaderHandle` ici est resolu selon l'ordre d'include
				// dans le .cpp consommateur (peut etre soit le RHI, soit le renderer-side
				// wrapper). Pour eviter ce piege, on force explicitement les types
				// qualifies (::nkentseu::NkShaderHandle = RHI) :
				::nkentseu::NkShaderHandle handle;	  ///< Renderer-side ID (cache lookup, hot-reload key)
				::nkentseu::NkShaderHandle rhiHandle; ///< RHI shader handle (a passer aux pipelines)
				NkString name; ///< Nom.
				NkString vertPath, fragPath, geomPath, compPath; ///< Chemins des sources.
				NkVector<uint8> vertBytecode, fragBytecode, geomBytecode; ///< Codes compilés.
				uint64 vertMtime = 0, fragMtime = 0, geomMtime = 0; ///< Dates des sources.
				bool valid = false; ///< Vrai si le programme est utilisable.
		};

		/// @brief La bibliothèque des shaders : chargement, rechargement à chaud et libération.
		class NkShaderLibrary {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkShaderLibrary() = default;
				/// @brief Libère les shaders.
				~NkShaderLibrary();

				/// @brief Initialise la bibliothèque.
				/// @param device Périphérique.
				/// @param api Interface graphique.
				/// @param useNkSL Vrai pour compiler en NkSL.
				/// @return Faux en cas d'échec.
				bool Init(NkIDevice *device, NkGraphicsApi api, bool useNkSL = false);
				/// @brief Libère les ressources.
				void Shutdown();

				// NB : tous les handles renvoyes/recus sont les handles RHI
				// (::nkentseu::NkShaderHandle). On les passe directement a
				// NkGraphicsPipelineDesc::shader.

				// ── Chargement depuis fichier ────────────────────────────────────────
				/// @brief Charge un programme de sommets et de fragments.
				/// @param vertPath Sommets.
				/// @param fragPath Fragments.
				/// @param name Nom.
				/// @return La poignée.
				::nkentseu::NkShaderHandle LoadVF(const NkString &vertPath, const NkString &fragPath,
												  const NkString &name = "");
				/// @brief Charge un programme avec géométrie.
				/// @param vert Sommets.
				/// @param geom Géométrie.
				/// @param frag Fragments.
				/// @param name Nom.
				/// @return La poignée.
				::nkentseu::NkShaderHandle LoadVGF(const NkString &vert, const NkString &geom, const NkString &frag,
												   const NkString &name = "");
				/// @brief Charge un programme de calcul.
				/// @param compPath Chemin.
				/// @param name Nom.
				/// @return La poignée.
				::nkentseu::NkShaderHandle LoadCompute(const NkString &compPath, const NkString &name = "");

				// ── Chargement depuis source ─────────────────────────────────────────
				/// @brief backendOverride : si non-null, compile via ce backend au lieu de
				/// mBackend (utilisé pour le chemin NkSL par-shader, opt-in).
				::nkentseu::NkShaderHandle CompileVF(const NkString &vertSrc, const NkString &fragSrc,
													 const NkString &name = "",
													 NkShaderBackend *backendOverride = nullptr);

				// ── User-override / fallback ─────────────────────────────────────────
				/// @brief Cherche d'abord un fichier shader user-fourni dans
				///   Resources/NKRenderer/Shaders/<materialName>/<Backend>/<material>.<stage>.<ext>
				/// Si trouve, le compile depuis le disque (permet override sans recompilation).
				/// Sinon, fallback aux sources embarquees (raw string passees en parametre).
				/// L'extension/backend depend de l'api (GL -> .gl.glsl, VK -> .vk.glsl, etc).
				::nkentseu::NkShaderHandle LoadOrCompileVF(const NkString &materialName, const NkString &fallbackVS,
														   const NkString &fallbackFS);

				/// @brief (20/11/2026) UNE VARIANTE a la place d'un nuanceur : apres
				/// SetVariant("PBR", "PBRSsr"), LoadOrCompileVF("PBR") charge PBRSsr (la variante des reflets
				/// dans l'ecran) ; si la variante ne se compile pas, le nuanceur d'origine, comme avant. A poser
				/// AVANT le premier chargement (NkRender3D et le systeme de materiaux demandent « PBR » a l'Init).
				/// Sans appel : rien ne change. Un nom vide retire la variante.
				void SetVariant(const NkString &name, const NkString &variant);

				// ── Hot-reload (polling en développement) ────────────────────────────
				/// @brief Recharge les programmes dont la source a changé.
				void PollHotReload();

				/// @brief Dit si des rechargements sont en attente.
				/// @return Vrai si oui.
				bool HasPendingReloads() const {
					return mPendingReload;
				}

				// ── Accès ────────────────────────────────────────────────────────────
				/// @brief Cherche un programme par son nom.
				/// @param name Nom.
				/// @return La poignée.
				::nkentseu::NkShaderHandle Find(const NkString &name) const;
				/// @brief Le programme d'une poignée.
				/// @param h Poignée.
				/// @return Le programme, ou nul.
				const NkShaderProgram *Get(::nkentseu::NkShaderHandle h) const;

				/// @brief Retourne le handle RHI shader stocke par Recompile/CompileVF.
				/// C'est ce handle qu'on passe aux NkGraphicsPipelineDesc::shader.
				/// Si le program est invalide, renvoie un handle null.
				::nkentseu::NkShaderHandle GetRHIHandle(::nkentseu::NkShaderHandle h) const;

				// ── Santé des programmes : de quoi afficher « shaders 4/21 » ─────────
				/// @brief Demandé par l'agent Noge : dans Nogee, les échecs de création RHI
				/// ne se voient qu'en `fprintf(stderr)` (NkShaderLibrary.cpp, branche
				/// `if (!prog.valid)`). Un échec qu'on ne peut que lire dans un flot
				/// n'est pas un état ; ces deux compteurs en font un nombre, que le
				/// shell d'éditeur peut poser dans une pastille de barre d'état.
				///
				/// PÉRIMÈTRE : et il compte, parce qu'il décide si le rapport est
				/// honnête : on compte les programmes ENREGISTRÉS DANS CETTE
				/// bibliothèque, échecs INCLUS. `Alloc()` est appelé
				/// inconditionnellement, y compris quand `prog.valid == false` : un
				/// programme dont `CreateShader` a échoué reste donc dans `mPrograms`.
				/// C'est ce qui permet à `GetProgramCount()` de valoir 21 et non 4
				/// sans cette propriété, le couple rapporterait « 4/4 » et serait un
				/// voyant qui donne le feu vert à la panne qu'il doit signaler.
				///
				/// Ce que ces compteurs NE disent PAS : rien sur les shaders jamais
				/// demandés. Un shader qui n'a pas été chargé n'est ni valide ni en
				/// échec : il est absent des deux nombres.
				uint32 GetValidProgramCount() const;
				/// @brief Le nombre de programmes.
				/// @return Le compte.
				uint32 GetProgramCount() const;

				// ── Libération ───────────────────────────────────────────────────────
				/// @brief Libère un programme et remet la poignée à vide.
				/// @param h Poignée.
				void Release(::nkentseu::NkShaderHandle &h);
				/// @brief Libère tous les programmes.
				void ReleaseAll();

			private:
				NkIDevice *mDevice = nullptr;
				NkGraphicsApi mApi = NkGraphicsApi::NK_GraphicsApi_OpenGL;
				NkShaderBackend *mBackend = nullptr;
				// Backend NkSL secondaire (toujours créé) : utilisé par LoadOrCompileVF
				// pour les matériaux ayant un .nksl en VRAI dialecte (opt-in par-shader,
				// sans flipper le backend global). Les autres restent en .vk.glsl.
				NkShaderBackend *mNkSLBackend = nullptr;
				NkHashMap<uint64, NkShaderProgram> mPrograms;
				NkHashMap<NkString, ::nkentseu::NkShaderHandle> mByName;
				NkHashMap<NkString, NkString> mVariants; // SetVariant
				NkHashMap<NkString, uint64> mFileMtime;
				uint64 mNextId = 1;
				bool mPendingReload = false;

				::nkentseu::NkShaderHandle Alloc(NkShaderProgram &prog);
				bool Recompile(NkShaderProgram &prog);
				uint64 GetFileMtime(const NkString &path);
				NkString ReadFile(const NkString &path);
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSHADERLIBRARY_H__
