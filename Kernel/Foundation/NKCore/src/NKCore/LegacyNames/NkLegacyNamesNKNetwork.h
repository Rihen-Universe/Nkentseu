/**
 * @file NkLegacyNamesNKNetwork.h
 * @brief Les anciens noms publics du module NKNetwork, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKNETWORK_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKNETWORK_H__

#define NK_CLIENT_RPC NK_RPCType_Client_Rpc
#define NK_CONNECTION_DISCONNECTED NK_ConnectionState_Disconnected
#define NK_CONNECTION_DISCONNECTING NK_ConnectionState_Disconnecting
#define NK_CONNECTION_SYN_RECEIVED NK_ConnectionState_Syn_Received
#define NK_CONNECTION_SYN_SENT NK_ConnectionState_Syn_Sent
#define NK_CONNECTION_TIMED_OUT NK_ConnectionState_Timed_Out
#define NK_Etat_Fermeture NK_LinkState_Closing
#define NK_Etat_Mort NK_LinkState_Dead
#define NK_Etat_Ouvert NK_LinkState_Open
#define NK_Etat_Ouverture NK_LinkState_Opening
#define NK_HTTP_DELETE NK_HTTPMethod_Delete
#define NK_HTTP_GET NK_HTTPMethod_Get
#define NK_HTTP_HEAD NK_HTTPMethod_Head
#define NK_HTTP_PATCH NK_HTTPMethod_Patch
#define NK_HTTP_POST NK_HTTPMethod_Post
#define NK_HTTP_PUT NK_HTTPMethod_Put
#define NK_IP_V4 NK_Family_V4
#define NK_IP_V6 NK_Family_V6
#define NK_LOBBY_CHAT_MESSAGE NK_LobbyMessageType_Chat_Message
#define NK_LOBBY_CONFIG_UPDATE NK_LobbyMessageType_Config_Update
#define NK_LOBBY_END_NOTIFICATION NK_LobbyMessageType_End_Notification
#define NK_LOBBY_JOIN_REQUEST NK_LobbyMessageType_Join_Request
#define NK_LOBBY_JOIN_RESPONSE NK_LobbyMessageType_Join_Response
#define NK_LOBBY_KICK_NOTIFICATION NK_LobbyMessageType_Kick_Notification
#define NK_LOBBY_PLAYER_INFO NK_LobbyMessageType_Player_Info
#define NK_LOBBY_READY_UPDATE NK_LobbyMessageType_Ready_Update
#define NK_LOBBY_START_REQUEST NK_LobbyMessageType_Start_Request
#define NK_MULTI_CAST_RPC NK_RPCType_Multi_Cast_Rpc
#define NK_NET_ALREADY_CONNECTED NK_NetResult_Already_Connected
#define NK_NET_AUTHORITY_CLIENT NK_NetAuthority_Client
#define NK_NET_AUTHORITY_SERVER NK_NetAuthority_Server
#define NK_NET_AUTHORITY_SHARED NK_NetAuthority_Shared
#define NK_NET_AUTH_FAILED NK_NetResult_Auth_Failed
#define NK_NET_BANNED NK_NetResult_Banned
#define NK_NET_BUFFER_FULL NK_NetResult_Buffer_Full
#define NK_NET_CHANNEL_RELIABLE_ORDERED NK_NetChannel_Reliable_Ordered
#define NK_NET_CHANNEL_RELIABLE_UNORDERED NK_NetChannel_Reliable_Unordered
#define NK_NET_CHANNEL_SEQUENCED NK_NetChannel_Sequenced
#define NK_NET_CHANNEL_SYSTEM NK_NetChannel_System
#define NK_NET_CHANNEL_UNRELIABLE NK_NetChannel_Unreliable
#define NK_NET_CONNECTION_REFUSED NK_NetResult_Connection_Refused
#define NK_NET_INVALID_ARG NK_NetResult_Invalid_Arg
#define NK_NET_NOT_CONNECTED NK_NetResult_Not_Connected
#define NK_NET_NOT_INITIALIZED NK_NetResult_Not_Initialized
#define NK_NET_OK NK_NetResult_OK
#define NK_NET_PACKET_TOO_LARGE NK_NetResult_Packet_Too_Large
#define NK_NET_PLATFORM_UNSUPPORTED NK_NetResult_Platform_Unsupported
#define NK_NET_SOCKET_ERROR NK_NetResult_Socket_Error
#define NK_NET_TIMEOUT NK_NetResult_Timeout
#define NK_NET_UNKNOWN NK_NetResult_Unknown
#define NK_RELIABLE NK_RPCReliability_Reliable
#define NK_RELIABLE_ORD NK_RPCReliability_Reliable_Ord
#define NK_REPL_DESPAWN NK_MsgType_Despawn
#define NK_REPL_INPUT NK_MsgType_Input
#define NK_REPL_SNAPSHOT NK_MsgType_Snapshot
#define NK_SERVER_RPC NK_RPCType_Server_Rpc
#define NK_SESSION_ENDED NK_SessionState_Ended
#define NK_SESSION_IDLE NK_SessionState_Idle
#define NK_SESSION_IN_PROGRESS NK_SessionState_In_Progress
#define NK_SESSION_LOADING NK_SessionState_Loading
#define NK_SESSION_LOBBY NK_SessionState_Lobby
#define NK_SYS_ACK NK_SystemPacketType_Ack
#define NK_SYS_DATA NK_SystemPacketType_Data
#define NK_SYS_END NK_SystemPacketType_End
#define NK_SYS_FIN NK_SystemPacketType_End
#define NK_SYS_PING NK_SystemPacketType_Ping
#define NK_SYS_PONG NK_SystemPacketType_Pong
#define NK_SYS_SYN NK_SystemPacketType_Syn
#define NK_SYS_SYN_ACK NK_SystemPacketType_Syn_Ack
#define NK_State_Closing NK_LinkState_Closing
#define NK_State_Dead NK_LinkState_Dead
#define NK_State_Open NK_LinkState_Open
#define NK_State_Opening NK_LinkState_Opening
#define NK_TCP NK_Socket_TCP
#define NK_UDP NK_Socket_UDP
#define NK_UNRELIABLE NK_RPCReliability_Unreliable
#define NkBasMin NkToLowerAscii
#define NkFluxCorps NkBodyStream
#define NkLien NkLink
#define NkMarchesQuantification NkWalksQuantization
#define NkTlsAutoritesDansDossier NkTlsAuthoritiesInFolder
#define NkTlsDossiersAutoritesAndroid NkTlsAndroidAuthorityFolders
#define NkTrouveSansCasse NkFindCaseInsensitive

#if defined(__clang__)
#pragma clang deprecated(NK_CLIENT_RPC, "ancien nom, remplacé par NK_RPCType_Client_Rpc")
#pragma clang deprecated(NK_CONNECTION_DISCONNECTED, "ancien nom, remplacé par NK_ConnectionState_Disconnected")
#pragma clang deprecated(NK_CONNECTION_DISCONNECTING, "ancien nom, remplacé par NK_ConnectionState_Disconnecting")
#pragma clang deprecated(NK_CONNECTION_SYN_RECEIVED, "ancien nom, remplacé par NK_ConnectionState_Syn_Received")
#pragma clang deprecated(NK_CONNECTION_SYN_SENT, "ancien nom, remplacé par NK_ConnectionState_Syn_Sent")
#pragma clang deprecated(NK_CONNECTION_TIMED_OUT, "ancien nom, remplacé par NK_ConnectionState_Timed_Out")
#pragma clang deprecated(NK_Etat_Fermeture, "ancien nom, remplacé par NK_LinkState_Closing")
#pragma clang deprecated(NK_Etat_Mort, "ancien nom, remplacé par NK_LinkState_Dead")
#pragma clang deprecated(NK_Etat_Ouvert, "ancien nom, remplacé par NK_LinkState_Open")
#pragma clang deprecated(NK_Etat_Ouverture, "ancien nom, remplacé par NK_LinkState_Opening")
#pragma clang deprecated(NK_HTTP_DELETE, "ancien nom, remplacé par NK_HTTPMethod_Delete")
#pragma clang deprecated(NK_HTTP_GET, "ancien nom, remplacé par NK_HTTPMethod_Get")
#pragma clang deprecated(NK_HTTP_HEAD, "ancien nom, remplacé par NK_HTTPMethod_Head")
#pragma clang deprecated(NK_HTTP_PATCH, "ancien nom, remplacé par NK_HTTPMethod_Patch")
#pragma clang deprecated(NK_HTTP_POST, "ancien nom, remplacé par NK_HTTPMethod_Post")
#pragma clang deprecated(NK_HTTP_PUT, "ancien nom, remplacé par NK_HTTPMethod_Put")
#pragma clang deprecated(NK_IP_V4, "ancien nom, remplacé par NK_Family_V4")
#pragma clang deprecated(NK_IP_V6, "ancien nom, remplacé par NK_Family_V6")
#pragma clang deprecated(NK_LOBBY_CHAT_MESSAGE, "ancien nom, remplacé par NK_LobbyMessageType_Chat_Message")
#pragma clang deprecated(NK_LOBBY_CONFIG_UPDATE, "ancien nom, remplacé par NK_LobbyMessageType_Config_Update")
#pragma clang deprecated(NK_LOBBY_END_NOTIFICATION, "ancien nom, remplacé par NK_LobbyMessageType_End_Notification")
#pragma clang deprecated(NK_LOBBY_JOIN_REQUEST, "ancien nom, remplacé par NK_LobbyMessageType_Join_Request")
#pragma clang deprecated(NK_LOBBY_JOIN_RESPONSE, "ancien nom, remplacé par NK_LobbyMessageType_Join_Response")
#pragma clang deprecated(NK_LOBBY_KICK_NOTIFICATION, "ancien nom, remplacé par NK_LobbyMessageType_Kick_Notification")
#pragma clang deprecated(NK_LOBBY_PLAYER_INFO, "ancien nom, remplacé par NK_LobbyMessageType_Player_Info")
#pragma clang deprecated(NK_LOBBY_READY_UPDATE, "ancien nom, remplacé par NK_LobbyMessageType_Ready_Update")
#pragma clang deprecated(NK_LOBBY_START_REQUEST, "ancien nom, remplacé par NK_LobbyMessageType_Start_Request")
#pragma clang deprecated(NK_MULTI_CAST_RPC, "ancien nom, remplacé par NK_RPCType_Multi_Cast_Rpc")
#pragma clang deprecated(NK_NET_ALREADY_CONNECTED, "ancien nom, remplacé par NK_NetResult_Already_Connected")
#pragma clang deprecated(NK_NET_AUTHORITY_CLIENT, "ancien nom, remplacé par NK_NetAuthority_Client")
#pragma clang deprecated(NK_NET_AUTHORITY_SERVER, "ancien nom, remplacé par NK_NetAuthority_Server")
#pragma clang deprecated(NK_NET_AUTHORITY_SHARED, "ancien nom, remplacé par NK_NetAuthority_Shared")
#pragma clang deprecated(NK_NET_AUTH_FAILED, "ancien nom, remplacé par NK_NetResult_Auth_Failed")
#pragma clang deprecated(NK_NET_BANNED, "ancien nom, remplacé par NK_NetResult_Banned")
#pragma clang deprecated(NK_NET_BUFFER_FULL, "ancien nom, remplacé par NK_NetResult_Buffer_Full")
#pragma clang deprecated(NK_NET_CHANNEL_RELIABLE_ORDERED, "ancien nom, remplacé par NK_NetChannel_Reliable_Ordered")
#pragma clang deprecated(NK_NET_CHANNEL_RELIABLE_UNORDERED, "ancien nom, remplacé par NK_NetChannel_Reliable_Unordered")
#pragma clang deprecated(NK_NET_CHANNEL_SEQUENCED, "ancien nom, remplacé par NK_NetChannel_Sequenced")
#pragma clang deprecated(NK_NET_CHANNEL_SYSTEM, "ancien nom, remplacé par NK_NetChannel_System")
#pragma clang deprecated(NK_NET_CHANNEL_UNRELIABLE, "ancien nom, remplacé par NK_NetChannel_Unreliable")
#pragma clang deprecated(NK_NET_CONNECTION_REFUSED, "ancien nom, remplacé par NK_NetResult_Connection_Refused")
#pragma clang deprecated(NK_NET_INVALID_ARG, "ancien nom, remplacé par NK_NetResult_Invalid_Arg")
#pragma clang deprecated(NK_NET_NOT_CONNECTED, "ancien nom, remplacé par NK_NetResult_Not_Connected")
#pragma clang deprecated(NK_NET_NOT_INITIALIZED, "ancien nom, remplacé par NK_NetResult_Not_Initialized")
#pragma clang deprecated(NK_NET_OK, "ancien nom, remplacé par NK_NetResult_OK")
#pragma clang deprecated(NK_NET_PACKET_TOO_LARGE, "ancien nom, remplacé par NK_NetResult_Packet_Too_Large")
#pragma clang deprecated(NK_NET_PLATFORM_UNSUPPORTED, "ancien nom, remplacé par NK_NetResult_Platform_Unsupported")
#pragma clang deprecated(NK_NET_SOCKET_ERROR, "ancien nom, remplacé par NK_NetResult_Socket_Error")
#pragma clang deprecated(NK_NET_TIMEOUT, "ancien nom, remplacé par NK_NetResult_Timeout")
#pragma clang deprecated(NK_NET_UNKNOWN, "ancien nom, remplacé par NK_NetResult_Unknown")
#pragma clang deprecated(NK_RELIABLE, "ancien nom, remplacé par NK_RPCReliability_Reliable")
#pragma clang deprecated(NK_RELIABLE_ORD, "ancien nom, remplacé par NK_RPCReliability_Reliable_Ord")
#pragma clang deprecated(NK_REPL_DESPAWN, "ancien nom, remplacé par NK_MsgType_Despawn")
#pragma clang deprecated(NK_REPL_INPUT, "ancien nom, remplacé par NK_MsgType_Input")
#pragma clang deprecated(NK_REPL_SNAPSHOT, "ancien nom, remplacé par NK_MsgType_Snapshot")
#pragma clang deprecated(NK_SERVER_RPC, "ancien nom, remplacé par NK_RPCType_Server_Rpc")
#pragma clang deprecated(NK_SESSION_ENDED, "ancien nom, remplacé par NK_SessionState_Ended")
#pragma clang deprecated(NK_SESSION_IDLE, "ancien nom, remplacé par NK_SessionState_Idle")
#pragma clang deprecated(NK_SESSION_IN_PROGRESS, "ancien nom, remplacé par NK_SessionState_In_Progress")
#pragma clang deprecated(NK_SESSION_LOADING, "ancien nom, remplacé par NK_SessionState_Loading")
#pragma clang deprecated(NK_SESSION_LOBBY, "ancien nom, remplacé par NK_SessionState_Lobby")
#pragma clang deprecated(NK_SYS_ACK, "ancien nom, remplacé par NK_SystemPacketType_Ack")
#pragma clang deprecated(NK_SYS_DATA, "ancien nom, remplacé par NK_SystemPacketType_Data")
#pragma clang deprecated(NK_SYS_END, "ancien nom, remplacé par NK_SystemPacketType_End")
#pragma clang deprecated(NK_SYS_FIN, "ancien nom, remplacé par NK_SystemPacketType_End")
#pragma clang deprecated(NK_SYS_PING, "ancien nom, remplacé par NK_SystemPacketType_Ping")
#pragma clang deprecated(NK_SYS_PONG, "ancien nom, remplacé par NK_SystemPacketType_Pong")
#pragma clang deprecated(NK_SYS_SYN, "ancien nom, remplacé par NK_SystemPacketType_Syn")
#pragma clang deprecated(NK_SYS_SYN_ACK, "ancien nom, remplacé par NK_SystemPacketType_Syn_Ack")
#pragma clang deprecated(NK_State_Closing, "ancien nom, remplacé par NK_LinkState_Closing")
#pragma clang deprecated(NK_State_Dead, "ancien nom, remplacé par NK_LinkState_Dead")
#pragma clang deprecated(NK_State_Open, "ancien nom, remplacé par NK_LinkState_Open")
#pragma clang deprecated(NK_State_Opening, "ancien nom, remplacé par NK_LinkState_Opening")
#pragma clang deprecated(NK_TCP, "ancien nom, remplacé par NK_Socket_TCP")
#pragma clang deprecated(NK_UDP, "ancien nom, remplacé par NK_Socket_UDP")
#pragma clang deprecated(NK_UNRELIABLE, "ancien nom, remplacé par NK_RPCReliability_Unreliable")
#pragma clang deprecated(NkBasMin, "ancien nom, remplacé par NkToLowerAscii")
#pragma clang deprecated(NkFluxCorps, "ancien nom, remplacé par NkBodyStream")
#pragma clang deprecated(NkLien, "ancien nom, remplacé par NkLink")
#pragma clang deprecated(NkMarchesQuantification, "ancien nom, remplacé par NkWalksQuantization")
#pragma clang deprecated(NkTlsAutoritesDansDossier, "ancien nom, remplacé par NkTlsAuthoritiesInFolder")
#pragma clang deprecated(NkTlsDossiersAutoritesAndroid, "ancien nom, remplacé par NkTlsAndroidAuthorityFolders")
#pragma clang deprecated(NkTrouveSansCasse, "ancien nom, remplacé par NkFindCaseInsensitive")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKNETWORK_H__
