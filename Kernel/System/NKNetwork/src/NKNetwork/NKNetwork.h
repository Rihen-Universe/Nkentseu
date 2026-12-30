/**
 * @file NKNetwork.h
 * @brief Le point d'entrée unique du module réseau : il inclut toutes les couches (Core, Transport, Protocol, HTTP,
 *        RPC, Lobby, Replication).
 * @details ARCHITECTURE EN COUCHES (de bas en haut) :
 *          @verbatim
 *          ┌─────────────────────────────────────────────────────────────────┐
 *          │  COUCHE APPLICATION                                              │
 *          │  NkLobby  •  NkSession  •  NkMatchmaker  •  NkDiscovery        │
 *          │  NkHTTPClient  •  NkLeaderboard                                 │
 *          ├─────────────────────────────────────────────────────────────────┤
 *          │  COUCHE JEUX (ECS)                                               │
 *          │  NkNetWorld  •  NkNetSystem  •  NkNetInterpolator               │
 *          │  NkRPCRouter  •  NkNetEntity  •  NkNetInput  •  NkNetSnapshot  │
 *          ├─────────────────────────────────────────────────────────────────┤
 *          │  COUCHE PROTOCOLE                                                │
 *          │  NkConnection  •  NkConnectionManager  •  NkBitStream           │
 *          ├─────────────────────────────────────────────────────────────────┤
 *          │  COUCHE TRANSPORT                                                │
 *          │  NkReliableUDP  •  NkSocket  •  NkAddress  •  NkPacket         │
 *          ├─────────────────────────────────────────────────────────────────┤
 *          │  COUCHE SYSTÈME                                                  │
 *          │  NkNetDefines  •  NkPeerId  •  NkNetId  •  NkTimestampMs       │
 *          └─────────────────────────────────────────────────────────────────┘
 *          @endverbatim
 *
 *          USAGE RAPIDE, SERVEUR :
 *          @code
 *          NkSocket::PlatformInit();
 *          NkConnectionManager server;
 *          server.onPeerConnected    = [](NkPeerId p) { printf("Joueur connecté: %llu\n", p.value); };
 *          server.onPeerDisconnected = [](NkPeerId p, const char* r) { ... };
 *          server.StartServer(7777, 64);  // Port 7777, 64 clients au plus
 *
 *          NkNetWorld netWorld;
 *          netWorld.Init(&ecsWorld, &server, true);  // isServer=true
 *
 *          // Boucle de jeu :
 *          while (running) {
 *              float dt = timer.DeltaTime();
 *              netWorld.Update(dt);  // Réplique les entités
 *
 *              NkVector<NkReceiveMsg> msgs;
 *              server.DrainAll(msgs);
 *              for (auto& msg : msgs) {
 *                  // traiter les messages
 *              }
 *          }
 *          @endcode
 *
 *          USAGE RAPIDE, CLIENT :
 *          @code
 *          NkSocket::PlatformInit();
 *          NkConnectionManager client;
 *          client.onPeerConnected = [](NkPeerId) { printf("Connecté au serveur!\n"); };
 *          client.Connect(NkAddress("192.168.1.100", 7777));
 *
 *          NkNetWorld netWorld;
 *          netWorld.Init(&ecsWorld, &client, false);  // isServer=false
 *
 *          // Boucle de jeu :
 *          while (running) {
 *              netWorld.Update(dt);  // Prédiction + réception du serveur
 *          }
 *          @endcode
 *
 *          USAGE RAPIDE, LOBBY ET MATCHMAKING :
 *          @code
 *          NkLobby& lobby = NkLobby::Global();
 *          lobby.CreateSession({"Ma Partie", "de_dust2", "Deathmatch", 10});
 *          lobby.GetSession().SetReady(true);
 *          // ou :
 *          NkMatchmaker mm;
 *          mm.SearchAsync({.gameMode="Deathmatch", .myELO=1200},
 *              [](const NkMatchmaker::SearchResult& r) { client.Connect(r.serverAddr); },
 *              [](NkNetResult err) { printf("Matchmaking échoué: %s\n", NkNetResultStr(err)); });
 *          @endcode
 *
 *          USAGE RAPIDE, HTTP :
 *          @code
 *          NkHTTPClient http;
 *          auto r = http.Get("https://api.myjeu.com/version");
 *          if (r.IsOK()) printf("Version: %s\n", r.body.CStr());
 *          @endcode
 * @ingroup NKNetwork
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKNETWORK_NKNETWORK_H__
#define __NKENTSEU_NKNETWORK_NKNETWORK_H__

// ── Système ───────────────────────────────────────────────────────────────────
#include "Core/NkNetDefines.h"

// ── Transport ─────────────────────────────────────────────────────────────────
#include "Transport/NkSocket.h"
#include "Transport/NkReliableUDP.h"
// (16/12/2026) WebSocket a plusieurs clients : le serveur d'un jeu, et le client natif qui s'y connecte.
#include "Transport/NkWebSocketHost.h"
#include "Transport/NkWebSocketClient.h"

// ── Protocole ─────────────────────────────────────────────────────────────────
#include "Protocol/NkBitStream.h"
#include "Protocol/NkConnection.h"

// ── Réplication ECS ───────────────────────────────────────────────────────────
#include "Replication/NkNetWorld.h"

// ── RPC ───────────────────────────────────────────────────────────────────────
#include "RPC/NkRPC.h"

// ── Lobby & Sessions ──────────────────────────────────────────────────────────
#include "Lobby/NkLobby.h"

// ── HTTP / REST ───────────────────────────────────────────────────────────────
#include "HTTP/NkHTTPClient.h"

// ── Alias de commodité ────────────────────────────────────────────────────────
namespace nkentseu {
	// Types fondamentaux
	/**
	 * @typedef NkPeerId
	 * @brief Alias de net::NkPeerId, pour l'utiliser sans le namespace.
	 */
	using NkPeerId = net::NkPeerId;
	/**
	 * @typedef NkNetId
	 * @brief Alias de net::NkNetId, pour l'utiliser sans le namespace.
	 */
	using NkNetId = net::NkNetId;
	/**
	 * @typedef NkNetResult
	 * @brief Alias de net::NkNetResult, pour l'utiliser sans le namespace.
	 */
	using NkNetResult = net::NkNetResult;
	/**
	 * @typedef NkNetChannel
	 * @brief Alias de net::NkNetChannel, pour l'utiliser sans le namespace.
	 */
	using NkNetChannel = net::NkNetChannel;
	/**
	 * @typedef NkAddress
	 * @brief Alias de net::NkAddress, pour l'utiliser sans le namespace.
	 */
	using NkAddress = net::NkAddress;

	// Transport
	/**
	 * @typedef NkSocket
	 * @brief Alias de net::NkSocket, pour l'utiliser sans le namespace.
	 */
	using NkSocket = net::NkSocket;
	/**
	 * @typedef NkPacket
	 * @brief Alias de net::NkPacket, pour l'utiliser sans le namespace.
	 */
	using NkPacket = net::NkPacket;
	/**
	 * @typedef NkReliableUDP
	 * @brief Alias de net::NkReliableUDP, pour l'utiliser sans le namespace.
	 */
	using NkReliableUDP = net::NkReliableUDP;

	// Protocole
	/**
	 * @typedef NkBitWriter
	 * @brief Alias de net::NkBitWriter, pour l'utiliser sans le namespace.
	 */
	using NkBitWriter = net::NkBitWriter;
	/**
	 * @typedef NkBitReader
	 * @brief Alias de net::NkBitReader, pour l'utiliser sans le namespace.
	 */
	using NkBitReader = net::NkBitReader;
	/**
	 * @typedef NkConnection
	 * @brief Alias de net::NkConnection, pour l'utiliser sans le namespace.
	 */
	using NkConnection = net::NkConnection;
	/**
	 * @typedef NkConnectionManager
	 * @brief Alias de net::NkConnectionManager, pour l'utiliser sans le namespace.
	 */
	using NkConnectionManager = net::NkConnectionManager;
	/**
	 * @typedef NkReceiveMsg
	 * @brief Alias de net::NkReceiveMsg, pour l'utiliser sans le namespace.
	 */
	using NkReceiveMsg = net::NkReceiveMsg;

	// ECS
	/**
	 * @typedef NkNetEntity
	 * @brief Alias de net::NkNetEntity, pour l'utiliser sans le namespace.
	 */
	using NkNetEntity = net::NkNetEntity;
	/**
	 * @typedef NkNetInput
	 * @brief Alias de net::NkNetInput, pour l'utiliser sans le namespace.
	 */
	using NkNetInput = net::NkNetInput;
	/**
	 * @typedef NkNetAuthority
	 * @brief Alias de net::NkNetAuthority, pour l'utiliser sans le namespace.
	 */
	using NkNetAuthority = net::NkNetAuthority;
	/**
	 * @typedef NkNetWorld
	 * @brief Alias de net::NkNetWorld, pour l'utiliser sans le namespace.
	 */
	using NkNetWorld = net::NkNetWorld;
	/**
	 * @typedef NkNetSystem
	 * @brief Alias de net::NkNetSystem, pour l'utiliser sans le namespace.
	 */
	using NkNetSystem = net::NkNetSystem;
	/**
	 * @typedef NkNetSnapshot
	 * @brief Alias de net::NkNetSnapshot, pour l'utiliser sans le namespace.
	 */
	using NkNetSnapshot = net::NkNetSnapshot;
	/**
	 * @typedef NkNetInterpolator
	 * @brief Alias de net::NkNetInterpolator, pour l'utiliser sans le namespace.
	 */
	using NkNetInterpolator = net::NkNetInterpolator;

	// RPC
	/**
	 * @typedef NkRPCRouter
	 * @brief Alias de net::NkRPCRouter, pour l'utiliser sans le namespace.
	 */
	using NkRPCRouter = net::NkRPCRouter;

	// Lobby
	/**
	 * @typedef NkSession
	 * @brief Alias de net::NkSession, pour l'utiliser sans le namespace.
	 */
	using NkSession = net::NkSession;
	/**
	 * @typedef NkSessionConfig
	 * @brief Alias de net::NkSessionConfig, pour l'utiliser sans le namespace.
	 */
	using NkSessionConfig = net::NkSessionConfig;
	/**
	 * @typedef NkLobby
	 * @brief Alias de net::NkLobby, pour l'utiliser sans le namespace.
	 */
	using NkLobby = net::NkLobby;
	/**
	 * @typedef NkMatchmaker
	 * @brief Alias de net::NkMatchmaker, pour l'utiliser sans le namespace.
	 */
	using NkMatchmaker = net::NkMatchmaker;
	/**
	 * @typedef NkDiscovery
	 * @brief Alias de net::NkDiscovery, pour l'utiliser sans le namespace.
	 */
	using NkDiscovery = net::NkDiscovery;
	/**
	 * @typedef NkPlayerInfo
	 * @brief Alias de net::NkPlayerInfo, pour l'utiliser sans le namespace.
	 */
	using NkPlayerInfo = net::NkPlayerInfo;

	// HTTP
	/**
	 * @typedef NkHTTPClient
	 * @brief Alias de net::NkHTTPClient, pour l'utiliser sans le namespace.
	 */
	using NkHTTPClient = net::NkHTTPClient;
	/**
	 * @typedef NkHTTPRequest
	 * @brief Alias de net::NkHTTPRequest, pour l'utiliser sans le namespace.
	 */
	using NkHTTPRequest = net::NkHTTPRequest;
	/**
	 * @typedef NkHTTPResponse
	 * @brief Alias de net::NkHTTPResponse, pour l'utiliser sans le namespace.
	 */
	using NkHTTPResponse = net::NkHTTPResponse;
	/**
	 * @typedef NkLeaderboard
	 * @brief Alias de net::NkLeaderboard, pour l'utiliser sans le namespace.
	 */
	using NkLeaderboard = net::NkLeaderboard;
} // namespace nkentseu

#endif // __NKENTSEU_NKNETWORK_NKNETWORK_H__
