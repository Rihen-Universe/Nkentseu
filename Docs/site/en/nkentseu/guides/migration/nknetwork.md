---
titre: Migrating NKNetwork: former and new names
resume: The former names of NKNetwork and their English names, taken from the renaming tables.
ordre: 91
versions: dev
cles: migration renaming former names new names english enumerations headers nknetwork
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

The whole guide and the method: [Moving to the English names](@/guides/migration-noms-anglais).

## The names

| Former name | New name | Kind |
|---|---|---|
| `net::NkWebSocketHost::NkLien` | `net::NkWebSocketHost::NkLink` | struct |
| `net::NkAddress::Family::NK_IP_V4` | `net::NkAddress::Family::NK_Family_V4` | enum value |
| `net::NkAddress::Family::NK_IP_V6` | `net::NkAddress::Family::NK_Family_V6` | enum value |
| `net::NkConnectionState::NK_CONNECTION_DISCONNECTED` | `net::NkConnectionState::NK_ConnectionState_Disconnected` | enum value |
| `net::NkConnectionState::NK_CONNECTION_DISCONNECTING` | `net::NkConnectionState::NK_ConnectionState_Disconnecting` | enum value |
| `net::NkConnectionState::NK_CONNECTION_ESTABLISHED` | `net::NkConnectionState::NK_ConnectionState_Established` | enum value |
| `net::NkConnectionState::NK_CONNECTION_SYN_RECEIVED` | `net::NkConnectionState::NK_ConnectionState_Syn_Received` | enum value |
| `net::NkConnectionState::NK_CONNECTION_SYN_SENT` | `net::NkConnectionState::NK_ConnectionState_Syn_Sent` | enum value |
| `net::NkConnectionState::NK_CONNECTION_TIMED_OUT` | `net::NkConnectionState::NK_ConnectionState_Timed_Out` | enum value |
| `net::NkHTTPMethod::NK_HTTP_DELETE` | `net::NkHTTPMethod::NK_HTTPMethod_Delete` | enum value |
| `net::NkHTTPMethod::NK_HTTP_GET` | `net::NkHTTPMethod::NK_HTTPMethod_Get` | enum value |
| `net::NkHTTPMethod::NK_HTTP_HEAD` | `net::NkHTTPMethod::NK_HTTPMethod_Head` | enum value |
| `net::NkHTTPMethod::NK_HTTP_PATCH` | `net::NkHTTPMethod::NK_HTTPMethod_Patch` | enum value |
| `net::NkHTTPMethod::NK_HTTP_POST` | `net::NkHTTPMethod::NK_HTTPMethod_Post` | enum value |
| `net::NkHTTPMethod::NK_HTTP_PUT` | `net::NkHTTPMethod::NK_HTTPMethod_Put` | enum value |
| `net::NkNetAuthority::NK_NET_AUTHORITY_CLIENT` | `net::NkNetAuthority::NK_NetAuthority_Client` | enum value |
| `net::NkNetAuthority::NK_NET_AUTHORITY_SERVER` | `net::NkNetAuthority::NK_NetAuthority_Server` | enum value |
| `net::NkNetAuthority::NK_NET_AUTHORITY_SHARED` | `net::NkNetAuthority::NK_NetAuthority_Shared` | enum value |
| `net::NkNetChannel::NK_NET_CHANNEL_RELIABLE_ORDERED` | `net::NkNetChannel::NK_NetChannel_Reliable_Ordered` | enum value |
| `net::NkNetChannel::NK_NET_CHANNEL_RELIABLE_UNORDERED` | `net::NkNetChannel::NK_NetChannel_Reliable_Unordered` | enum value |
| `net::NkNetChannel::NK_NET_CHANNEL_SEQUENCED` | `net::NkNetChannel::NK_NetChannel_Sequenced` | enum value |
| `net::NkNetChannel::NK_NET_CHANNEL_SYSTEM` | `net::NkNetChannel::NK_NetChannel_System` | enum value |
| `net::NkNetChannel::NK_NET_CHANNEL_UNRELIABLE` | `net::NkNetChannel::NK_NetChannel_Unreliable` | enum value |
| `net::NkNetResult::NK_NET_ALREADY_CONNECTED` | `net::NkNetResult::NK_NetResult_Already_Connected` | enum value |
| `net::NkNetResult::NK_NET_AUTH_FAILED` | `net::NkNetResult::NK_NetResult_Auth_Failed` | enum value |
| `net::NkNetResult::NK_NET_BANNED` | `net::NkNetResult::NK_NetResult_Banned` | enum value |
| `net::NkNetResult::NK_NET_BUFFER_FULL` | `net::NkNetResult::NK_NetResult_Buffer_Full` | enum value |
| `net::NkNetResult::NK_NET_CONNECTION_REFUSED` | `net::NkNetResult::NK_NetResult_Connection_Refused` | enum value |
| `net::NkNetResult::NK_NET_INVALID_ARG` | `net::NkNetResult::NK_NetResult_Invalid_Arg` | enum value |
| `net::NkNetResult::NK_NET_NOT_CONNECTED` | `net::NkNetResult::NK_NetResult_Not_Connected` | enum value |
| `net::NkNetResult::NK_NET_NOT_INITIALIZED` | `net::NkNetResult::NK_NetResult_Not_Initialized` | enum value |
| `net::NkNetResult::NK_NET_OK` | `net::NkNetResult::NK_NetResult_OK` | enum value |
| `net::NkNetResult::NK_NET_PACKET_TOO_LARGE` | `net::NkNetResult::NK_NetResult_Packet_Too_Large` | enum value |
| `net::NkNetResult::NK_NET_PLATFORM_UNSUPPORTED` | `net::NkNetResult::NK_NetResult_Platform_Unsupported` | enum value |
| `net::NkNetResult::NK_NET_SOCKET_ERROR` | `net::NkNetResult::NK_NetResult_Socket_Error` | enum value |
| `net::NkNetResult::NK_NET_TIMEOUT` | `net::NkNetResult::NK_NetResult_Timeout` | enum value |
| `net::NkNetResult::NK_NET_UNKNOWN` | `net::NkNetResult::NK_NetResult_Unknown` | enum value |
| `net::NkNetWorld::MsgType::NK_REPL_DESPAWN` | `net::NkNetWorld::MsgType::NK_MsgType_Despawn` | enum value |
| `net::NkNetWorld::MsgType::NK_REPL_INPUT` | `net::NkNetWorld::MsgType::NK_MsgType_Input` | enum value |
| `net::NkNetWorld::MsgType::NK_REPL_SNAPSHOT` | `net::NkNetWorld::MsgType::NK_MsgType_Snapshot` | enum value |
| `net::NkRPCReliability::NK_RELIABLE` | `net::NkRPCReliability::NK_RPCReliability_Reliable` | enum value |
| `net::NkRPCReliability::NK_RELIABLE_ORD` | `net::NkRPCReliability::NK_RPCReliability_Reliable_Ord` | enum value |
| `net::NkRPCReliability::NK_UNRELIABLE` | `net::NkRPCReliability::NK_RPCReliability_Unreliable` | enum value |
| `net::NkRPCType::NK_CLIENT_RPC` | `net::NkRPCType::NK_RPCType_Client_Rpc` | enum value |
| `net::NkRPCType::NK_MULTI_CAST_RPC` | `net::NkRPCType::NK_RPCType_Multi_Cast_Rpc` | enum value |
| `net::NkRPCType::NK_SERVER_RPC` | `net::NkRPCType::NK_RPCType_Server_Rpc` | enum value |
| `net::NkRUDPFlags::kFlagAck` | `net::NkRUDPFlags::NK_RUDPFlags_Ack` | enum value |
| `net::NkRUDPFlags::kFlagDisconnect` | `net::NkRUDPFlags::NK_RUDPFlags_Disconnect` | enum value |
| `net::NkRUDPFlags::kFlagEncrypted` | `net::NkRUDPFlags::NK_RUDPFlags_Encrypted` | enum value |
| `net::NkRUDPFlags::kFlagFragment` | `net::NkRUDPFlags::NK_RUDPFlags_Fragment` | enum value |
| `net::NkRUDPFlags::kFlagHandshake` | `net::NkRUDPFlags::NK_RUDPFlags_Handshake` | enum value |
| `net::NkRUDPFlags::kFlagOrdered` | `net::NkRUDPFlags::NK_RUDPFlags_Ordered` | enum value |
| `net::NkRUDPFlags::kFlagPing` | `net::NkRUDPFlags::NK_RUDPFlags_Ping` | enum value |
| `net::NkRUDPFlags::kFlagReliable` | `net::NkRUDPFlags::NK_RUDPFlags_Reliable` | enum value |
| `net::NkSessionState::NK_SESSION_ENDED` | `net::NkSessionState::NK_SessionState_Ended` | enum value |
| `net::NkSessionState::NK_SESSION_IDLE` | `net::NkSessionState::NK_SessionState_Idle` | enum value |
| `net::NkSessionState::NK_SESSION_IN_PROGRESS` | `net::NkSessionState::NK_SessionState_In_Progress` | enum value |
| `net::NkSessionState::NK_SESSION_LOADING` | `net::NkSessionState::NK_SessionState_Loading` | enum value |
| `net::NkSessionState::NK_SESSION_LOBBY` | `net::NkSessionState::NK_SessionState_Lobby` | enum value |
| `net::NkSocket::Type::NK_TCP` | `net::NkSocket::Type::NK_Socket_TCP` | enum value |
| `net::NkSocket::Type::NK_UDP` | `net::NkSocket::Type::NK_Socket_UDP` | enum value |
| `net::NkTlsAutoritesDansDossier` | `net::NkTlsAuthoritiesInFolder` | function |
| `net::NkTlsDossiersAutoritesAndroid` | `net::NkTlsAndroidAuthorityFolders` | function |
| `net::NkTlsClient::Avancer` | `net::NkTlsClient::Advance` | method |
| `net::NkTlsClient::Commencer` | `net::NkTlsClient::Begin` | method |
| `net::NkWebSocketClient::Ajouter` | `net::NkWebSocketClient::Append` | method |
| `net::NkWebSocketClient::Couper` | `net::NkWebSocketClient::Cut` | method |
| `net::NkWebSocketClient::Delais` | `net::NkWebSocketClient::Delays` | method |
| `net::NkWebSocketClient::DemanderOuverture` | `net::NkWebSocketClient::RequestOpening` | method |
| `net::NkWebSocketClient::Envoyer` | `net::NkWebSocketClient::Send` | method |
| `net::NkWebSocketClient::Finir` | `net::NkWebSocketClient::Finish` | method |
| `net::NkWebSocketClient::Lire` | `net::NkWebSocketClient::Read` | method |
| `net::NkWebSocketClient::LireReponse` | `net::NkWebSocketClient::ReadResponse` | method |
| `net::NkWebSocketClient::LireTrames` | `net::NkWebSocketClient::ReadFrames` | method |
| `net::NkWebSocketClient::OuvrirTls` | `net::NkWebSocketClient::OpenTls` | method |
| `net::NkWebSocketClient::Pousser` | `net::NkWebSocketClient::Push` | method |
| `net::NkWebSocketClient::Recevoir` | `net::NkWebSocketClient::Receive` | method |
| `net::NkWebSocketClient::Vider` | `net::NkWebSocketClient::Drain` | method |
| `net::NkWebSocketHost::Accepter` | `net::NkWebSocketHost::Accept` | method |
| `net::NkWebSocketHost::Annoncer` | `net::NkWebSocketHost::Announce` | method |
| `net::NkWebSocketHost::Balayer` | `net::NkWebSocketHost::Sweep` | method |
| `net::NkWebSocketHost::Compter` | `net::NkWebSocketHost::Count` | method |
| `net::NkWebSocketHost::Couper` | `net::NkWebSocketHost::Cut` | method |
| `net::NkWebSocketHost::Delais` | `net::NkWebSocketHost::Delays` | method |
| `net::NkWebSocketHost::Envoyer` | `net::NkWebSocketHost::Send` | method |
| `net::NkWebSocketHost::Fermer` | `net::NkWebSocketHost::Close` | method |
| `net::NkWebSocketHost::JetonDeMessage` | `net::NkWebSocketHost::MessageToken` | method |
| `net::NkWebSocketHost::Lire` | `net::NkWebSocketHost::Read` | method |
| `net::NkWebSocketHost::LireOuverture` | `net::NkWebSocketHost::ReadOpening` | method |
| `net::NkWebSocketHost::LireTrames` | `net::NkWebSocketHost::ReadFrames` | method |
| `net::NkWebSocketHost::NkLien::EnvoiFini` | `net::NkWebSocketHost::NkLink::SendFinished` | method |
| `net::NkWebSocketHost::Ouvrir` | `net::NkWebSocketHost::Open` | method |
| `net::NkWebSocketHost::Pousser` | `net::NkWebSocketHost::Push` | method |
| `net::NkWebSocketHost::RecevoirMessage` | `net::NkWebSocketHost::ReceiveMessage` | method |
| `net::NkWebSocketHost::Recharger` | `net::NkWebSocketHost::Reload` | method |
| `net::NkWebSocketHost::RefuserClient` | `net::NkWebSocketHost::RefuseClient` | method |
| `net::NkWebSocketHost::RefuserOuverture` | `net::NkWebSocketHost::RefuseOpening` | method |
| `net::NkWebSocketHost::Servir` | `net::NkWebSocketHost::Serve` | method |
| `net::NkWebSocketHost::Trouver` | `net::NkWebSocketHost::Find` | method |
| `net::NkWebSocketHost::TrouverOuvert` | `net::NkWebSocketHost::FindOpen` | method |
| `net::NkWebSocketHost::Vider` | `net::NkWebSocketHost::Drain` | method |
| `net::NkWebSocketServer::AccepterSousProtocole` | `net::NkWebSocketServer::AcceptSubprotocol` | method |
| `net::NkWebSocketServer::ExigerEnTete` | `net::NkWebSocketServer::RequireHeader` | method |
| `net::NkWebSocketServer::RefusAuthentification` | `net::NkWebSocketServer::AuthenticationRefusal` | method |
| `net::NkWebSocketServer::SousProtocole` | `net::NkWebSocketServer::Subprotocol` | method |
| `net::NkHTTPRequest::surCorps` | `net::NkHTTPRequest::onBody` | field |
| `net::NkTlsClient::mutationEpingleIgnoree` | `net::NkTlsClient::mutationPinIgnored` | field |
| `net::NkTlsClient::mutationSansVerification` | `net::NkTlsClient::mutationNoVerification` | field |
| `net::NkWebSocketClient::mAdieuEnvoye` | `net::NkWebSocketClient::mGoodbyeSent` | field |
| `net::NkWebSocketClient::mAdieuRecu` | `net::NkWebSocketClient::mGoodbyeReceived` | field |
| `net::NkWebSocketClient::mAnnonce` | `net::NkWebSocketClient::mAnnouncement` | field |
| `net::NkWebSocketClient::mCle` | `net::NkWebSocketClient::mKey` | field |
| `net::NkWebSocketClient::mDepuis` | `net::NkWebSocketClient::mSince` | field |
| `net::NkWebSocketClient::mDernierRecu` | `net::NkWebSocketClient::mLastReceived` | field |
| `net::NkWebSocketClient::mEnvoyes` | `net::NkWebSocketClient::mSent` | field |
| `net::NkWebSocketClient::mErreur` | `net::NkWebSocketClient::mError` | field |
| `net::NkWebSocketClient::mEtat` | `net::NkWebSocketClient::mState` | field |
| `net::NkWebSocketClient::mEvenements` | `net::NkWebSocketClient::mEvents` | field |
| `net::NkWebSocketClient::mFinFermeture` | `net::NkWebSocketClient::mCloseEnd` | field |
| `net::NkWebSocketClient::mHeurePosee` | `net::NkWebSocketClient::mTimeSet` | field |
| `net::NkWebSocketClient::mHorloge` | `net::NkWebSocketClient::mClock` | field |
| `net::NkWebSocketClient::mLecteur` | `net::NkWebSocketClient::mReader` | field |
| `net::NkWebSocketClient::mMasques` | `net::NkWebSocketClient::mMasks` | field |
| `net::NkWebSocketClient::mMasquesPris` | `net::NkWebSocketClient::mMasksTaken` | field |
| `net::NkWebSocketClient::mPingEnvoye` | `net::NkWebSocketClient::mPingSent` | field |
| `net::NkWebSocketClient::mPrise` | `net::NkWebSocketClient::mSocket` | field |
| `net::NkWebSocketClient::mProtocole` | `net::NkWebSocketClient::mProtocol` | field |
| `net::NkWebSocketClient::mReponse` | `net::NkWebSocketClient::mResponse` | field |
| `net::NkWebSocketClient::mSortie` | `net::NkWebSocketClient::mOutput` | field |
| `net::NkWebSocketClient::mTampon` | `net::NkWebSocketClient::mBuffer` | field |
| `net::NkWebSocketHost::mAdresse` | `net::NkWebSocketHost::mAddress` | field |
| `net::NkWebSocketHost::mArret` | `net::NkWebSocketHost::mStop` | field |
| `net::NkWebSocketHost::mBornes` | `net::NkWebSocketHost::mBounds` | field |
| `net::NkWebSocketHost::mDernierNumero` | `net::NkWebSocketHost::mLastNumber` | field |
| `net::NkWebSocketHost::mEcoute` | `net::NkWebSocketHost::mListen` | field |
| `net::NkWebSocketHost::mEnTete` | `net::NkWebSocketHost::mHeader` | field |
| `net::NkWebSocketHost::mErreur` | `net::NkWebSocketHost::mError` | field |
| `net::NkWebSocketHost::mEvenements` | `net::NkWebSocketHost::mEvents` | field |
| `net::NkWebSocketHost::mFenetreJournal` | `net::NkWebSocketHost::mLogWindow` | field |
| `net::NkWebSocketHost::mHorloge` | `net::NkWebSocketHost::mClock` | field |
| `net::NkWebSocketHost::mLiens` | `net::NkWebSocketHost::mLinks` | field |
| `net::NkWebSocketHost::mLignesJournal` | `net::NkWebSocketHost::mLogLines` | field |
| `net::NkWebSocketHost::mLignesTues` | `net::NkWebSocketHost::mSuppressedLines` | field |
| `net::NkWebSocketHost::mOctetsEnAttente` | `net::NkWebSocketHost::mPendingBytes` | field |
| `net::NkWebSocketHost::mOuverts` | `net::NkWebSocketHost::mOpen` | field |
| `net::NkWebSocketHost::mOuvertures` | `net::NkWebSocketHost::mOpenings` | field |
| `net::NkWebSocketHost::mPlaces` | `net::NkWebSocketHost::mSlots` | field |
| `net::NkWebSocketHost::mProtocole` | `net::NkWebSocketHost::mProtocol` | field |
| `net::NkWebSocketHost::mRefus` | `net::NkWebSocketHost::mRefusal` | field |
| `net::NkWebSocketHost::mTampon` | `net::NkWebSocketHost::mBuffer` | field |
| `net::NkWebSocketHost::mValeurEnTete` | `net::NkWebSocketHost::mHeaderValue` | field |
| `net::NkWebSocketHost::NkLien::depuis` | `net::NkWebSocketHost::NkLink::since` | field |
| `net::NkWebSocketHost::NkLien::dernierExces` | `net::NkWebSocketHost::NkLink::lastExcess` | field |
| `net::NkWebSocketHost::NkLien::dernierRecu` | `net::NkWebSocketHost::NkLink::lastReceived` | field |
| `net::NkWebSocketHost::NkLien::envoyes` | `net::NkWebSocketHost::NkLink::sent` | field |
| `net::NkWebSocketHost::NkLien::etat` | `net::NkWebSocketHost::NkLink::state` | field |
| `net::NkWebSocketHost::NkLien::exces` | `net::NkWebSocketHost::NkLink::excess` | field |
| `net::NkWebSocketHost::NkLien::fermetureEnvoyee` | `net::NkWebSocketHost::NkLink::closeSent` | field |
| `net::NkWebSocketHost::NkLien::fermetureRecue` | `net::NkWebSocketHost::NkLink::closeReceived` | field |
| `net::NkWebSocketHost::NkLien::finFermeture` | `net::NkWebSocketHost::NkLink::closeEnd` | field |
| `net::NkWebSocketHost::NkLien::jetonsMessages` | `net::NkWebSocketHost::NkLink::tokensMessages` | field |
| `net::NkWebSocketHost::NkLien::jetonsOctets` | `net::NkWebSocketHost::NkLink::tokensBytes` | field |
| `net::NkWebSocketHost::NkLien::lecteur` | `net::NkWebSocketHost::NkLink::reader` | field |
| `net::NkWebSocketHost::NkLien::numero` | `net::NkWebSocketHost::NkLink::number` | field |
| `net::NkWebSocketHost::NkLien::pingEnvoye` | `net::NkWebSocketHost::NkLink::pingSent` | field |
| `net::NkWebSocketHost::NkLien::prise` | `net::NkWebSocketHost::NkLink::socket` | field |
| `net::NkWebSocketHost::NkLien::requete` | `net::NkWebSocketHost::NkLink::request` | field |
| `net::NkWebSocketHost::NkLien::sortie` | `net::NkWebSocketHost::NkLink::output` | field |
| `net::NkWebSocketHost::NkLien::sourd` | `net::NkWebSocketHost::NkLink::deaf` | field |
| `net::NkWebSocketServer::mEnTeteExige` | `net::NkWebSocketServer::mRequiredHeader` | field |
| `net::NkWebSocketServer::mProtocoleAccepte` | `net::NkWebSocketServer::mProtocolAccepted` | field |
| `net::NkWebSocketServer::mProtocoleRetenu` | `net::NkWebSocketServer::mProtocolKept` | field |
| `net::NkWebSocketServer::mRefusAuth` | `net::NkWebSocketServer::mAuthRefusal` | field |
| `net::NkWebSocketServer::mValeurExigee` | `net::NkWebSocketServer::mRequiredValue` | field |
