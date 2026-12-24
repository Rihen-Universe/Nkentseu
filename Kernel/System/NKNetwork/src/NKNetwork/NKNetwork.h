// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NKNetwork/NKNetwork.h — Point d'entrée unique du module réseau
// =============================================================================
//
// ARCHITECTURE EN COUCHES (bas → haut) :
//
//   ┌─────────────────────────────────────────────────────────────────┐
//   │  COUCHE APPLICATION                                              │
//   │  NkLobby  •  NkSession  •  NkMatchmaker  •  NkDiscovery        │
//   │  NkHTTPClient  •  NkLeaderboard                                 │
//   ├─────────────────────────────────────────────────────────────────┤
//   │  COUCHE JEUX (ECS)                                               │
//   │  NkNetWorld  •  NkNetSystem  •  NkNetInterpolator               │
//   │  NkRPCRouter  •  NkNetEntity  •  NkNetInput  •  NkNetSnapshot  │
//   ├─────────────────────────────────────────────────────────────────┤
//   │  COUCHE PROTOCOLE                                                │
//   │  NkConnection  •  NkConnectionManager  •  NkBitStream           │
//   ├─────────────────────────────────────────────────────────────────┤
//   │  COUCHE TRANSPORT                                                │
//   │  NkReliableUDP  •  NkSocket  •  NkAddress  •  NkPacket         │
//   ├─────────────────────────────────────────────────────────────────┤
//   │  COUCHE SYSTÈME                                                  │
//   │  NkNetDefines  •  NkPeerId  •  NkNetId  •  NkTimestampMs       │
//   └─────────────────────────────────────────────────────────────────┘
//
// USAGE RAPIDE — Serveur :
//   NkSocket::PlatformInit();
//   NkConnectionManager server;
//   server.onPeerConnected    = [](NkPeerId p) { printf("Joueur connecté: %llu\n", p.value); };
//   server.onPeerDisconnected = [](NkPeerId p, const char* r) { ... };
//   server.StartServer(7777, 64);  // Port 7777, max 64 clients
//
//   NkNetWorld netWorld;
//   netWorld.Init(&ecsWorld, &server, true);  // isServer=true
//
//   // Game loop :
//   while (running) {
//       float dt = timer.DeltaTime();
//       netWorld.Update(dt);  // Réplique les entités
//
//       NkVector<NkReceiveMsg> msgs;
//       server.DrainAll(msgs);
//       for (auto& msg : msgs) { /* traiter messages */ }
//   }
//
// USAGE RAPIDE — Client :
//   NkSocket::PlatformInit();
//   NkConnectionManager client;
//   client.onPeerConnected = [](NkPeerId) { printf("Connecté au serveur!\n"); };
//   client.Connect(NkAddress("192.168.1.100", 7777));
//
//   NkNetWorld netWorld;
//   netWorld.Init(&ecsWorld, &client, false);  // isServer=false
//
//   // Game loop :
//   while (running) {
//       netWorld.Update(dt);  // Prediction + réception serveur
//   }
//
// USAGE RAPIDE — Lobby + Matchmaking :
//   NkLobby& lobby = NkLobby::Global();
//   lobby.CreateSession({"Ma Partie", "de_dust2", "Deathmatch", 10});
//   lobby.GetSession().SetReady(true);
//   // ou :
//   NkMatchmaker mm;
//   mm.SearchAsync({.gameMode="Deathmatch", .myELO=1200},
//       [](const NkMatchmaker::SearchResult& r) { client.Connect(r.serverAddr); },
//       [](NkNetResult err) { printf("Matchmaking échoué: %s\n", NkNetResultStr(err)); });
//
// USAGE RAPIDE — HTTP :
//   NkHTTPClient http;
//   auto r = http.Get("https://api.myjeu.com/version");
//   if (r.IsOK()) printf("Version: %s\n", r.body.CStr());
//
// =============================================================================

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
	 * @brief Alias de net::NkPeerId, pour l'utiliser sans le namespace.
	 */
	using NkPeerId = net::NkPeerId;
	/**
	 * @brief Alias de net::NkNetId, pour l'utiliser sans le namespace.
	 */
	using NkNetId = net::NkNetId;
	/**
	 * @brief Alias de net::NkNetResult, pour l'utiliser sans le namespace.
	 */
	using NkNetResult = net::NkNetResult;
	/**
	 * @brief Alias de net::NkNetChannel, pour l'utiliser sans le namespace.
	 */
	using NkNetChannel = net::NkNetChannel;
	/**
	 * @brief Alias de net::NkAddress, pour l'utiliser sans le namespace.
	 */
	using NkAddress = net::NkAddress;

	// Transport
	/**
	 * @brief Alias de net::NkSocket, pour l'utiliser sans le namespace.
	 */
	using NkSocket = net::NkSocket;
	/**
	 * @brief Alias de net::NkPacket, pour l'utiliser sans le namespace.
	 */
	using NkPacket = net::NkPacket;
	/**
	 * @brief Alias de net::NkReliableUDP, pour l'utiliser sans le namespace.
	 */
	using NkReliableUDP = net::NkReliableUDP;

	// Protocole
	/**
	 * @brief Alias de net::NkBitWriter, pour l'utiliser sans le namespace.
	 */
	using NkBitWriter = net::NkBitWriter;
	/**
	 * @brief Alias de net::NkBitReader, pour l'utiliser sans le namespace.
	 */
	using NkBitReader = net::NkBitReader;
	/**
	 * @brief Alias de net::NkConnection, pour l'utiliser sans le namespace.
	 */
	using NkConnection = net::NkConnection;
	/**
	 * @brief Alias de net::NkConnectionManager, pour l'utiliser sans le namespace.
	 */
	using NkConnectionManager = net::NkConnectionManager;
	/**
	 * @brief Alias de net::NkReceiveMsg, pour l'utiliser sans le namespace.
	 */
	using NkReceiveMsg = net::NkReceiveMsg;

	// ECS
	/**
	 * @brief Alias de net::NkNetEntity, pour l'utiliser sans le namespace.
	 */
	using NkNetEntity = net::NkNetEntity;
	/**
	 * @brief Alias de net::NkNetInput, pour l'utiliser sans le namespace.
	 */
	using NkNetInput = net::NkNetInput;
	/**
	 * @brief Alias de net::NkNetAuthority, pour l'utiliser sans le namespace.
	 */
	using NkNetAuthority = net::NkNetAuthority;
	/**
	 * @brief Alias de net::NkNetWorld, pour l'utiliser sans le namespace.
	 */
	using NkNetWorld = net::NkNetWorld;
	/**
	 * @brief Alias de net::NkNetSystem, pour l'utiliser sans le namespace.
	 */
	using NkNetSystem = net::NkNetSystem;
	/**
	 * @brief Alias de net::NkNetSnapshot, pour l'utiliser sans le namespace.
	 */
	using NkNetSnapshot = net::NkNetSnapshot;
	/**
	 * @brief Alias de net::NkNetInterpolator, pour l'utiliser sans le namespace.
	 */
	using NkNetInterpolator = net::NkNetInterpolator;

	// RPC
	/**
	 * @brief Alias de net::NkRPCRouter, pour l'utiliser sans le namespace.
	 */
	using NkRPCRouter = net::NkRPCRouter;

	// Lobby
	/**
	 * @brief Alias de net::NkSession, pour l'utiliser sans le namespace.
	 */
	using NkSession = net::NkSession;
	/**
	 * @brief Alias de net::NkSessionConfig, pour l'utiliser sans le namespace.
	 */
	using NkSessionConfig = net::NkSessionConfig;
	/**
	 * @brief Alias de net::NkLobby, pour l'utiliser sans le namespace.
	 */
	using NkLobby = net::NkLobby;
	/**
	 * @brief Alias de net::NkMatchmaker, pour l'utiliser sans le namespace.
	 */
	using NkMatchmaker = net::NkMatchmaker;
	/**
	 * @brief Alias de net::NkDiscovery, pour l'utiliser sans le namespace.
	 */
	using NkDiscovery = net::NkDiscovery;
	/**
	 * @brief Alias de net::NkPlayerInfo, pour l'utiliser sans le namespace.
	 */
	using NkPlayerInfo = net::NkPlayerInfo;

	// HTTP
	/**
	 * @brief Alias de net::NkHTTPClient, pour l'utiliser sans le namespace.
	 */
	using NkHTTPClient = net::NkHTTPClient;
	/**
	 * @brief Alias de net::NkHTTPRequest, pour l'utiliser sans le namespace.
	 */
	using NkHTTPRequest = net::NkHTTPRequest;
	/**
	 * @brief Alias de net::NkHTTPResponse, pour l'utiliser sans le namespace.
	 */
	using NkHTTPResponse = net::NkHTTPResponse;
	/**
	 * @brief Alias de net::NkLeaderboard, pour l'utiliser sans le namespace.
	 */
	using NkLeaderboard = net::NkLeaderboard;
} // namespace nkentseu
