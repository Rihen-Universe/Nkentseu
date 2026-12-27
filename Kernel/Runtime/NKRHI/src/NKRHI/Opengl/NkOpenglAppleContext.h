#pragma once
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NkOpenglContexteApple.h — CONTEXTE NSOPENGL 4.1 CORE POUR LE DEVICE GL
//
// Le device GL est du C++ pur ; NSOpenGLContext est de l'Objective-C. Ces
// fonctions (NkOpenglContexteApple.mm, macOS seulement) font le pont avec des
// handles opaques : le contexte et son format de pixel, RETENUS (CFBridgingRetain)
// jusqu'a NkGLAppleDetruire. Meme modele que NKCanvas (NkOpenGLContextMacOS.mm).
// =============================================================================
/**
 * @file NkOpenglContexteApple.h
 * @brief Le pont C++ vers NSOpenGLContext (OpenGL 4.1 core) pour le périphérique OpenGL sous macOS.
 * @note Implanté dans NkOpenglContexteApple.mm, macOS seulement. Les poignées sont opaques et retenues
 *       jusqu'à NkGLAppleDetruire. Fil : celui du contexte GL.
 * @ingroup RHIModule
 */

namespace nkentseu {

	// Cree un contexte 4.1 core, l'attache a `vue` (NSView*, peut etre nul : rendu
	// hors ecran seulement) et le rend courant. Faux si aucun format n'est accorde.
	/**
	 * @fn NkGLAppleCreerContexte
	 * @brief Crée un contexte OpenGL 4.1 core, l'attache à une vue et le rend courant.
	 * @param vue Une NSView* ; nulle : rendu hors écran seulement.
	 * @param vsync Vrai pour synchroniser la présentation sur l'écran.
	 * @param contexte Reçoit le contexte (opaque, retenu).
	 * @param formatPixel Reçoit son format de pixel (opaque, retenu).
	 * @return Faux si aucun format n'est accordé.
	 */
	bool NkGLAppleCreerContexte(void *vue, bool vsync, void *&contexte, void *&formatPixel);

	// [contexte flushBuffer] : presente le tampon arriere.
	/**
	 * @fn NkGLApplePresenter
	 * @brief Présente le tampon arrière ([contexte flushBuffer]).
	 * @param contexte Le contexte rendu par NkGLAppleCreerContexte.
	 */
	void NkGLApplePresenter(void *contexte);

	// [contexte update] : apres un redimensionnement de la vue.
	/**
	 * @fn NkGLAppleMettreAJour
	 * @brief Met le contexte à jour après un redimensionnement de la vue ([contexte update]).
	 * @param contexte Le contexte.
	 */
	void NkGLAppleMettreAJour(void *contexte);

	// Detache, libere, remet les handles a nul.
	/**
	 * @fn NkGLAppleDetruire
	 * @brief Détache et libère le contexte et son format, puis remet les deux poignées à nul.
	 * @param contexte Le contexte.
	 * @param formatPixel Son format de pixel.
	 */
	void NkGLAppleDetruire(void *&contexte, void *&formatPixel);

} // namespace nkentseu
