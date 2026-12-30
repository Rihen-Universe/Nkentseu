#pragma once

#ifndef __NKENTSEU_NKRHI_NKOPENGLAPPLECONTEXT_H__
#define __NKENTSEU_NKRHI_NKOPENGLAPPLECONTEXT_H__

// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkOpenglAppleContext.h — CONTEXTE NSOPENGL 4.1 CORE POUR LE DEVICE GL
//
// Le device GL est du C++ pur ; NSOpenGLContext est de l'Objective-C. Ces
// fonctions (NkOpenglAppleContext.mm, macOS seulement) font le pont avec des
// handles opaques : le contexte et son format de pixel, RETENUS (CFBridgingRetain)
// jusqu'a NkGLAppleDestroy. Meme modele que NKCanvas (NkOpenGLContextMacOS.mm).
// =============================================================================
/**
 * @file NkOpenglAppleContext.h
 * @brief Le pont C++ vers NSOpenGLContext (OpenGL 4.1 core) pour le périphérique OpenGL sous macOS.
 * @note Implanté dans NkOpenglAppleContext.mm, macOS seulement. Les poignées sont opaques et retenues
 *       jusqu'à NkGLAppleDestroy. Fil : celui du contexte GL.
 * @ingroup RHIModule
 */

namespace nkentseu {

	// Cree un contexte 4.1 core, l'attache a `vue` (NSView*, peut etre nul : rendu
	// hors ecran seulement) et le rend courant. Faux si aucun format n'est accorde.
	/**
	 * @fn NkGLAppleCreateContext
	 * @brief Crée un contexte OpenGL 4.1 core, l'attache à une vue et le rend courant.
	 * @param view Une NSView* ; nulle : rendu hors écran seulement.
	 * @param vsync Vrai pour synchroniser la présentation sur l'écran.
	 * @param context Reçoit le contexte (opaque, retenu).
	 * @param formatPixel Reçoit son format de pixel (opaque, retenu).
	 * @return Faux si aucun format n'est accordé.
	 */
	bool NkGLAppleCreateContext(void *view, bool vsync, void *&context, void *&formatPixel);

	// [contexte flushBuffer] : presente le tampon arriere.
	/**
	 * @fn NkGLApplePresenter
	 * @brief Présente le tampon arrière ([contexte flushBuffer]).
	 * @param context Le contexte rendu par NkGLAppleCreateContext.
	 */
	void NkGLApplePresenter(void *context);

	// [contexte update] : apres un redimensionnement de la vue.
	/**
	 * @fn NkGLAppleUpdate
	 * @brief Met le contexte à jour après un redimensionnement de la vue ([contexte update]).
	 * @param context Le contexte.
	 */
	void NkGLAppleUpdate(void *context);

	// Detache, libere, remet les handles a nul.
	/**
	 * @fn NkGLAppleDestroy
	 * @brief Détache et libère le contexte et son format, puis remet les deux poignées à nul.
	 * @param context Le contexte.
	 * @param formatPixel Son format de pixel.
	 */
	void NkGLAppleDestroy(void *&context, void *&formatPixel);

} // namespace nkentseu

#endif // __NKENTSEU_NKRHI_NKOPENGLAPPLECONTEXT_H__
