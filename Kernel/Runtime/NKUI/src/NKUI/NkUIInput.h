/**
 * @file NkUIInput.h
 * @brief Abstraction input clavier/souris/touch : platform-agnostic.
 * @design L'utilisateur remplit NkUIInputState à chaque frame depuis son
 *         propre gestionnaire d'événements (NKEvent, SDL, GLFW, Win32…).
 *         NkUI utilise les types de NKEvent (NkKey, NkMouseButton).
 *
 *         Workflow par frame :
 *           state.BeginFrame();               // remet les deltas à zéro
 *           state.SetMousePos(x, y);          // depuis l'événement platform
 *           state.SetMouseButton(0, pressed); // bouton gauche
 *           state.AddInputChar(codepoint);    // caractère tapé
 *           state.SetKey(NkKey::NK_Key_Tab, true);   // touche enfoncée
 *           ctx.Feed(state);                  // transmis au contexte UI
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKUI_NKUIINPUT_H__
#define __NKENTSEU_NKUI_NKUIINPUT_H__

/*
 * NKUI_MAINTENANCE_GUIDE
 * Responsibility: Frame input state abstraction for keyboard/mouse/text input.
 * Main data: Button/key transitions, mouse wheel, typed chars.
 * Change this file when: Input events mapping or capture semantics evolve.
 */
#include "NKUI/NkUIExport.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKEvent/NkMouseEvent.h"

namespace nkentseu {
	namespace nkui {

		// ─────────────────────────────────────────────────────────────────────────────
		//  Codes de touches : on utilise directement nkentseu::NkKey (NKEvent)
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @typedef NkKey
		 * @brief Code de touche de NKUI : le NkKey de NKEvent.
		 */
		using NkKey = nkentseu::NkKey;
		/**
		 * @typedef NkMouseButton
		 * @brief Bouton de souris de NKUI : le NkMouseButton de NKEvent.
		 */
		using NkMouseButton = nkentseu::NkMouseButton;

		// ─────────────────────────────────────────────────────────────────────────────
		//  État input d'une frame
		// ─────────────────────────────────────────────────────────────────────────────
		/**
		 * @struct NkUIInputState
		 * @brief L'état des entrées d'une image (souris, clavier, texte tapé, toucher, delta de temps), rempli par
		 *       l'application depuis ses événements puis lu par NkUIContext::BeginFrame.
		 */
		struct NKUI_API NkUIInputState {
				/// @brief Souris
				NkVec2 mousePos = {};
				NkVec2 mousePosLast = {}; ///< position de la souris à l'image précédente
				NkVec2 mouseDelta = {}; ///< déplacement de la souris depuis l'image précédente
				float32 mouseWheel = 0.f; ///< crans de molette verticale de l'image
				float32 mouseWheelH = 0.f; ///< crans de molette horizontale de l'image
				bool mouseDown[5] = {};	   ///< boutons 0-4
				bool mouseClicked[5] = {}; ///< click cette frame
				bool mouseReleased[5] = {}; ///< bouton relâché pendant cette image
				bool mouseDblClick[5] = {}; ///< double clic pendant cette image
				float32 mouseDownDuration[5] = {}; ///< durée d'appui de chaque bouton, en secondes

				/// @brief Clavier
				bool keyDown[static_cast<int32>(NkKey::NK_Key_Max)] = {};
				bool keyPressed[static_cast<int32>(NkKey::NK_Key_Max)] = {}; ///< touche enfoncée pendant cette image
				bool keyReleased[static_cast<int32>(NkKey::NK_Key_Max)] = {}; ///< touche relâchée pendant cette image
				bool ctrl = false, shift = false, alt = false; ///< touches Ctrl, Maj et Alt tenues

				/// @brief Texte saisi (codepoints UTF-32)
				uint32 inputChars[32] = {};
				int32 numInputChars = 0; ///< nombre de caractères saisis pendant cette image

				// Touch (mobile/tablette)
				/**
				 * @struct Touch
				 * @brief Un point de contact tactile : position en pixels et appui en cours.
				 */
				struct Touch {
						NkVec2 pos; ///< position du contact, en pixels
						bool down; ///< le contact est appuyé
				};

				Touch touches[10] = {}; ///< les contacts tactiles
				int32 numTouches = 0; ///< nombre de contacts tactiles

				// Delta temps
				float32 dt = 0.016f; ///< secondes depuis la dernière frame

				// ── Méthodes helper ──────────────────────────────────────────────────────
				/**
				 * @fn BeginFrame
				 * @brief Ouvre une image : calcule mouseDelta, puis remet à zéro les fronts (clics, relâchements,
				 *       doubles clics, touches pressées ou relâchées), les caractères tapés et la molette. À appeler
				 *       AVANT d'injecter les événements de l'image.
				 */
				void BeginFrame() noexcept {
					mouseDelta = {mousePos.x - mousePosLast.x, mousePos.y - mousePosLast.y};
					for (int32 i = 0; i < 5; ++i) {
						mouseClicked[i] = false;
						mouseReleased[i] = false;
						mouseDblClick[i] = false;
					}
					for (int32 i = 0; i < (int32)NkKey::NK_Key_Max; ++i) {
						keyPressed[i] = false;
						keyReleased[i] = false;
					}
					numInputChars = 0;
					mouseWheel = 0.f;
					mouseWheelH = 0.f;
				}

				/**
				 * @fn SetMousePos
				 * @brief Pose la position du pointeur ; l'ancienne passe dans mousePosLast.
				 * @param x Abscisse du pointeur en pixels.
				 * @param y Ordonnée du pointeur en pixels (vers le bas).
				 */
				void SetMousePos(float32 x, float32 y) noexcept {
					mousePosLast = mousePos;
					mousePos = {x, y};
					mouseDelta = {x - mousePosLast.x, y - mousePosLast.y};
				}

				/**
				 * @fn SetMouseButton
				 * @brief Pose l'état d'un bouton de souris et en déduit le front de l'image.
				 * @param btn Indice du bouton, de 0 à 4 (0 = gauche) ; hors bornes, l'appel est ignoré.
				 * @param down Vrai à l'appui, faux au relâchement ; un changement d'état lève mouseClicked ou
				 *            mouseReleased pour l'image.
				 */
				void SetMouseButton(int32 btn, bool down) noexcept {
					if (btn < 0 || btn >= 5)
						return;
					if (down && !mouseDown[btn])
						mouseClicked[btn] = true;
					if (!down && mouseDown[btn])
						mouseReleased[btn] = true;
					mouseDown[btn] = down;
				}

				/**
				 * @fn AddMouseWheel
				 * @brief Ajoute des crans de molette.
				 * @param dy Crans de molette verticale à ajouter (cumulés jusqu'au prochain BeginFrame).
				 * @param dx Crans de molette horizontale à ajouter.
				 */
				void AddMouseWheel(float32 dy, float32 dx = 0) noexcept {
					mouseWheel += dy;
					mouseWheelH += dx;
				}

				/**
				 * @fn SetKey
				 * @brief Pose l'état d'une touche et en déduit le front de l'image.
				 * @param key La touche ; NkKey::NK_Key_Unknown (0) et les valeurs hors bornes sont ignorées.
				 * @param down Vrai à l'appui, faux au relâchement ; un changement lève keyPressed ou keyReleased, et
				 *            Ctrl, Maj, Alt (gauche ou droite) tiennent ctrl, shift, alt à jour.
				 */
				void SetKey(NkKey key, bool down) noexcept {
					const int32 k = static_cast<int32>(key);
					if (k <= 0 || k >= (int32)NkKey::NK_Key_Max)
						return;
					if (down && !keyDown[k])
						keyPressed[k] = true;
					if (!down && keyDown[k])
						keyReleased[k] = true;
					keyDown[k] = down;
					if (key == NkKey::NK_Key_Left_Ctrl || key == NkKey::NK_Key_Right_Ctrl)
						ctrl = down;
					if (key == NkKey::NK_Key_Left_Shift || key == NkKey::NK_Key_Right_Shift)
						shift = down;
					if (key == NkKey::NK_Key_Left_Alt || key == NkKey::NK_Key_Right_Alt)
						alt = down;
				}

				/**
				 * @fn AddInputChar
				 * @brief Ajoute un caractère tapé (pour les champs de texte).
				 * @param c Point de code UTF-32 du caractère tapé ; au-delà de 32 caractères dans l'image, il est
				 *         perdu.
				 */
				void AddInputChar(uint32 c) noexcept {
					if (numInputChars < 32)
						inputChars[numInputChars++] = c;
				}

				/**
				 * @fn IsKeyDown
				 * @brief Dit si une touche est tenue.
				 * @param k La touche.
				 * @return Vrai tant que la touche est tenue.
				 */
				bool IsKeyDown(NkKey k) const noexcept {
					return keyDown[static_cast<int32>(k)];
				}

				/**
				 * @fn IsKeyPressed
				 * @brief Dit si une touche vient d'être enfoncée.
				 * @param k La touche.
				 * @return Vrai seulement dans l'image où la touche vient d'être enfoncée.
				 */
				bool IsKeyPressed(NkKey k) const noexcept {
					return keyPressed[static_cast<int32>(k)];
				}

				/**
				 * @fn IsMouseDown
				 * @brief Dit si un bouton de souris est tenu.
				 * @param b Indice du bouton (0 = gauche).
				 * @return Vrai tant que le bouton est tenu ; faux si b vaut 5 ou plus.
				 */
				bool IsMouseDown(int32 b = 0) const noexcept {
					return b < 5 && mouseDown[b];
				}

				/**
				 * @fn IsMouseClicked
				 * @brief Dit si un bouton de souris vient d'être enfoncé (un clic).
				 * @param b Indice du bouton (0 = gauche).
				 * @return Vrai seulement dans l'image où le bouton vient d'être enfoncé.
				 */
				bool IsMouseClicked(int32 b = 0) const noexcept {
					return b < 5 && mouseClicked[b];
				}

				/**
				 * @fn IsMouseReleased
				 * @brief Dit si un bouton de souris vient d'être relâché.
				 * @param b Indice du bouton (0 = gauche).
				 * @return Vrai seulement dans l'image où le bouton vient d'être relâché.
				 */
				bool IsMouseReleased(int32 b = 0) const noexcept {
					return b < 5 && mouseReleased[b];
				}
		};
	} // namespace nkui
} // namespace nkentseu

#endif // __NKENTSEU_NKUI_NKUIINPUT_H__
