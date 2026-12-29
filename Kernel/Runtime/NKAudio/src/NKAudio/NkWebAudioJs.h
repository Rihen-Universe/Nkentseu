#pragma once

/**
 * @file NkWebAudioJs.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le JavaScript du dorsal audio Web (Emscripten) : l'AudioContext, le ScriptProcessor et la relance du
 *        contexte au premier geste de l'utilisateur.
 * @ingroup AudioBackends
 * @note Inclus une seule fois, par NkAudioBackends.cpp (et par le banc tools/webaudio/test_webaudio.cpp).
 */

// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// NkWebAudioJs.h
// -----------------------------------------------------------------------------
// Le JavaScript du dorsal audio Web (Emscripten) : l'AudioContext, le ScriptProcessor, et SURTOUT le deblocage
// par un geste de l'utilisateur.
//
// LE DEFAUT (08/11, « il se pourrait que le web ait des problemes avec l'audio ») : le contexte etait cree au demarrage
// du programme, donc SANS geste de l'utilisateur. La regle de lecture automatique des navigateurs (Chrome, Edge,
// Firefox, Safari, l'apercu WebView2 de NKCode) le laisse alors en etat « suspended » ; `resume()` appele hors d'un
// geste ne debloque rien, et le code ne rappelait `resume()` qu'a Init et Start -- jamais au premier clic ou a la
// premiere touche. Resultat : une page Web silencieuse, sans la moindre erreur. Mesure : tools/banc_webaudio.sh.
//
// LE GESTE : tant que le contexte n'est pas « running », chaque geste (clic, touche, toucher) rappelle `resume()` ; le
// dernier ecouteur disparait quand le contexte tourne.
// Contre-epreuve du banc : -DNK_WEBAUDIO_MUTATION_NO_UNLOCK retire l'ecoute des gestes (l'ancien comportement).
//
// Inclus UNE fois par NkAudioBackends.cpp (et par le banc tools/webaudio/test_webaudio.cpp).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

#include <emscripten/emscripten.h>
#include <emscripten/em_js.h>

#ifdef NK_WEBAUDIO_MUTATION_NO_UNLOCK
#define NK_WEBAUDIO_UNLOCK 0
#else
#define NK_WEBAUDIO_UNLOCK 1
#endif

// Cree ou reutilise l'AudioContext global (Chrome en limite le nombre) + le ScriptProcessor, et cable le callback C.
// unlock : 1 en production ; 0 seulement pour la contre-epreuve du banc.
/**
 * @fn NkWebAudio_JSInit
 * @brief Crée ou réutilise l'AudioContext de la page, branche un ScriptProcessor qui appelle
 *        _NkWebAudioFillBuffer à chaque bloc, et attend le premier geste si le navigateur bloque le son.
 * @param sampleRate Taux demandé au contexte, en Hz (pris seulement à sa création).
 * @param channels   Nombre de canaux de sortie.
 * @param bufferSize Taille de bloc souhaitée, en trames ; ramenée entre 256 et 16384 puis à la puissance de 2
 *                   supérieure.
 * @param unlock     1 : écouter les gestes (clic, touche, toucher) pour relancer le contexte ; 0 : seulement pour
 *                   la contre-épreuve du banc.
 * @return Le taux réel du contexte en Hz, ou 0 si le navigateur n'a pas d'AudioContext.
 */
// clang-format off
EM_JS(int, NkWebAudio_JSInit, (int sampleRate, int channels, int bufferSize, int unlock), {
	if (!window.NkAudioCtx) {
		var Ctx = window.AudioContext || window.webkitAudioContext;
		if (!Ctx)
			return 0;
		window.NkAudioCtx = new Ctx({sampleRate : sampleRate});
	}
	var ctx = window.NkAudioCtx;
	// Le contexte cree hors geste est « suspended » : on essaie (reussit si la page a deja eu un geste) ...
	if (ctx.state === 'suspended')
		ctx.resume();
	// ... et sinon on attend le PREMIER geste. Seuls certains evenements comptent comme une activation de la page
	// (clic, fin de toucher, touche) : on ecoute tous les gestes et on s'arrete des que le contexte tourne.
	if (unlock && ctx.state !== 'running' && !window.NkAudioUnlock) {
		var gestures = [ 'pointerdown', 'pointerup', 'mousedown', 'mouseup', 'click', 'touchstart', 'touchend', 'keydown', 'keyup' ];
		var removeListeners = function() {
			for (var i = 0; i < gestures.length; ++i)
				window.removeEventListener(gestures[i], tryResume, true);
			window.NkAudioUnlock = null;
		};
		var tryResume = function() {
			if (window.NkAudioCtx.state === 'running') {
				removeListeners();
				return;
			}
			var p = window.NkAudioCtx.resume();
			if (p && p.then)
				p.then(function() {
					if (window.NkAudioCtx.state === 'running')
						removeListeners();
				}, function() {});
		};
		window.NkAudioUnlock = tryResume;
		for (var i = 0; i < gestures.length; ++i)
			window.addEventListener(gestures[i], tryResume, true);
	}
	// bufferSize : puissance de 2 entre 256 et 16384.
	var bs = bufferSize;
	if (bs < 256)
		bs = 256;
	if (bs > 16384)
		bs = 16384;
	bs = Math.pow(2, Math.ceil(Math.log2(bs)));
	var node = ctx.createScriptProcessor(bs, 0, channels);
	// Tampon entrelace alloue cote C.
	var heapPtr = _malloc(bs * channels * 4);
	window.NkAudioHeapPtr = heapPtr;
	window.NkAudioHeapSize = bs * channels;
	window.NkAudioFrames = 0; // les trames reellement demandees par le navigateur (le temoin du banc)
	node.onaudioprocess = function(e) {
		window.NkAudioFrames++;
		Module._NkWebAudioFillBuffer(bs, heapPtr);
		var floatPtr = heapPtr >> 2;
		for (var c = 0; c < channels; ++c) {
			var out = e.outputBuffer.getChannelData(c);
			for (var i = 0; i < bs; ++i) {
				out[i] = HEAPF32[floatPtr + i * channels + c];
			}
		}
	};
	node.connect(ctx.destination);
	window.NkAudioNode = node;
	return ctx.sampleRate; // le taux reel
});
// clang-format on

/**
 * @fn NkWebAudio_JSShutdown
 * @brief Débranche le ScriptProcessor et libère le tampon alloué côté C ; le contexte reste, pour être réutilisé.
 * @return Rien.
 */
// clang-format off
EM_JS(void, NkWebAudio_JSShutdown, (), {
	if (window.NkAudioNode) {
		window.NkAudioNode.disconnect();
		window.NkAudioNode.onaudioprocess = null;
		window.NkAudioNode = null;
	}
	if (window.NkAudioHeapPtr) {
		_free(window.NkAudioHeapPtr);
		window.NkAudioHeapPtr = 0;
	}
});
// clang-format on

/**
 * @fn NkWebAudio_JSResume
 * @brief Relance le contexte s'il est suspendu (sans effet s'il tourne déjà ou n'existe pas).
 * @return Rien.
 */
// clang-format off
EM_JS(void, NkWebAudio_JSResume, (), {
	if (window.NkAudioCtx && window.NkAudioCtx.state === 'suspended') {
		window.NkAudioCtx.resume();
	}
});
// clang-format on

/**
 * @fn NkWebAudio_JSSuspend
 * @brief Suspend le contexte s'il tourne (sans effet sinon).
 * @return Rien.
 */
// clang-format off
EM_JS(void, NkWebAudio_JSSuspend, (), {
	if (window.NkAudioCtx && window.NkAudioCtx.state === 'running') {
		window.NkAudioCtx.suspend();
	}
});
// clang-format on
