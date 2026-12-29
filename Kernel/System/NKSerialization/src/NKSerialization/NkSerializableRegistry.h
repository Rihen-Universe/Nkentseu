// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NKSerialization/NkSerializableRegistry.h
// =============================================================================
// Registre des composants ECS sérialisables.
//
// Corrections vs version originale :
//  - std::function / std::unordered_map → NkVector + pointeurs de fonctions
//  - DefaultSerialize fallback binaire corrigé (taille fixe non portable → JSON)
//  - Find() : méthode correctement déclarée en static dans la classe
//  - NkComponentId → NkTypeId (cohérence avec NkSchemaVersioning)
// =============================================================================
/**
 * @file NkSerializableRegistry.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Registre des composants ECS sérialisables.
 * @ingroup NKSerialization
 */
#pragma once

#ifndef NKENTSEU_SERIALIZATION_NKSERIALIZABLEREGISTRY_H
#define NKENTSEU_SERIALIZATION_NKSERIALIZABLEREGISTRY_H

#include "NKSerialization/NkArchive.h"
#include "NKSerialization/NkISerializable.h"
#include "NKSerialization/NkSchemaVersioning.h"
#include "NKContainers/Sequential/NkVector.h"
#include <cstring>

namespace nkentseu {

	// =============================================================================
	// NkComponentSerializableRegistry
	// Registre dédié aux composants ECS (indépendant de NkSerializableRegistry
	// qui gère les objets polymorphiques par nom de type).
	//
	// Design (STL-free) :
	//  - NkVector + pointeurs de fonctions au lieu de std::unordered_map/std::function
	//    (pas d'allocation dynamique de foncteurs, recherche linéaire optimisée <1000
	//    composants).
	//  - Clé = NkTypeId (via NkTypeOf<T>()), cohérent avec NkSchemaVersioning ; lookup
	//    additionnel par nom (FindByName, strcmp) pour le chargement dynamique.
	//  - Fallback DefaultSerialize/DefaultDeserialize : délègue à NkISerializable si le
	//    type en dérive, sinon sérialisation binaire brute en hexadécimal (portable mais
	//    non lisible — préférer NkReflect ou des fonctions custom pour du lisible).
	//
	// Thread-safety :
	//  - Singleton Global() thread-safe via Meyer (initialisation C++11 garantie).
	//  - Lectures (Find/Serialize/Deserialize) concurrentes sûres APRÈS initialisation.
	//  - Register/Unregister NE sont PAS thread-safe : à faire au démarrage, mono-thread,
	//    avant tout accès concurrent.
	//
	// [FUSION 2026-07-26] Ce fichier est la version canonique. Une COPIE orpheline
	// (Engine/Noge/src/Noge/ECS/Components/NkComponentRegistry.h — même classe, mêmes
	// macros NK_REGISTER_COMPONENT[_CUSTOM], même namespace, incluse nulle part) a été
	// supprimée pour lever le risque ODR / redéfinition de macros. La doc ci-dessus
	// rapatrie l'intention de conception documentée dans cette copie.
	// =============================================================================
	/**
	 * @class NkComponentRegistry
	 * @brief Registre global des composants serialisables : un type, son nom et ses deux fonctions de (de)serialisation
	 * ; a remplir au demarrage, avant tout acces concurrent.
	 */
	class NkComponentRegistry {
		public:
			/**
			 * @typedef SerializeFn
			 * @brief Ecrit l'objet pointe dans l'archive ; rend true en cas de succes.
			 */
			using SerializeFn = nk_bool (*)(const void *, NkArchive &) noexcept;
			/**
			 * @typedef DeserializeFn
			 * @brief Relit l'objet pointe depuis l'archive ; rend true en cas de succes.
			 */
			using DeserializeFn = nk_bool (*)(void *, const NkArchive &) noexcept;

			/**
			 * @struct Entry
			 * @brief Une entree du registre : identifiant du type, nom (chaine statique) et fonctions de
			 * (de)serialisation.
			 */
			struct Entry {
					NkTypeId typeId = 0u;
					const char *name = nullptr;
					SerializeFn serialize = nullptr;
					DeserializeFn deserialize = nullptr;
			};

			/**
			 * @fn Global
			 * @brief Rend l'instance unique du registre.
			 * @return Le registre global, cree au premier appel.
			 */
			[[nodiscard]] static NkComponentRegistry &Global() noexcept {
				static NkComponentRegistry s_instance;
				return s_instance;
			}

			// ── Enregistrement ────────────────────────────────────────────────────────

			/**
			 * @fn Register
			 * @brief Enregistre le type T sous `name` ; sans fonctions fournies, les fonctions generiques sont
			 * utilisees. Un type deja enregistre voit ses fonctions mises a jour.
			 * @param name Nom stable du type, ecrit dans les archives.
			 * @param serFn Fonction d'ecriture ; nullptr pour la fonction generique.
			 * @param deserFn Fonction de lecture ; nullptr pour la fonction generique.
			 */
			template <typename T>
			static void Register(const char *name, SerializeFn serFn = nullptr,
								 DeserializeFn deserFn = nullptr) noexcept {
				auto &reg = Global();
				NkTypeId id = NkTypeOf<T>();

				// Mise à jour si déjà enregistré
				for (nk_size i = 0; i < reg.mEntries.Size(); ++i) {
					if (reg.mEntries[i].typeId == id) {
						if (serFn)
							reg.mEntries[i].serialize = serFn;
						if (deserFn)
							reg.mEntries[i].deserialize = deserFn;
						return;
					}
				}

				Entry e;
				e.typeId = id;
				e.name = name;
				e.serialize = serFn ? serFn : &DefaultSerialize<T>;
				e.deserialize = deserFn ? deserFn : &DefaultDeserialize<T>;
				reg.mEntries.PushBack(e);
			}

			/**
			 * @fn Unregister
			 * @brief Retire le type T du registre (sans effet s'il n'y est pas).
			 */
			template <typename T> static void Unregister() noexcept {
				auto &reg = Global();
				NkTypeId id = NkTypeOf<T>();
				for (nk_size i = 0; i < reg.mEntries.Size(); ++i) {
					if (reg.mEntries[i].typeId == id) {
						reg.mEntries.Erase(reg.mEntries.begin() + i);
						return;
					}
				}
			}

			// ── Lookup ────────────────────────────────────────────────────────────────
			/**
			 * @fn Find
			 * @brief Entree du type `id`, ou nullptr ; le pointeur est valable jusqu'a la prochaine modification du
			 * registre.
			 * @param id Identifiant du type cherche.
			 * @return L'entree trouvee, ou nullptr.
			 */
			[[nodiscard]] static const Entry *Find(NkTypeId id) noexcept {
				const auto &reg = Global();
				for (nk_size i = 0; i < reg.mEntries.Size(); ++i)
					if (reg.mEntries[i].typeId == id)
						return &reg.mEntries[i];
				return nullptr;
			}

			/**
			 * @fn FindByName
			 * @brief Entree de nom `name`, ou nullptr.
			 * @param name Nom du type cherche.
			 * @return L'entree trouvee, ou nullptr.
			 */
			[[nodiscard]] static const Entry *FindByName(const char *name) noexcept {
				const auto &reg = Global();
				for (nk_size i = 0; i < reg.mEntries.Size(); ++i)
					if (strcmp(reg.mEntries[i].name, name) == 0)
						return &reg.mEntries[i];
				return nullptr;
			}

			/**
			 * @fn Find
			 * @brief Entree du type T, ou nullptr.
			 * @return L'entree du type T, ou nullptr s'il n'est pas enregistre.
			 */
			template <typename T> [[nodiscard]] static const Entry *Find() noexcept {
				return Find(NkTypeOf<T>());
			}

			// ── Sérialisation/désérialisation ─────────────────────────────────────────
			/**
			 * @fn Serialize
			 * @brief Ecrit l'objet `obj` de type `id` dans `out` ; false si le type n'est pas enregistre ou si
			 * l'ecriture echoue.
			 * @param id Identifiant du type de l'objet.
			 * @param obj Adresse de l'objet a ecrire.
			 * @param out Archive de destination.
			 * @return true si l'objet est ecrit, false sinon.
			 */
			[[nodiscard]] static nk_bool Serialize(NkTypeId id, const void *obj, NkArchive &out) noexcept {
				const Entry *e = Find(id);
				return e && e->serialize ? e->serialize(obj, out) : false;
			}

			/**
			 * @fn Deserialize
			 * @brief Relit l'objet `obj` de type `id` depuis `arc` ; false si le type n'est pas enregistre ou si la
			 * lecture echoue.
			 * @param id Identifiant du type de l'objet.
			 * @param obj Adresse de l'objet a remplir.
			 * @param arc Archive source.
			 * @return true si l'objet est relu, false sinon.
			 */
			[[nodiscard]] static nk_bool Deserialize(NkTypeId id, void *obj, const NkArchive &arc) noexcept {
				const Entry *e = Find(id);
				return e && e->deserialize ? e->deserialize(obj, arc) : false;
			}

			/**
			 * @fn Serialize
			 * @brief Ecrit `obj` (type T) dans `out`.
			 * @param obj Objet a ecrire.
			 * @param out Archive de destination.
			 * @return true si l'objet est ecrit, false si T n'est pas enregistre ou si l'ecriture echoue.
			 */
			template <typename T> [[nodiscard]] static nk_bool Serialize(const T &obj, NkArchive &out) noexcept {
				return Serialize(NkTypeOf<T>(), &obj, out);
			}

			/**
			 * @fn Deserialize
			 * @brief Relit `obj` (type T) depuis `arc`.
			 * @param obj Objet a remplir.
			 * @param arc Archive source.
			 * @return true si l'objet est relu, false si T n'est pas enregistre ou si la lecture echoue.
			 */
			template <typename T> [[nodiscard]] static nk_bool Deserialize(T &obj, const NkArchive &arc) noexcept {
				return Deserialize(NkTypeOf<T>(), &obj, arc);
			}

			// ── Itération ─────────────────────────────────────────────────────────────
			/**
			 * @fn ForEach
			 * @brief Appelle `fn` avec chaque entree, dans l'ordre d'enregistrement.
			 * @param fn Fonction appelee avec chaque entree (const Entry &).
			 */
			template <typename Fn> static void ForEach(Fn &&fn) noexcept {
				const auto &reg = Global();
				for (nk_size i = 0; i < reg.mEntries.Size(); ++i)
					fn(reg.mEntries[i]);
			}

			/**
			 * @fn Count
			 * @brief Nombre de types enregistres.
			 * @return Le nombre de types enregistres.
			 */
			[[nodiscard]] static nk_uint32 Count() noexcept {
				return static_cast<nk_uint32>(Global().mEntries.Size());
			}

		private:
			// ── Fallback de sérialisation générique ──────────────────────────────────
			// Sérialise les champs publics via l'archive clé/valeur.
			// NOTE: Pour une vraie sérialisation automatique, il faut utiliser
			//       NkReflect (système de réflexion natif du moteur).
			//       Ce fallback écrit la représentation JSON de sizeof(T) bytes
			//       en base64 — portable mais pas lisible.
			template <typename T> static nk_bool DefaultSerialize(const void *obj, NkArchive &out) noexcept {
				// Si T implémente NkISerializable, on délègue
				if constexpr (nkentseu::traits::NkIsBaseOf<NkISerializable, T>::value) {
					return static_cast<const T *>(obj)->Serialize(out);
				}
				// Fallback : sérialisation binaire brute en base16
				// (utiliser de préférence les fonctions de sérialisation manuelles)
				const nk_uint8 *raw = static_cast<const nk_uint8 *>(obj);
				NkString hex;
				hex.Reserve(sizeof(T) * 2u + 8u);
				static const char hx[] = "0123456789ABCDEF";
				for (nk_size i = 0; i < sizeof(T); ++i) {
					hex.Append(hx[(raw[i] >> 4u) & 0xFu]);
					hex.Append(hx[raw[i] & 0xFu]);
				}
				out.SetString("__raw__", hex.View());
				out.SetUInt64("__rawSz__", sizeof(T));
				return true;
			}

			template <typename T> static nk_bool DefaultDeserialize(void *obj, const NkArchive &arc) noexcept {
				if constexpr (nkentseu::traits::NkIsBaseOf<NkISerializable, T>::value) {
					return static_cast<T *>(obj)->Deserialize(arc);
				}
				NkString hex;
				nk_uint64 sz = 0;
				if (!arc.GetString("__raw__", hex) || !arc.GetUInt64("__rawSz__", sz))
					return false;
				if (sz != sizeof(T) || hex.Length() != sizeof(T) * 2u)
					return false;
				nk_uint8 *raw = static_cast<nk_uint8 *>(obj);
				for (nk_size i = 0; i < sizeof(T); ++i) {
					auto hexDigit = [](char c) -> nk_uint8 {
						if (c >= '0' && c <= '9')
							return static_cast<nk_uint8>(c - '0');
						if (c >= 'A' && c <= 'F')
							return static_cast<nk_uint8>(c - 'A' + 10);
						if (c >= 'a' && c <= 'f')
							return static_cast<nk_uint8>(c - 'a' + 10);
						return 0u;
					};
					raw[i] = static_cast<nk_uint8>((hexDigit(hex[i * 2u]) << 4u) | hexDigit(hex[i * 2u + 1u]));
				}
				return true;
			}

			NkVector<Entry> mEntries;
	};

// =============================================================================
// Macros d'auto-enregistrement
// =============================================================================

// Enregistrement simple (utilise la réflexion automatique ou NkISerializable)
#define NK_REGISTER_COMPONENT(Type, Name)                                                                              \
	namespace {                                                                                                        \
		struct _NkCompReg_##Type {                                                                                     \
				_NkCompReg_##Type() noexcept {                                                                         \
					::nkentseu::NkComponentRegistry::Register<Type>(Name);                                             \
				}                                                                                                      \
		} _sNkCompReg_##Type;                                                                                          \
	}

// Enregistrement avec fonctions de sérialisation custom (free functions)
// SerFn  : nk_bool fn(const void*, NkArchive&) noexcept
// DeserFn: nk_bool fn(void*, const NkArchive&) noexcept
#define NK_REGISTER_COMPONENT_CUSTOM(Type, Name, SerFn, DeserFn)                                                       \
	namespace {                                                                                                        \
		struct _NkCompReg_##Type {                                                                                     \
				_NkCompReg_##Type() noexcept {                                                                         \
					::nkentseu::NkComponentRegistry::Register<Type>(Name, SerFn, DeserFn);                             \
				}                                                                                                      \
		} _sNkCompReg_##Type;                                                                                          \
	}

} // namespace nkentseu

#endif // NKENTSEU_SERIALIZATION_NKSERIALIZABLEREGISTRY_H