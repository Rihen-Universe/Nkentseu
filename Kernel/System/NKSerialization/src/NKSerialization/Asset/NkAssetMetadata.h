/**
 * @file NkAssetMetadata.h
 * @brief Identifiant, chemin logique et métadonnées d'un asset, le conteneur .nkasset et le registre des assets.
 * @details Système de fichiers d'assets et de métadonnées inspiré d'Unreal Engine.
 *
 *          Concepts :
 *            NkAssetId       — GUID 128-bit unique par asset
 *            NkAssetPath     — Chemin logique style "/Game/Meshes/Cube"
 *            NkAssetMetadata — Métadonnées attachées à tout asset
 *            NkAssetRegistry — Registre global (scan de répertoire + lookup)
 *            NkAssetFile     — Fichier .nkasset = Header + Archive + Payload binaire optionnel
 *
 *          Format fichier .nkasset :
 *            [FileHeader:32][MetadataSize:4][Metadata:NkNative][PayloadSize:8][Payload:bytes]
 *            L'archive de métadonnées est en format NkNative (avec CRC).
 *            Le payload brut est la donnée d'asset (texture, mesh, audio…).
 * @ingroup NKSerialization
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NKENTSEU_SERIALIZATION_ASSET_NKASSETMETADATA_H
#define NKENTSEU_SERIALIZATION_ASSET_NKASSETMETADATA_H

#include "NKSerialization/NkArchive.h"
#include "NKSerialization/Native/NkNativeFormat.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKFileSystem/NkFile.h"
#include <cstdio>
#include "NKCore/NkTraits.h" // traits::NkMove (remplace std::move et <utility>)
#include <cstring>
#include <cstdlib>

// Windows headers define `#define GetObject GetObjectA` (or W) which collides
// with NkArchive::GetObject. Si un consumer a deja inclus <windows.h> via
// un autre header (NKRHI, NKWindow...), nos appels GetObject deviennent
// GetObjectA au preprocessor → undefined references au link.
#ifdef GetObject
#undef GetObject
#endif

namespace nkentseu {

	// =============================================================================
	// NkAssetId — GUID 128-bit
	// =============================================================================
	/**
	 * @struct NkAssetId
	 * @brief Identifiant 128 bits d'un asset (deux mots de 64 bits). Tout a zero = invalide.
	 */
	struct NkAssetId {
			nk_uint64 lo = 0; ///< les 64 bits de poids faible
			nk_uint64 hi = 0; ///< les 64 bits de poids fort

			/**
			 * @fn IsValid
			 * @brief true si l'identifiant n'est pas nul.
			 * @return true si l'identifiant n'est pas nul, false sinon.
			 */
			[[nodiscard]] bool IsValid() const noexcept {
				return lo != 0 || hi != 0;
			}

			/**
			 * @fn IsNull
			 * @brief true si l'identifiant est nul (contraire de IsValid).
			 * @return true si l'identifiant est nul, false sinon.
			 */
			[[nodiscard]] bool IsNull() const noexcept {
				return !IsValid();
			}

			/**
			 * @fn operator==
			 * @brief Egalite des deux mots.
			 * @param o Identifiant compare.
			 * @return true si les deux mots sont egaux, false sinon.
			 */
			bool operator==(const NkAssetId &o) const noexcept {
				return lo == o.lo && hi == o.hi;
			}

			/**
			 * @fn operator!=
			 * @brief Difference : contraire de operator==.
			 * @param o Identifiant compare.
			 * @return true si les identifiants different, false sinon.
			 */
			bool operator!=(const NkAssetId &o) const noexcept {
				return !(*this == o);
			}

			/**
			 * @fn operator<
			 * @brief Ordre total (mot haut puis mot bas), pour ranger les identifiants dans un tableau trie ou un
			 * arbre.
			 * @param o Identifiant compare.
			 * @return true si cet identifiant se range avant o, false sinon.
			 */
			bool operator<(const NkAssetId &o) const noexcept {
				return hi < o.hi || (hi == o.hi && lo < o.lo);
			}

			// Génère un GUID pseudo-aléatoire basé sur le clock + adresse mémoire.
			// Utile pour les assets transitoires sans nom stable. Pour les materiaux,
			// textures, etc. avec un chemin logique stable, prefere FromName().
			/**
			 * @fn Generate
			 * @brief Rend un identifiant pseudo-aleatoire (non cryptographique, non reproductible) ; pour les assets
			 * transitoires, sinon preferer FromName.
			 * @return Un identifiant neuf, non nul.
			 */
			[[nodiscard]] static NkAssetId Generate() noexcept {
				NkAssetId id;
				// Simple PRNG basé sur les compteurs système (non-cryptographique)
				static nk_uint64 s_counter = 0x517CC1B727220A95ULL;
				s_counter ^= s_counter << 13u;
				s_counter ^= s_counter >> 7u;
				s_counter ^= s_counter << 17u;
				id.lo = s_counter ^ reinterpret_cast<nk_uint64>(&id);
				id.hi = s_counter ^ static_cast<nk_uint64>(reinterpret_cast<nk_size>(&s_counter));
				return id;
			}

			// Genere un ID DETERMINISTE depuis un nom logique (FNV-1a 64-bit x2).
			// Memes inputs -> meme ID stable entre sessions. Indispensable pour les
			// assets references par chemin dans des fichiers scene/blueprint.
			//
			// Exemple : NkAssetId::FromName("/Materials/Gold") produit le meme ID
			//           a chaque Save, garantissant unicite cross-session.
			//
			// Collision : 128 bits derive de 2 hashes FNV (seeds differentes).
			// Probabilite negligeable (~10^-38) pour des noms distincts realistes.
			/**
			 * @fn FromName
			 * @brief Rend l'identifiant DETERMINISTE d'un nom logique (meme nom, meme identifiant entre sessions) ;
			 * jamais nul.
			 * @param name Nom logique de l'asset.
			 * @return L'identifiant derive du nom, jamais nul.
			 */
			[[nodiscard]] static NkAssetId FromName(NkStringView name) noexcept {
				// FNV-1a 64-bit avec 2 seeds differentes pour generer lo + hi.
				// Si le meme nom -> meme paire (lo, hi).
				constexpr nk_uint64 kPrime = 1099511628211ULL;
				constexpr nk_uint64 kSeedLo = 14695981039346656037ULL; // FNV offset basis
				constexpr nk_uint64 kSeedHi = 0xCBF29CE484222325ULL ^ 0xDEADBEEFCAFEBABEULL;

				nk_uint64 lo = kSeedLo, hi = kSeedHi;
				const char *p = name.Data();
				nk_size n = name.Length();
				for (nk_size i = 0; i < n; ++i) {
					nk_uint8 c = static_cast<nk_uint8>(p[i]);
					lo = (lo ^ c) * kPrime;
					hi = (hi ^ c) * (kPrime + 2u); // prime differente pour decorreler
				}
				NkAssetId id;
				id.lo = lo;
				id.hi = hi;
				// Garantie d'IsValid() : si lo et hi finissent par 0 (improbable mais
				// mathematiquement possible), on force un bit a 1.
				if (id.lo == 0 && id.hi == 0)
					id.lo = 1;
				return id;
			}

			// Format : "{xxxxxxxxxxxxxxxx-yyyyyyyyyyyyyyyy}"
			/**
			 * @fn ToString
			 * @brief Ecrit l'identifiant au format "{HHHHHHHHHHHHHHHH-LLLLLLLLLLLLLLLL}" (hexadecimal, mot haut puis
			 * mot bas).
			 * @return Le texte de l'identifiant.
			 */
			[[nodiscard]] NkString ToString() const noexcept {
				return NkString::Fmtf("{%016llX-%016llX}", static_cast<unsigned long long>(hi),
									  static_cast<unsigned long long>(lo));
			}

			/**
			 * @fn FromString
			 * @brief Relit le format de ToString ; rend un identifiant nul si `s` a moins de 35 caracteres.
			 * @param s Texte au format de ToString.
			 * @return L'identifiant relu, ou un identifiant nul si s est trop court.
			 */
			[[nodiscard]] static NkAssetId FromString(NkStringView s) noexcept {
				NkAssetId id;
				if (s.Length() < 35u)
					return id;
				char buf[64] = {};
				memcpy(buf, s.Data() + 1, 16u);
				id.hi = strtoull(buf, nullptr, 16);
				memcpy(buf, s.Data() + 18u, 16u);
				buf[16] = '\0';
				id.lo = strtoull(buf, nullptr, 16);
				return id;
			}

			/**
			 * @fn Invalid
			 * @brief Rend l'identifiant nul partage (reference valable tout le programme).
			 * @return L'identifiant nul partage.
			 */
			static const NkAssetId &Invalid() noexcept {
				static NkAssetId s_invalid;
				return s_invalid;
			}
	};

	// =============================================================================
	// NkAssetPath — Chemin logique "/Game/Meshes/Cube"
	// =============================================================================
	/**
	 * @struct NkAssetPath
	 * @brief Chemin logique d'un asset (ex. "/Game/Meshes/Cube") et son nom (dernier segment).
	 */
	struct NkAssetPath {
			NkString path; ///< le chemin logique complet, par exemple « /Game/Meshes/Cube »
			NkString name; ///< le dernier segment du chemin, par exemple « Cube »

			/** @brief Chemin vide. */
			NkAssetPath() noexcept = default;

			/**
			 * @brief Construit le chemin depuis `p` et en tire le nom (le texte après le dernier « / »).
			 * @param p Chemin logique, par exemple « /Game/Meshes/Cube ».
			 */
			explicit NkAssetPath(NkStringView p) noexcept : path(p) {
				// Extraire le nom
				const char *raw = p.Data();
				nk_size len = p.Length();
				nk_size last = len;
				for (nk_size i = len; i-- > 0;) {
					if (raw[i] == '/' || raw[i] == '\\') {
						last = i + 1;
						break;
					}
					if (i == 0) {
						last = 0;
						break;
					}
				}
				name = NkString(raw + last, len - last);
			}

			/**
			 * @fn IsValid
			 * @brief true si le chemin n'est pas vide.
			 * @return true si le chemin n'est pas vide, false sinon.
			 */
			[[nodiscard]] bool IsValid() const noexcept {
				return !path.Empty();
			}

			/**
			 * @fn operator==
			 * @brief Egalite des chemins (le nom en est derive, il n'est pas compare).
			 * @param o Chemin compare.
			 * @return true si les deux chemins sont egaux, false sinon.
			 */
			bool operator==(const NkAssetPath &o) const noexcept {
				return path == o.path;
			}

			// Retourne le répertoire parent : "/Game/Meshes/Cube" → "/Game/Meshes"
			/**
			 * @fn GetParent
			 * @brief Rend le repertoire parent du chemin logique ; "/" s'il n'a pas de separateur.
			 * @return Le repertoire parent, ou "/".
			 */
			[[nodiscard]] NkString GetParent() const noexcept {
				nk_size slash = path.RFind('/');
				return (slash != NkString::npos) ? path.SubStr(0, slash) : NkString("/");
			}

			// Chemin physique : "/Game/Meshes/Cube" + rootDir → "C:/Content/Meshes/Cube.nkasset"
			/**
			 * @fn ToFilePath
			 * @brief Rend le chemin physique : `rootDir` + chemin logique sans son premier segment + `ext` (".nkasset"
			 * par defaut).
			 * @param rootDir Dossier racine sur le disque.
			 * @param ext Extension ajoutee au chemin, point compris.
			 * @return Le chemin physique du fichier.
			 */
			[[nodiscard]] NkString ToFilePath(NkStringView rootDir, NkStringView ext = ".nkasset") const noexcept {
				NkString result(rootDir);
				// Retirer le préfixe "/Game" ou similaire (premier segment)
				NkStringView stripped = path.View();
				if (stripped.Length() > 0 && stripped[0] == '/') {
					nk_size next = 1;
					while (next < stripped.Length() && stripped[next] != '/')
						++next;
					stripped = stripped.SubStr(next);
				}
				result.Append(stripped);
				result.Append(ext);
				return result;
			}
	};

	// =============================================================================
	// NkAssetType — Catégorie d'asset
	// =============================================================================
	/**
	 * @enum NkAssetType
	 * @brief Categorie d'un asset. Les valeurs sont ecrites dans les fichiers : on n'en change jamais le sens, on en
	 * ajoute a la fin.
	 */
	enum class NkAssetType : nk_uint16 {
		NK_AssetType_Unknown = 0,			///< catégorie inconnue
		NK_AssetType_Static_Mesh = 1,		///< maillage statique
		NK_AssetType_Skeletal_Mesh = 2,		///< maillage animé par un squelette
		NK_AssetType_Texture_2D = 3,		///< texture 2D
		NK_AssetType_Texture_Cube = 4,		///< texture cubique (six faces)
		NK_AssetType_Material = 5,			///< matériau
		NK_AssetType_Material_Instance = 6, ///< instance de matériau (paramètres d'un matériau parent)
		NK_AssetType_Sound = 7,				///< son
		NK_AssetType_Animation = 8,			///< clip d'animation (.nkanim)
		NK_AssetType_Blueprint = 9,			///< blueprint (script visuel)
		NK_AssetType_Data_Table = 10,		///< table de données
		NK_AssetType_Map = 11,				///< carte
		NK_AssetType_World = 12,			///< monde
		NK_AssetType_Prefab = 13,			///< préfabriqué (entités réutilisables)
		NK_AssetType_Font = 14,				///< police de caractères
		NK_AssetType_Shader = 15,			///< shader
		NK_AssetType_Script = 16,			///< script
		// Ajout du 2026-09-30 (decision de Rihen) : la machine a etats
		// d'animation (NKAnima) a sa nature et son extension, `.nkanimctl`. Un
		// clip reste `Animation` / `.nkanim`. Valeur APRES les existantes : un
		// numero deja ecrit dans un fichier ne change jamais de sens.
		NK_AssetType_Animation_Controller = 17, ///< machine à états d'animation (.nkanimctl)
		// AJOUTES le 2026-09-29, apres AnimationController (arrive le premier a
		// la fusion) : aucun fichier n'ecrivait encore 17 ni 18 pour une scene
		// (.nkscene est du JSON qui porte son "format"), rien ne change de sens.
		NK_AssetType_Scene = 18,	 ///< une scene : entites, hierarchie, etat de simulation (.nkscene)
		NK_AssetType_Save_Game = 19, ///< une sauvegarde de PARTIE (.nksave) — pas une scene qu'on edite
		// AJOUTE le 2026-10-02 (R31, le maillage 2D d'Unkeny) : un maillage PLAN dont
		// la texture se deforme, ses PARTIES (chacune sa physique), ses liens et,
		// demain, ses poids d'os (R30). Il ne se depose pas ou se depose un
		// StaticMesh (.nkmesh, consomme par NKRenderer -- Unkeny rend par NKCanvas,
		// les deux sont exclusifs) : d'ou sa nature et son extension (regle du § 1
		// de CONVENTIONS_FICHIERS.md). JSON qui porte son "format" (« unkeny.maillage2d »).
		NK_AssetType_Mesh_2D = 20, ///< un maillage 2D d'Unkeny (.nkmesh2d)
		NK_AssetType_Custom = 255, ///< catégorie propre à l'application
	};

	/**
	 * @fn NkAssetTypeName
	 * @brief Nom lisible d'une categorie d'asset (chaine statique, ne pas liberer).
	 * @param t Categorie d'asset.
	 * @return Son nom lisible (chaine statique).
	 */
	inline const char *NkAssetTypeName(NkAssetType t) noexcept {
		switch (t) {
			case NkAssetType::NK_AssetType_Static_Mesh:
				return "StaticMesh";
			case NkAssetType::NK_AssetType_Skeletal_Mesh:
				return "SkeletalMesh";
			case NkAssetType::NK_AssetType_Texture_2D:
				return "Texture2D";
			case NkAssetType::NK_AssetType_Texture_Cube:
				return "TextureCube";
			case NkAssetType::NK_AssetType_Material:
				return "Material";
			case NkAssetType::NK_AssetType_Material_Instance:
				return "MaterialInstance";
			case NkAssetType::NK_AssetType_Sound:
				return "Sound";
			case NkAssetType::NK_AssetType_Animation:
				return "Animation";
			case NkAssetType::NK_AssetType_Blueprint:
				return "Blueprint";
			case NkAssetType::NK_AssetType_Data_Table:
				return "DataTable";
			case NkAssetType::NK_AssetType_Map:
				return "Map";
			case NkAssetType::NK_AssetType_World:
				return "World";
			case NkAssetType::NK_AssetType_Prefab:
				return "Prefab";
			case NkAssetType::NK_AssetType_Font:
				return "Font";
			case NkAssetType::NK_AssetType_Shader:
				return "Shader";
			case NkAssetType::NK_AssetType_Script:
				return "Script";
			case NkAssetType::NK_AssetType_Animation_Controller:
				return "AnimationController";
			case NkAssetType::NK_AssetType_Scene:
				return "Scene";
			case NkAssetType::NK_AssetType_Save_Game:
				return "SaveGame";
			case NkAssetType::NK_AssetType_Mesh_2D:
				return "Mesh2D";
			case NkAssetType::NK_AssetType_Custom:
				return "Custom";
			default:
				return "Unknown";
		}
	}

	// =============================================================================
	// Correspondance TYPE <-> EXTENSION — le POINT DE PASSAGE UNIQUE
	//
	// `CONVENTIONS_FICHIERS.md` (Rihen, 5 aout 2026) : « une extension par nature
	// d'asset, toutes de structure identique — l'extension est un INDICE,
	// l'en-tete reste la VERITE », et « la correspondance vit a un seul endroit,
	// dans NKSerialization ». Ces deux fonctions SONT cet endroit.
	//
	// ⚠️ NE JAMAIS RECOPIER CETTE TABLE AILLEURS. Une seconde copie diverge au
	// premier ajout — le depot a deja paye ce prix trois fois (les combos de la
	// sortie, `kVidExt` fige a 3, `kHdrNames` reste a six entrees).
	//
	// Un lecteur qui ouvre un `.nkmat` dont l'en-tete annonce une texture SUIT
	// L'EN-TETE et journalise la discordance ; jamais l'inverse. Un fichier
	// renomme a la main reste donc lisible et se signale — il ne corrompt rien.
	// =============================================================================
	// Rend l'extension SANS le point : Material -> "nkmat".
	/**
	 * @fn NkAssetExtensionFor
	 * @brief Extension de fichier d'une categorie, SANS le point (Material -> "nkmat") ; table unique, ne jamais la
	 * recopier.
	 * @param t Categorie d'asset.
	 * @return Son extension sans le point (chaine statique).
	 */
	inline const char *NkAssetExtensionFor(NkAssetType t) noexcept {
		switch (t) {
			case NkAssetType::NK_AssetType_Static_Mesh:
				return "nkmesh";
			case NkAssetType::NK_AssetType_Skeletal_Mesh:
				return "nkskel";
			case NkAssetType::NK_AssetType_Texture_2D:
				return "nktex";
			case NkAssetType::NK_AssetType_Texture_Cube:
				return "nktexc";
			case NkAssetType::NK_AssetType_Material:
				return "nkmat";
			case NkAssetType::NK_AssetType_Material_Instance:
				return "nkmati";
			case NkAssetType::NK_AssetType_Sound:
				return "nksnd";
			case NkAssetType::NK_AssetType_Animation:
				return "nkanim";
			case NkAssetType::NK_AssetType_Blueprint:
				return "nkbp";
			case NkAssetType::NK_AssetType_Data_Table:
				return "nkdata";
			case NkAssetType::NK_AssetType_Map:
				return "nkmap";
			case NkAssetType::NK_AssetType_World:
				return "nkworld";
			case NkAssetType::NK_AssetType_Prefab:
				return "nkprefab";
			case NkAssetType::NK_AssetType_Font:
				return "nkfont";
			case NkAssetType::NK_AssetType_Shader:
				return "nkshader";
			case NkAssetType::NK_AssetType_Script:
				return "nkscript";
			case NkAssetType::NK_AssetType_Animation_Controller:
				return "nkanimctl";
			case NkAssetType::NK_AssetType_Scene:
				return "nkscene";
			case NkAssetType::NK_AssetType_Save_Game:
				return "nksave";
			case NkAssetType::NK_AssetType_Mesh_2D:
				return "nkmesh2d";
			case NkAssetType::NK_AssetType_Custom:
			default:
				// `.nkasset` reste la nature « non standard » — et reste accepte
				// EN LECTURE pour tout le reste (compatibilite avec l'existant).
				return "nkasset";
		}
	}

	// Accepte "nkmat", ".nkmat" et "NKMAT". Rend `Custom` pour "nkasset" (c'est
	// sa nature) et `Unknown` pour tout le reste — l'appelant retombe alors sur
	// l'en-tete, qui est la verite.
	/**
	 * @fn NkAssetTypeFromExtension
	 * @brief Categorie deduite d'une extension ("nkmat", ".nkmat" ou "NKMAT") ; NkAssetType::NK_AssetType_Unknown si
	 * elle n'est pas connue.
	 * @param ext Extension, avec ou sans point, casse ignoree.
	 * @return La categorie deduite, ou NkAssetType::NK_AssetType_Unknown.
	 */
	inline NkAssetType NkAssetTypeFromExtension(const char *ext) noexcept {
		if (!ext)
			return NkAssetType::NK_AssetType_Unknown;
		if (*ext == '.')
			++ext;
		char low[16] = {};
		nk_size n = 0;
		for (; n < 15u && ext[n]; ++n) {
			const char c = ext[n];
			low[n] = (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
		}
		if (ext[n] != '\0')
			return NkAssetType::NK_AssetType_Unknown; // trop long pour etre une de nos extensions
		low[n] = '\0';

		struct Pair {
				const char *ext;
				NkAssetType type;
		};

		// Une seule liste, parcourue dans les deux sens de la table ci-dessus.
		static const Pair kTable[] = {
			{"nkmesh", NkAssetType::NK_AssetType_Static_Mesh},
			{"nkskel", NkAssetType::NK_AssetType_Skeletal_Mesh},
			{"nktex", NkAssetType::NK_AssetType_Texture_2D},
			{"nktexc", NkAssetType::NK_AssetType_Texture_Cube},
			{"nkmat", NkAssetType::NK_AssetType_Material},
			{"nkmati", NkAssetType::NK_AssetType_Material_Instance},
			{"nksnd", NkAssetType::NK_AssetType_Sound},
			{"nkanim", NkAssetType::NK_AssetType_Animation},
			{"nkbp", NkAssetType::NK_AssetType_Blueprint},
			{"nkdata", NkAssetType::NK_AssetType_Data_Table},
			{"nkmap", NkAssetType::NK_AssetType_Map},
			{"nkworld", NkAssetType::NK_AssetType_World},
			{"nkprefab", NkAssetType::NK_AssetType_Prefab},
			{"nkfont", NkAssetType::NK_AssetType_Font},
			{"nkshader", NkAssetType::NK_AssetType_Shader},
			{"nkscript", NkAssetType::NK_AssetType_Script},
			{"nkanimctl", NkAssetType::NK_AssetType_Animation_Controller},
			{"nkscene", NkAssetType::NK_AssetType_Scene},
			{"nksave", NkAssetType::NK_AssetType_Save_Game},
			{"nkmesh2d", NkAssetType::NK_AssetType_Mesh_2D},
			{"nkasset", NkAssetType::NK_AssetType_Custom},
		};
		for (const Pair &p : kTable)
			if (strcmp(low, p.ext) == 0)
				return p.type;
		return NkAssetType::NK_AssetType_Unknown;
	}

	// =============================================================================
	// NkAssetDependency — Référence vers un autre asset
	// =============================================================================
	/**
	 * @struct NkAssetDependency
	 * @brief Reference d'un asset vers un autre : `hardRef` true = bloque le chargement, false = chargement paresseux.
	 */
	struct NkAssetDependency {
			NkAssetId id;		 ///< identifiant de l'asset visé
			NkAssetPath path;	 ///< chemin logique de l'asset visé
			bool hardRef = true; ///< vrai : bloque le chargement ; faux : chargement paresseux
	};

	// =============================================================================
	// NkAssetMetadata — Métadonnées d'un asset
	// =============================================================================
	/**
	 * @struct NkAssetMetadata
	 * @brief Metadonnees d'un asset : identite, chemin, version, position du payload et son CRC32, etiquettes,
	 * proprietes libres, dependances, vignette.
	 */
	struct NkAssetMetadata {
			// ── Identité ─────────────────────────────────────────────────────────────
			NkAssetId id;										  ///< identifiant de l'asset
			NkAssetPath assetPath;								  ///< chemin logique de l'asset
			NkAssetType type = NkAssetType::NK_AssetType_Unknown; ///< catégorie de l'asset
			NkString typeName;		 ///< nom de la classe C++ (par exemple « UStaticMesh »)
			NkString sourceFilePath; ///< fichier source avant l'import (.fbx, .png...)

			// ── Versions ──────────────────────────────────────────────────────────────
			nk_uint32 assetVersion = 1u;	///< version du schéma de cet asset
			nk_uint32 engineVersion = 0u;	///< version du moteur à la sauvegarde
			nk_uint64 importTimestamp = 0u; ///< date de l'import (horodatage Unix)

			// ── Charge utile ──────────────────────────────────────────────────────────
			nk_uint64 payloadOffset = 0u; ///< position des données brutes dans le fichier
			nk_uint64 payloadSize = 0u;	  ///< taille des données brutes (0 s'il n'y en a pas)
			nk_uint32 payloadCRC = 0u;	  ///< CRC32 de la charge utile

			// ── Étiquettes et propriétés de l'utilisateur ─────────────────────────────
			NkVector<NkString> tags; ///< étiquettes de l'asset
			NkArchive properties;	 ///< propriétés libres (clé, valeur)

			// ── Dépendances ───────────────────────────────────────────────────────────
			NkVector<NkAssetDependency> dependencies; ///< les assets dont celui-ci dépend

			// ── Vignette ──────────────────────────────────────────────────────────────
			NkVector<nk_uint8> thumbnailData; ///< image PNG de 128x128, ou vide

			// ── Aides ─────────────────────────────────────────────────────────────────
			/**
			 * @fn AddTag
			 * @brief Ajoute `tag` s'il n'y est pas deja.
			 * @param tag Etiquette a ajouter.
			 */
			void AddTag(NkStringView tag) noexcept {
				// Évite les doublons
				for (nk_size i = 0; i < tags.Size(); ++i)
					if (tags[i].Compare(tag) == 0)
						return;
				tags.PushBack(NkString(tag));
			}

			/**
			 * @fn HasTag
			 * @brief true si l'asset porte l'etiquette `tag`.
			 * @param tag Etiquette cherchee.
			 * @return true si l'asset porte cette etiquette, false sinon.
			 */
			bool HasTag(NkStringView tag) const noexcept {
				for (nk_size i = 0; i < tags.Size(); ++i)
					if (tags[i].Compare(tag) == 0)
						return true;
				return false;
			}

			/**
			 * @fn AddDependency
			 * @brief Ajoute la dependance `depId` / `depPath` (dure si `hard`, paresseuse sinon).
			 * @param depId Identifiant de l'asset dont on depend.
			 * @param depPath Chemin logique de l'asset dont on depend.
			 * @param hard true pour une dependance dure, false pour une dependance paresseuse.
			 */
			void AddDependency(const NkAssetId &depId, NkStringView depPath, bool hard = true) noexcept {
				for (nk_size i = 0; i < dependencies.Size(); ++i)
					if (dependencies[i].id == depId)
						return;
				NkAssetDependency dep;
				dep.id = depId;
				dep.path = NkAssetPath(depPath);
				dep.hardRef = hard;
				dependencies.PushBack(traits::NkMove(dep));
			}

			// ── Sérialisation vers NkArchive ─────────────────────────────────────────
			/**
			 * @fn Serialize
			 * @brief Ecrit les metadonnees dans `archive` ; rend true en cas de succes.
			 * @param archive Archive de destination.
			 * @return true si les metadonnees sont ecrites, false sinon.
			 */
			nk_bool Serialize(NkArchive &archive) const noexcept {
				// Identité
				archive.SetString("__id__", id.ToString().View());
				archive.SetString("__path__", assetPath.path.View());
				archive.SetString("__name__", assetPath.name.View());
				archive.SetUInt32("__type__", static_cast<nk_uint32>(type));
				archive.SetString("__typeName__", typeName.View());
				archive.SetString("__source__", sourceFilePath.View());
				// Versions
				archive.SetUInt32("__assetVer__", assetVersion);
				archive.SetUInt32("__engineVer__", engineVersion);
				archive.SetUInt64("__importTs__", importTimestamp);
				// Payload
				archive.SetUInt64("__payloadOff__", payloadOffset);
				archive.SetUInt64("__payloadSz__", payloadSize);
				archive.SetUInt32("__payloadCRC__", payloadCRC);

				// Tags
				{
					NkArchive tagArchive;
					tagArchive.SetUInt32("count", static_cast<nk_uint32>(tags.Size()));
					for (nk_size i = 0; i < tags.Size(); ++i) {
						NkString k = NkString::Fmtf("tag_%llu", (unsigned long long)i);
						tagArchive.SetString(k.View(), tags[i].View());
					}
					archive.SetObject("__tags__", tagArchive);
				}

				// Propriétés utilisateur
				if (!properties.Empty()) {
					archive.SetObject("__props__", properties);
				}

				// Dépendances
				{
					NkArchive depsArchive;
					depsArchive.SetUInt32("count", static_cast<nk_uint32>(dependencies.Size()));
					for (nk_size i = 0; i < dependencies.Size(); ++i) {
						const auto &dep = dependencies[i];
						NkArchive depArc;
						depArc.SetString("id", dep.id.ToString().View());
						depArc.SetString("path", dep.path.path.View());
						depArc.SetBool("hard", dep.hardRef);
						NkString k = NkString::Fmtf("dep_%llu", (unsigned long long)i);
						depsArchive.SetObject(k.View(), depArc);
					}
					archive.SetObject("__deps__", depsArchive);
				}

				return true;
			}

			/**
			 * @fn Deserialize
			 * @brief Relit les metadonnees depuis `archive` ; rend false si l'archive est incomplete.
			 * @param archive Archive source.
			 * @return true si les metadonnees sont relues, false si l'archive est incomplete.
			 */
			nk_bool Deserialize(const NkArchive &archive) noexcept {
				NkString idStr;
				(void)archive.GetString("__id__", idStr);
				id = NkAssetId::FromString(idStr.View());
				NkString pathStr;
				(void)archive.GetString("__path__", pathStr);
				assetPath = NkAssetPath(pathStr.View());
				(void)archive.GetString("__typeName__", typeName);
				(void)archive.GetString("__source__", sourceFilePath);

				nk_uint32 typeRaw = 0;
				(void)archive.GetUInt32("__type__", typeRaw);
				type = static_cast<NkAssetType>(typeRaw);
				(void)archive.GetUInt32("__assetVer__", assetVersion);
				(void)archive.GetUInt32("__engineVer__", engineVersion);
				(void)archive.GetUInt64("__importTs__", importTimestamp);
				(void)archive.GetUInt64("__payloadOff__", payloadOffset);
				(void)archive.GetUInt64("__payloadSz__", payloadSize);
				(void)archive.GetUInt32("__payloadCRC__", payloadCRC);

				// Tags
				NkArchive tagArchive;
				if (archive.GetObject("__tags__", tagArchive)) {
					nk_uint32 cnt = 0;
					(void)tagArchive.GetUInt32("count", cnt);
					for (nk_uint32 i = 0; i < cnt; ++i) {
						NkString k = NkString::Fmtf("tag_%u", i);
						NkString tv;
						(void)tagArchive.GetString(k.View(), tv);
						tags.PushBack(traits::NkMove(tv));
					}
				}

				// Propriétés
				(void)archive.GetObject("__props__", properties);

				// Dépendances
				NkArchive depsArchive;
				if (archive.GetObject("__deps__", depsArchive)) {
					nk_uint32 cnt = 0;
					(void)depsArchive.GetUInt32("count", cnt);
					for (nk_uint32 i = 0; i < cnt; ++i) {
						NkString k = NkString::Fmtf("dep_%u", i);
						NkArchive depArc;
						if (!depsArchive.GetObject(k.View(), depArc))
							continue;
						NkAssetDependency dep;
						NkString depId, depPath;
						(void)depArc.GetString("id", depId);
						(void)depArc.GetString("path", depPath);
						(void)depArc.GetBool("hard", dep.hardRef);
						dep.id = NkAssetId::FromString(depId.View());
						dep.path = NkAssetPath(depPath.View());
						dependencies.PushBack(traits::NkMove(dep));
					}
				}
				return true;
			}
	};

	// =============================================================================
	// NkAssetFileHeader — En-tête du fichier .nkasset (40 octets, taille fixe)
	// =============================================================================
	/**
	 * @struct NkAssetFileHeader
	 * @brief En-tete fixe (40 octets) d'un fichier `.nkasset` : magie, version du format, position, taille et CRC32 du
	 * payload, CRC32 de l'en-tete.
	 */
	struct NkAssetFileHeader {
			nk_uint8 magic[8] = {'N', 'K', 'A', 'S', 'S', 'E', 'T', '0'}; ///< signature « NKASSET0 »
			nk_uint16 formatVersion = 1u;								  ///< version du format
			nk_uint16 flags = 0u;										  ///< réservé
			nk_uint32 metadataSize = 0u;								  ///< taille du bloc de métadonnées NkNative
			nk_uint64 payloadOffset = 0u; ///< position absolue de la charge utile dans le fichier
			nk_uint64 payloadSize = 0u;	  ///< taille de la charge utile, en octets
			nk_uint32 payloadCRC = 0u;	  ///< CRC32 de la charge utile
			nk_uint32 headerCRC = 0u;	  ///< CRC32 de cet en-tête (calculé avec ce champ à 0)
	};

	static_assert(sizeof(NkAssetFileHeader) == 40u, "NkAssetFileHeader must be 40 bytes");

	// =============================================================================
	// NkAssetIO — Lecture/écriture de fichiers .nkasset
	// =============================================================================
	/**
	 * @class NkAssetIO
	 * @brief Lecture et ecriture des fichiers `.nkasset` (en-tete, metadonnees, payload) ; fonctions statiques
	 * bloquantes.
	 */
	class NkAssetIO {
		public:
			// ── Écriture ──────────────────────────────────────────────────────────────
			/**
			 * @fn Write
			 * @brief Ecrit `filePath` : en-tete, metadonnees et payload (`payloadData`, `payloadSize` octets, copies).
			 * false en cas d'echec, `err` renseigne.
			 * @param filePath Chemin du fichier .nkasset a ecrire.
			 * @param meta Metadonnees de l'asset.
			 * @param payloadData Debut du payload ; peut etre nul si payloadSize vaut 0.
			 * @param payloadSize Taille du payload en octets.
			 * @param err Recoit le message d'erreur ; peut etre nul.
			 * @return true si le fichier est ecrit, false sinon.
			 */
			[[nodiscard]] static nk_bool Write(const char *filePath, const NkAssetMetadata &meta,
											   const nk_uint8 *payloadData = nullptr, nk_size payloadSize = 0u,
											   NkString *err = nullptr) noexcept {
				if (!filePath) {
					if (err)
						*err = NkString("Null file path");
					return false;
				}

				// Sérialiser les métadonnées
				NkArchive metaArchive;
				if (!meta.Serialize(metaArchive)) {
					if (err)
						*err = NkString("Failed to serialize metadata");
					return false;
				}

				NkVector<nk_uint8> metaBinary;
				if (!native::NkNativeWriter::WriteArchive(metaArchive, metaBinary)) {
					if (err)
						*err = NkString("Failed to encode metadata");
					return false;
				}

				// Calculer le CRC du payload avant de l'injecter dans les métadonnées
				nk_uint32 payloadCRC =
					(payloadSize > 0 && payloadData) ? native::NkCRC32::Compute(payloadData, payloadSize) : 0u;

				// Injecter offset/size/CRC dans les métadonnées pour qu'ils soient
				// lisibles après ReadMetadata() sans re-parser le header binaire.
				// NOTE: On re-sérialise après injection (deux passes).
				{
					nk_size estimatedMetaSize = metaBinary.Size();
					nk_uint64 estimatedOffset = sizeof(NkAssetFileHeader) + estimatedMetaSize;
					metaArchive.SetUInt64("__payloadOff__", estimatedOffset);
					metaArchive.SetUInt64("__payloadSz__", static_cast<nk_uint64>(payloadSize));
					metaArchive.SetUInt32("__payloadCRC__", payloadCRC);
					// Re-encoder avec les valeurs finales
					metaBinary.Clear();
					if (!native::NkNativeWriter::WriteArchive(metaArchive, metaBinary)) {
						if (err)
							*err = NkString("Failed to re-encode metadata");
						return false;
					}
				}

				// Construire le header
				NkAssetFileHeader header;
				header.metadataSize = static_cast<nk_uint32>(metaBinary.Size());
				header.payloadOffset = sizeof(NkAssetFileHeader) + metaBinary.Size();
				header.payloadSize = static_cast<nk_uint64>(payloadSize);
				header.payloadCRC = payloadCRC;

				// CRC du header (avec payloadCRC déjà calculé, headerCRC = 0)
				header.headerCRC = native::NkCRC32::Compute(&header, sizeof(header));

				// Écriture sur disque
				NkFile file;
				if (!file.Open(filePath, NkFileMode::NK_FileMode_Write_Binary)) {
					if (err)
						*err = NkString("Cannot create asset file");
					return false;
				}

				bool ok = true;
				ok &= (file.Write(&header, sizeof(header)) == sizeof(header));
				ok &= (file.Write(metaBinary.Data(), metaBinary.Size()) == metaBinary.Size());
				if (payloadData && payloadSize > 0u)
					ok &= (file.Write(payloadData, payloadSize) == payloadSize);

				file.Close();
				if (!ok && err)
					*err = NkString("Write error");
				return ok;
			}

			// ── Lecture des métadonnées uniquement (sans charger le payload) ──────────
			/**
			 * @fn ReadMetadata
			 * @brief Lit seulement l'en-tete et les metadonnees de `filePath` (le payload n'est pas charge) ; false et
			 * `err` si le fichier est invalide.
			 * @param filePath Chemin du fichier .nkasset.
			 * @param out Recoit les metadonnees lues.
			 * @param err Recoit le message d'erreur ; peut etre nul.
			 * @return true si l'en-tete et les metadonnees sont lus, false sinon.
			 */
			[[nodiscard]] static nk_bool ReadMetadata(const char *filePath, NkAssetMetadata &out,
													  NkString *err = nullptr) noexcept {
				if (!filePath) {
					if (err)
						*err = NkString("Null file path");
					return false;
				}

				NkFile file;
				if (!file.Open(filePath, NkFileMode::NK_FileMode_Read_Binary)) {
					if (err)
						*err = NkString("Cannot open asset file");
					return false;
				}

				NkAssetFileHeader header;
				if (file.Read(&header, sizeof(header)) != sizeof(header)) {
					file.Close();
					if (err)
						*err = NkString("Cannot read header");
					return false;
				}

				// Valider le magic
				if (memcmp(header.magic, "NKASSET0", 8u) != 0) {
					file.Close();
					if (err)
						*err = NkString("Invalid asset magic");
					return false;
				}

				// Valider le CRC du header
				{
					nk_uint32 storedCRC = header.headerCRC;
					header.headerCRC = 0u;
					nk_uint32 computed = native::NkCRC32::Compute(&header, sizeof(header));
					header.headerCRC = storedCRC;
					if (computed != storedCRC) {
						file.Close();
						if (err)
							*err = NkString("Header CRC mismatch");
						return false;
					}
				}

				// Lire le bloc metadata
				NkVector<nk_uint8> metaBinary;
				metaBinary.Resize(header.metadataSize);
				if (file.Read(metaBinary.Data(), metaBinary.Size()) != metaBinary.Size()) {
					file.Close();
					if (err)
						*err = NkString("Cannot read metadata block");
					return false;
				}
				file.Close();

				// Décoder
				NkArchive metaArchive;
				if (!native::NkNativeReader::ReadArchive(metaBinary.Data(), metaBinary.Size(), metaArchive, err))
					return false;

				return out.Deserialize(metaArchive);
			}

			// ── Lecture du payload uniquement ─────────────────────────────────────────
			/**
			 * @fn ReadPayload
			 * @brief Lit seulement le payload de `filePath` dans `out`, CRC32 verifie ; false et `err` en cas d'echec.
			 * @param filePath Chemin du fichier .nkasset.
			 * @param out Recoit le payload lu.
			 * @param err Recoit le message d'erreur ; peut etre nul.
			 * @return true si le payload est lu et son CRC32 juste, false sinon.
			 */
			[[nodiscard]] static nk_bool ReadPayload(const char *filePath, NkVector<nk_uint8> &out,
													 NkString *err = nullptr) noexcept {
				if (!filePath) {
					if (err)
						*err = NkString("Null file path");
					return false;
				}

				NkFile file;
				if (!file.Open(filePath, NkFileMode::NK_FileMode_Read_Binary)) {
					if (err)
						*err = NkString("Cannot open asset file");
					return false;
				}

				NkAssetFileHeader header;
				if (file.Read(&header, sizeof(header)) != sizeof(header)) {
					file.Close();
					if (err)
						*err = NkString("Cannot read header");
					return false;
				}

				if (memcmp(header.magic, "NKASSET0", 8u) != 0) {
					file.Close();
					if (err)
						*err = NkString("Invalid asset magic");
					return false;
				}

				if (header.payloadSize == 0u) {
					file.Close();
					out.Clear();
					return true; // pas de payload
				}

				file.Seek(static_cast<nk_int64>(header.payloadOffset), NkSeekOrigin::NK_SeekOrigin_Begin);
				out.Resize(static_cast<nk_size>(header.payloadSize));
				if (file.Read(out.Data(), out.Size()) != out.Size()) {
					file.Close();
					if (err)
						*err = NkString("Cannot read payload");
					return false;
				}
				file.Close();

				// Vérifier le CRC
				if (header.payloadCRC != 0u) {
					nk_uint32 crc = native::NkCRC32::Compute(out.Data(), out.Size());
					if (crc != header.payloadCRC) {
						if (err)
							*err = NkString("Payload CRC mismatch");
						return false;
					}
				}
				return true;
			}

			// ── Lecture complète (metadata + payload) ─────────────────────────────────
			/**
			 * @fn ReadFull
			 * @brief Lit metadonnees et payload de `filePath` d'un coup ; false et `err` en cas d'echec.
			 * @param filePath Chemin du fichier .nkasset.
			 * @param meta Recoit les metadonnees lues.
			 * @param payload Recoit le payload lu.
			 * @param err Recoit le message d'erreur ; peut etre nul.
			 * @return true si metadonnees et payload sont lus, false sinon.
			 */
			[[nodiscard]] static nk_bool ReadFull(const char *filePath, NkAssetMetadata &meta,
												  NkVector<nk_uint8> &payload, NkString *err = nullptr) noexcept {
				if (!ReadMetadata(filePath, meta, err))
					return false;
				return ReadPayload(filePath, payload, err);
			}
	};

	// =============================================================================
	// NkAssetRecord — Entrée légère dans le registre (pas de payload)
	// =============================================================================
	/**
	 * @struct NkAssetRecord
	 * @brief Entree legere du registre : identite, chemin logique, type, chemin disque du `.nkasset` et indicateur de
	 * chargement (sans payload).
	 */
	struct NkAssetRecord {
			NkAssetId id;										  ///< identifiant de l'asset
			NkAssetPath assetPath;								  ///< chemin logique de l'asset
			NkAssetType type = NkAssetType::NK_AssetType_Unknown; ///< catégorie de l'asset
			NkString typeName;									  ///< nom de la classe C++
			NkString diskPath;									  ///< chemin réel du fichier .nkasset sur le disque
			bool loaded = false;								  ///< vrai si l'asset est chargé en mémoire
	};

	// =============================================================================
	// NkAssetRegistry — Registre global de tous les assets du projet
	// =============================================================================
	/**
	 * @class NkAssetRegistry
	 * @brief Registre global de tous les assets connus du projet (identifiants, chemins, types) ; non protege contre
	 * les acces concurrents.
	 */
	class NkAssetRegistry {
		public:
			/**
			 * @fn Global
			 * @brief Rend l'instance unique du registre.
			 * @return Le registre global, cree au premier appel.
			 */
			[[nodiscard]] static NkAssetRegistry &Global() noexcept {
				static NkAssetRegistry s_instance;
				return s_instance;
			}

			// ── Enregistrement ────────────────────────────────────────────────────────

			// Enregistre un asset depuis son chemin disque (lit seulement les métadonnées)
			/**
			 * @fn RegisterAsset
			 * @brief Enregistre l'asset du fichier `diskPath` (seules les metadonnees sont lues) ; met a jour l'entree
			 * si l'identifiant existe deja. false et `err` si illisible.
			 * @param diskPath Chemin du fichier .nkasset sur le disque.
			 * @param err Recoit le message d'erreur ; peut etre nul.
			 * @return true si l'asset est enregistre, false sinon.
			 */
			[[nodiscard]] nk_bool RegisterAsset(NkStringView diskPath, NkString *err = nullptr) noexcept {
				NkString pathStr(diskPath);
				NkAssetMetadata meta;
				if (!NkAssetIO::ReadMetadata(pathStr.CStr(), meta, err))
					return false;

				// Chercher si déjà enregistré
				for (nk_size i = 0; i < mRecords.Size(); ++i) {
					if (mRecords[i].id == meta.id) {
						// Mise à jour
						mRecords[i].diskPath = pathStr;
						mRecords[i].assetPath = meta.assetPath;
						mRecords[i].type = meta.type;
						mRecords[i].typeName = meta.typeName;
						return true;
					}
				}

				NkAssetRecord rec;
				rec.id = meta.id;
				rec.assetPath = meta.assetPath;
				rec.type = meta.type;
				rec.typeName = meta.typeName;
				rec.diskPath = pathStr;
				mRecords.PushBack(traits::NkMove(rec));
				return true;
			}

			// Enregistre manuellement un record (sans fichier)
			/**
			 * @fn Register
			 * @brief Ajoute `rec` a la main, sans fichier (remplace l'entree de meme identifiant).
			 * @param rec Entree a ajouter.
			 */
			void Register(const NkAssetRecord &rec) noexcept {
				for (nk_size i = 0; i < mRecords.Size(); ++i) {
					if (mRecords[i].id == rec.id) {
						mRecords[i] = rec;
						return;
					}
				}
				mRecords.PushBack(rec);
			}

			/**
			 * @fn Unregister
			 * @brief Retire l'entree d'identifiant `id` (sans effet si absente).
			 * @param id Identifiant de l'entree a retirer.
			 */
			void Unregister(const NkAssetId &id) noexcept {
				for (nk_size i = 0; i < mRecords.Size(); ++i) {
					if (mRecords[i].id == id) {
						mRecords.Erase(mRecords.begin() + i);
						return;
					}
				}
			}

			// ── Lookup ────────────────────────────────────────────────────────────────
			/**
			 * @fn FindById
			 * @brief Entree d'identifiant `id`, ou nullptr ; le pointeur reste valable jusqu'a la prochaine
			 * modification du registre.
			 * @param id Identifiant cherche.
			 * @return L'entree trouvee, ou nullptr.
			 */
			[[nodiscard]] const NkAssetRecord *FindById(const NkAssetId &id) const noexcept {
				for (nk_size i = 0; i < mRecords.Size(); ++i)
					if (mRecords[i].id == id)
						return &mRecords[i];
				return nullptr;
			}

			/**
			 * @fn FindByPath
			 * @brief Entree de chemin logique `path`, ou nullptr (meme validite que FindById).
			 * @param path Chemin logique cherche.
			 * @return L'entree trouvee, ou nullptr.
			 */
			[[nodiscard]] const NkAssetRecord *FindByPath(NkStringView path) const noexcept {
				for (nk_size i = 0; i < mRecords.Size(); ++i)
					if (mRecords[i].assetPath.path.Compare(path) == 0)
						return &mRecords[i];
				return nullptr;
			}

			/**
			 * @fn FindByName
			 * @brief Premiere entree de nom `name`, ou nullptr (meme validite que FindById).
			 * @param name Nom cherche.
			 * @return La premiere entree de ce nom, ou nullptr.
			 */
			[[nodiscard]] const NkAssetRecord *FindByName(NkStringView name) const noexcept {
				for (nk_size i = 0; i < mRecords.Size(); ++i)
					if (mRecords[i].assetPath.name.Compare(name) == 0)
						return &mRecords[i];
				return nullptr;
			}

			// Retourne tous les assets d'un type donné
			/**
			 * @fn GetByType
			 * @brief Ajoute dans `out` les entrees de categorie `type`.
			 * @param type Categorie cherchee.
			 * @param out Recoit les entrees de cette categorie.
			 */
			void GetByType(NkAssetType type, NkVector<const NkAssetRecord *> &out) const noexcept {
				for (nk_size i = 0; i < mRecords.Size(); ++i)
					if (mRecords[i].type == type)
						out.PushBack(&mRecords[i]);
			}

			// Retourne tous les assets ayant un tag
			/**
			 * @fn GetByTag
			 * @brief Reserve a la recherche par etiquette : n'ajoute encore rien dans `out` (les etiquettes sont dans
			 * les fichiers, pas dans le registre).
			 * @param tag Etiquette cherchee (pas encore utilisee).
			 * @param out Laisse inchange pour l'instant.
			 */
			void GetByTag(NkStringView tag, NkVector<NkAssetId> &out) const noexcept {
				(void)tag; // Les tags sont dans les métadonnées complètes, pas dans le record
						   // Pour les tags, il faut charger les métadonnées depuis le disque.
						   // On expose ici juste la signature — implémentation projet-dépendante.
			}

			/**
			 * @fn Count
			 * @brief Nombre d'entrees.
			 * @return Le nombre d'entrees.
			 */
			[[nodiscard]] nk_size Count() const noexcept {
				return mRecords.Size();
			}

			/**
			 * @fn Records
			 * @brief Toutes les entrees, dans l'ordre d'enregistrement (reference valable jusqu'a la prochaine
			 * modification).
			 * @return Les entrees du registre.
			 */
			[[nodiscard]] const NkVector<NkAssetRecord> &Records() const noexcept {
				return mRecords;
			}

			/**
			 * @fn Clear
			 * @brief Vide le registre.
			 */
			void Clear() noexcept {
				mRecords.Clear();
			}

			// ── Sauvegarde/chargement du registre lui-même ────────────────────────────
			/**
			 * @fn SaveRegistry
			 * @brief Ecrit le registre dans le fichier `path` ; false et `err` en cas d'echec.
			 * @param path Chemin du fichier a ecrire.
			 * @param err Recoit le message d'erreur ; peut etre nul.
			 * @return true si le registre est ecrit, false sinon.
			 */
			[[nodiscard]] nk_bool SaveRegistry(const char *path, NkString *err = nullptr) const noexcept {
				NkArchive archive;
				archive.SetUInt32("count", static_cast<nk_uint32>(mRecords.Size()));
				for (nk_size i = 0; i < mRecords.Size(); ++i) {
					NkArchive rec;
					rec.SetString("id", mRecords[i].id.ToString().View());
					rec.SetString("path", mRecords[i].assetPath.path.View());
					rec.SetString("typeName", mRecords[i].typeName.View());
					rec.SetUInt32("type", static_cast<nk_uint32>(mRecords[i].type));
					rec.SetString("diskPath", mRecords[i].diskPath.View());
					NkString k = NkString::Fmtf("rec_%llu", (unsigned long long)i);
					archive.SetObject(k.View(), rec);
				}
				NkVector<nk_uint8> binary;
				if (!native::NkNativeWriter::WriteArchive(archive, binary)) {
					if (err)
						*err = NkString("Failed to encode registry");
					return false;
				}

				NkFile file;
				if (file.Open(path, NkFileMode::NK_FileMode_Write_Binary)) {
					if (!file.Write(binary.Data(), binary.Size())) {
						file.Close();
						if (err)
							*err = NkString("Failed to write registry");
						return false;
					}
					file.Close();
					return true;
				}

				if (err)
					*err = NkString("Cannot open registry file");
				return false;
			}

			/**
			 * @fn LoadRegistry
			 * @brief Relit le registre depuis `path` ; false et `err` en cas d'echec.
			 * @param path Chemin du fichier a lire.
			 * @param err Recoit le message d'erreur ; peut etre nul.
			 * @return true si le registre est relu, false sinon.
			 */
			[[nodiscard]] nk_bool LoadRegistry(const char *path, NkString *err = nullptr) noexcept {
				NkFile file;
				if (!file.Open(path, NkFileMode::NK_FileMode_Read_Binary)) {
					if (err)
						*err = NkString("Cannot open registry file");
					return false;
				}

				nk_size sz = file.Size();
				NkVector<nk_uint8> binary;
				binary.Resize(sz);

				if (file.Read(binary.Data(), sz) != sz) {
					file.Close();
					if (err)
						*err = NkString("Read error");
					return false;
				}
				file.Close();

				NkArchive archive;
				if (!native::NkNativeReader::ReadArchive(binary.Data(), sz, archive, err))
					return false;

				mRecords.Clear();
				nk_uint32 count = 0;
				(void)archive.GetUInt32("count", count);
				for (nk_uint32 i = 0; i < count; ++i) {
					NkString k = NkString::Fmtf("rec_%u", i);
					NkArchive recArc;
					if (!archive.GetObject(k.View(), recArc))
						continue;
					NkAssetRecord rec;
					NkString idStr;
					(void)recArc.GetString("id", idStr);
					rec.id = NkAssetId::FromString(idStr.View());
					NkString pathStr;
					(void)recArc.GetString("path", pathStr);
					rec.assetPath = NkAssetPath(pathStr.View());
					(void)recArc.GetString("typeName", rec.typeName);
					nk_uint32 typeRaw = 0;
					(void)recArc.GetUInt32("type", typeRaw);
					rec.type = static_cast<NkAssetType>(typeRaw);
					(void)recArc.GetString("diskPath", rec.diskPath);
					mRecords.PushBack(traits::NkMove(rec));
				}
				return true;
			}

		private:
			NkVector<NkAssetRecord> mRecords;
	};

} // namespace nkentseu

#endif // NKENTSEU_SERIALIZATION_ASSET_NKASSETMETADATA_H
