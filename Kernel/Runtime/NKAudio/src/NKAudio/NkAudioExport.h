// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKAudio/NkAudioExport.h — Shim de compatibilité (DEPRECATED)
// -----------------------------------------------------------------------------
// Ce fichier existe uniquement pour ne pas casser le code historique qui
// incluait NkAudioExport.h. La vraie API publique est dans NkAudioApi.h.
//
// Nouveau code : utiliser DIRECTEMENT NkAudioApi.h.
// =============================================================================

#pragma once

#ifndef NKENTSEU_AUDIO_NKAUDIOEXPORT_H
#define NKENTSEU_AUDIO_NKAUDIOEXPORT_H

/**
 * @file NkAudioExport.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Ancien nom de l'en-tête d'export, gardé pour le code qui l'inclut encore : il inclut seulement NkAudioApi.h.
 * @ingroup AudioModule
 * @note Le code neuf inclut NkAudioApi.h directement.
 */

#include "NKAudio/NkAudioApi.h"

#endif // NKENTSEU_AUDIO_NKAUDIOEXPORT_H
