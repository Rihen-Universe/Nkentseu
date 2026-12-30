/**
 * @file NkAudioBus.h
 * @brief Audio Bus hierarchique (Master -> SFX/Music/Voice/UI -> voix).
 * @description Architecture style FMOD/Wwise : les voix sont routees vers des buses
 *              hierarchiques permettant :
 *               - Volume independant par groupe (musique, SFX, voix, UI)
 *               - Effets DSP par bus (reverb sur SFX, EQ sur musique, etc.)
 *               - Sidechain/ducking (musique baissee pendant dialogue)
 *               - Mute/solo par bus
 * @hierarchie NkAudioEngine
 *             └── BusMaster              (root, volume final, master effects)
 *                   ├── BusMusic         (musique de fond)
 *                   ├── BusSFX           (effets sonores - default pour voices)
 *                   ├── BusVoice         (dialogues / voix-off)
 *                   └── BusUI            (interface)
 * @multiplatform 100% C++17 standard. Aucune dependance OS.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NK_NKAUDIO_SRC_NKAUDIO_NKAUDIOBUS_H_INCLUDED
#define NK_NKAUDIO_SRC_NKAUDIO_NKAUDIOBUS_H_INCLUDED

#include "NKAudio/NkAudio.h"
#include "NKMemory/NkAllocator.h"
#include "NKCore/NkAtomic.h"

namespace nkentseu {
	namespace audio {

		// Forward decl
		class NkAudioBus;

		/**
		 * @class NkAudioBus
		 * @brief Bus audio hierarchique.
		 *
		 * Un bus represente un point de routage : les voix sont assignees
		 * a un bus, les buses peuvent etre groupes via parent/children.
		 * Le volume effectif d'une voix = volume_voix * volume_bus *
		 * volume_bus_parent * ... * volume_master.
		 * @ingroup AudioCore
		 */
		class NKENTSEU_AUDIO_API NkAudioBus {
			public:
				static constexpr int32 MAX_EFFECTS = 8;	  ///< Effets par bus
				static constexpr int32 MAX_CHILDREN = 16; ///< Sous-buses par parent
				static constexpr int32 MAX_NAME_LEN = 32; ///< Longueur max nom

				/// @brief Construit un bus nommé, rattaché à un parent.
				/// @param name Nom du bus, copié et tronqué s'il est trop long ; nullptr vaut « Unnamed ».
				/// @param parent Bus parent ; nullptr pour le bus racine.
				NkAudioBus(const char *name, NkAudioBus *parent = nullptr) noexcept;
				/// @brief Détruit le bus ; ses enfants ne sont pas détruits ici (ils appartiennent à NkAudioEngine).
				~NkAudioBus() noexcept;

				/// @brief Copie interdite : un bus est désigné par son adresse dans la hiérarchie.
				NkAudioBus(const NkAudioBus &) = delete;
				/// @brief Affectation interdite, pour la même raison.
				NkAudioBus &operator=(const NkAudioBus &) = delete;

				// ── Identite & hierarchie ────────────────────────────────────

				/**
				 * @fn GetName
				 * @brief Nom du bus, tel que donné au constructeur (tronqué à MAX_NAME_LEN - 1 caractères).
				 * @return Le nom, chaîne C possédée par le bus ; « Unnamed » si le constructeur a reçu nullptr.
				 */
				const char *GetName() const noexcept {
					return mName;
				}

				/**
				 * @fn GetParent
				 * @brief Bus parent dans la hiérarchie.
				 * @return Le parent, ou nullptr pour la racine (Master).
				 */
				NkAudioBus *GetParent() const noexcept {
					return mParent;
				}

				/**
				 * @fn GetChildCount
				 * @brief Nombre de sous-bus attachés à ce bus.
				 * @return Le nombre d'enfants, au plus MAX_CHILDREN.
				 */
				int32 GetChildCount() const noexcept {
					return mChildCount;
				}

				/**
				 * @fn GetChild
				 * @brief Donne un sous-bus par son rang.
				 * @param idx Rang de l'enfant, de 0 à GetChildCount() - 1.
				 * @return L'enfant, ou nullptr si idx est hors bornes.
				 */
				NkAudioBus *GetChild(int32 idx) const noexcept;

				/**
				 * @fn FindDescendant
				 * @brief Cherche un bus descendant (recherche recursive par nom).
				 * @param name Nom cherché, comparé exactement ; le bus lui-même n'est pas examiné.
				 * @return Le premier descendant de ce nom (en profondeur d'abord), ou nullptr.
				 */
				NkAudioBus *FindDescendant(const char *name) noexcept;

				// ── Volume & etat ────────────────────────────────────────────

				/**
				 * @fn SetVolume
				 * @brief Règle le volume propre du bus.
				 * @param volume Gain linéaire (1.0 : inchangé) ; une valeur négative est ramenée à 0.
				 */
				void SetVolume(float32 volume) noexcept;

				/**
				 * @fn GetVolume
				 * @brief Volume propre du bus, sans les parents.
				 * @return Le gain linéaire donné à SetVolume() (1.0 par défaut).
				 */
				float32 GetVolume() const noexcept {
					return mVolume;
				}

				/**
				 * @fn GetEffectiveVolume
				 * @brief Volume effectif = volume_local * volume_parent (recursif).
				 * @return Le gain linéaire appliqué aux voix de ce bus : 0 si ce bus ou un parent est muet, multiplié
				 *         par (1 - quantité de ducking) quand le bus source du sidechain a une voix active.
				 */
				float32 GetEffectiveVolume() const noexcept;

				/**
				 * @fn SetMute
				 * @brief Rend le bus muet (et, par le volume effectif, tous ses descendants), ou lui rend le son.
				 * @param mute true : muet.
				 */
				void SetMute(bool mute) noexcept {
					mMuted = mute;
				}

				/**
				 * @fn IsMuted
				 * @brief Dit si ce bus lui-même est muet (sans regarder les parents).
				 * @return true si SetMute(true) est en vigueur.
				 */
				bool IsMuted() const noexcept {
					return mMuted;
				}

				/**
				 * @fn SetSolo
				 * @brief Marque le bus « solo ».
				 * @param solo true : solo.
				 * @note Le drapeau est seulement mémorisé : ni le moteur ni le volume effectif ne le lisent encore.
				 */
				void SetSolo(bool solo) noexcept {
					mSoloed = solo;
				}

				/**
				 * @fn IsSoloed
				 * @brief Dit si le bus est marqué « solo ».
				 * @return La valeur donnée à SetSolo().
				 */
				bool IsSoloed() const noexcept {
					return mSoloed;
				}

				// ── Effets DSP ───────────────────────────────────────────────

				/**
				 * @fn AddEffect
				 * @brief Ajoute un effet a la chaine du bus.
				 * @return true si succes, false si chaine pleine (MAX_EFFECTS).
				 * @param effect Effet ajouté en fin de chaîne ; il reste à l'appelant, le bus ne le détruit pas.
				 * nullptr est refusé.
				 */
				bool AddEffect(NkIAudioEffect *effect) noexcept;
				/**
				 * @fn RemoveEffect
				 * @brief Retire un effet de la chaîne (les suivants remontent d'un rang) ; sans effet s'il n'y est pas.
				 * @param effect Effet à retirer ; il n'est pas détruit.
				 */
				void RemoveEffect(NkIAudioEffect *effect) noexcept;
				/**
				 * @fn ClearEffects
				 * @brief Vide la chaîne d'effets, sans détruire les effets.
				 */
				void ClearEffects() noexcept;

				/**
				 * @fn GetEffectCount
				 * @brief Nombre d'effets dans la chaîne du bus.
				 * @return Le nombre d'effets, au plus MAX_EFFECTS.
				 */
				int32 GetEffectCount() const noexcept {
					return mEffectCount;
				}

				// ── Sidechain (ducking) ──────────────────────────────────────

				/**
				 * @fn SetSidechainFromBus
				 * @brief Active le ducking : ce bus est attenue quand le bus source
				 *        joue. Typique : musique ducks pendant dialogue.
				 *
				 * @param sourceBus  Bus source declencheur (e.g. "Voice")
				 * @param amount     Force du ducking [0..1] (1 = silence quand actif)
				 * @param threshold  Niveau RMS du source au-dessus duquel ducker
				 * @note Le seuil est seulement mémorisé : aujourd'hui le ducking se déclenche dès que le bus source a
				 * une voix active (HasActiveVoice()), quel que soit son niveau.
				 */
				void SetSidechainFromBus(NkAudioBus *sourceBus, float32 amount = 0.7f,
										 float32 threshold = 0.05f) noexcept;
				/**
				 * @fn ClearSidechain
				 * @brief Coupe le ducking : le volume effectif ne dépend plus d'un bus source.
				 */
				void ClearSidechain() noexcept;

				/**
				 * @fn GetSidechainSource
				 * @brief Bus source du ducking.
				 * @return Le bus source, ou nullptr sans ducking.
				 */
				NkAudioBus *GetSidechainSource() const noexcept {
					return mSidechainSrc;
				}

				// ── Internal (utilise par NkAudioEngine) ───────────────────────

				/**
				 * @fn ProcessChain
				 * @brief Applique au tampon la chaîne d'effets du bus, puis son volume effectif (prévu pour le fil
				 *        audio, qui ne l'appelle pas encore).
				 * @param outBuf   Tampon entrelacé, traité sur place : les effets de la chaîne, puis le volume effectif
				 * ; mis à zéro si le bus est muet.
				 * @param frames   Nombre de trames du tampon.
				 * @param channels Nombre de canaux entrelacés.
				 * @note Le moteur n'appelle pas encore cette fonction : il applique seulement GetEffectiveVolume() à
				 *       chaque voix. Les effets d'un bus ne s'entendent donc pas encore.
				 */
				void ProcessChain(float32 *outBuf, int32 frames, int32 channels) noexcept;

				/**
				 * @fn AttachChild
				 * @brief Ajout enfant (appele par GetOrCreateBus).
				 * @param child Sous-bus à attacher ; le parent ne le possède pas.
				 * @return false si child est nul ou si MAX_CHILDREN enfants sont déjà attachés ; true sinon.
				 */
				bool AttachChild(NkAudioBus *child) noexcept;

				/**
				 * @fn IncrementActiveVoices
				 * @brief Compteur de voix actives sur ce bus (gere par NkAudioEngine).
				 * Utilise par le sidechain pour detecter quand le bus joue.
				 */
				void IncrementActiveVoices() noexcept;
				/**
				 * @fn DecrementActiveVoices
				 * @brief Retire une voix active du compteur, sans descendre sous zéro (sûr depuis le fil audio).
				 */
				void DecrementActiveVoices() noexcept;
				/**
				 * @fn GetActiveVoiceCount
				 * @brief Nombre de voix qui jouent sur ce bus.
				 * @return Le compteur tenu par le moteur (lecture atomique).
				 */
				int32 GetActiveVoiceCount() const noexcept;

				/**
				 * @fn HasActiveVoice
				 * @brief Dit si au moins une voix joue sur ce bus (ce que lit le ducking des autres bus).
				 * @return true si GetActiveVoiceCount() est positif.
				 */
				bool HasActiveVoice() const noexcept {
					return GetActiveVoiceCount() > 0;
				}

			private:
				char mName[MAX_NAME_LEN];
				NkAudioBus *mParent = nullptr;
				NkAudioBus *mChildren[MAX_CHILDREN] = {};
				int32 mChildCount = 0;

				float32 mVolume = 1.0f;
				bool mMuted = false;
				bool mSoloed = false;

				NkIAudioEffect *mEffects[MAX_EFFECTS] = {};
				int32 mEffectCount = 0;

				NkAudioBus *mSidechainSrc = nullptr;
				float32 mSidechainAmt = 0.7f;
				float32 mSidechainThr = 0.05f;

				// Tracking voix actives pour sidechain (atomique pour thread audio).
				NkAtomic<int32> mActiveVoiceCount;
		};

	} // namespace audio
} // namespace nkentseu

#endif // NK_NKAUDIO_SRC_NKAUDIO_NKAUDIOBUS_H_INCLUDED
