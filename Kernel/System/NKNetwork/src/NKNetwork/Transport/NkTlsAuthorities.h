// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkTlsAuthorities.h
//
// (23/12/2026) Les autorités de certification du système que lit le moteur mbed-TLS de NkTlsClient
// (hors Windows : Linux, Android ; NKNetwork construit avec NK_ENABLE_TLS=1). Sous Windows, Schannel lit le magasin du
// système : rien ici ne le concerne.
//
// ANDROID 14 ET PLUS : Conscrypt (le TLS d'Android) est un module APEX que Google Play met à jour ; ses autorités À
// JOUR vivent dans /apex/com.android.conscrypt/cacerts. /system/etc/security/cacerts reste, figé à la version du
// téléphone (une autorité retirée y resterait, une nouvelle n'y entre pas). NkTlsClient essaie donc l'APEX D'ABORD,
// puis /system (avant Android 14, seul /system existe). Le premier dossier qui donne au moins une autorité l'emporte.
//
// Format d'un dossier d'Android : un certificat par fichier, nommé par l'empreinte du sujet (« 5ed36f99.0 »), le texte
// d'openssl puis le bloc PEM. mbed-TLS (mbedtls_x509_crt_parse_path) saute le texte et lit le PEM.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKNETWORK_NKTLSAUTHORITIES_H__
#define __NKENTSEU_NKNETWORK_NKTLSAUTHORITIES_H__

#include "NKNetwork/NkNetworkApi.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace net {

		/**
		 * @fn NkTlsAndroidAuthorityFolders
		 * @brief Les dossiers d'autorités d'Android, dans l'ordre où NkTlsClient (mbed-TLS) les essaie, après les
		 * fichiers de Linux (« /etc/ssl/certs/ca-certificates.crt »...) : l'APEX de Conscrypt, puis /system.
		 * @param count Reçoit le nombre de dossiers.
		 * @return Le tableau des chemins (statique, jamais nul).
		 */
		NKENTSEU_NETWORK_API const char *const *NkTlsAndroidAuthorityFolders(usize &count) noexcept;

		/**
		 * @fn NkTlsAuthoritiesInFolder
		 * @brief Le nombre d'autorités que mbed-TLS lit dans `dossier` (le format d'Android, ou un PEM par fichier),
		 * par la même fonction que NkTlsClient. Aucun réseau.
		 * @param folder Le dossier lu (nul : 0).
		 * @return Le nombre de certificats lus ; 0 si aucun (dossier absent, vide, illisible) ; -1 si le moteur
		 * mbed-TLS n'est pas compilé ici (Windows : Schannel ; ou NKNetwork construit sans NK_ENABLE_TLS).
		 */
		NKENTSEU_NETWORK_API int32 NkTlsAuthoritiesInFolder(const char *folder) noexcept;

	} // namespace net
} // namespace nkentseu

#endif // __NKENTSEU_NKNETWORK_NKTLSAUTHORITIES_H__
