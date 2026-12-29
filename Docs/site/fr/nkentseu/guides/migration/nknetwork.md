---
titre: Migration de NKNetwork : anciens et nouveaux noms
resume: Les anciens noms de NKNetwork et leurs noms anglais, tirés des tables de renommage.
ordre: 91
versions: dev
cles: migration renommage anciens noms nouveaux noms anglais énumérations en-têtes nknetwork
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->
<!-- Page produite par Tools/EnglishNaming/nk_migration_guide.py : ne pas l'écrire à la main. -->

Le guide complet et la méthode : [Passer aux noms anglais](@/guides/migration-noms-anglais).

## Les noms

| Ancien nom | Nouveau nom | Genre |
|---|---|---|
| `net::NkWebSocketHost::NkLien` | `net::NkWebSocketHost::NkLink` | structure |
| `net::NkAddress::Family::NK_IP_V4` | `net::NkAddress::Family::NK_Family_V4` | valeur d'énumération |
| `net::NkAddress::Family::NK_IP_V6` | `net::NkAddress::Family::NK_Family_V6` | valeur d'énumération |
| `net::NkConnectionState::NK_CONNECTION_DISCONNECTED` | `net::NkConnectionState::NK_ConnectionState_Disconnected` | valeur d'énumération |
| `net::NkConnectionState::NK_CONNECTION_DISCONNECTING` | `net::NkConnectionState::NK_ConnectionState_Disconnecting` | valeur d'énumération |
| `net::NkConnectionState::NK_CONNECTION_ESTABLISHED` | `net::NkConnectionState::NK_ConnectionState_Established` | valeur d'énumération |
| `net::NkConnectionState::NK_CONNECTION_SYN_RECEIVED` | `net::NkConnectionState::NK_ConnectionState_Syn_Received` | valeur d'énumération |
| `net::NkConnectionState::NK_CONNECTION_SYN_SENT` | `net::NkConnectionState::NK_ConnectionState_Syn_Sent` | valeur d'énumération |
| `net::NkConnectionState::NK_CONNECTION_TIMED_OUT` | `net::NkConnectionState::NK_ConnectionState_Timed_Out` | valeur d'énumération |
| `net::NkHTTPMethod::NK_HTTP_DELETE` | `net::NkHTTPMethod::NK_HTTPMethod_Delete` | valeur d'énumération |
| `net::NkHTTPMethod::NK_HTTP_GET` | `net::NkHTTPMethod::NK_HTTPMethod_Get` | valeur d'énumération |
| `net::NkHTTPMethod::NK_HTTP_HEAD` | `net::NkHTTPMethod::NK_HTTPMethod_Head` | valeur d'énumération |
| `net::NkHTTPMethod::NK_HTTP_PATCH` | `net::NkHTTPMethod::NK_HTTPMethod_Patch` | valeur d'énumération |
| `net::NkHTTPMethod::NK_HTTP_POST` | `net::NkHTTPMethod::NK_HTTPMethod_Post` | valeur d'énumération |
| `net::NkHTTPMethod::NK_HTTP_PUT` | `net::NkHTTPMethod::NK_HTTPMethod_Put` | valeur d'énumération |
| `net::NkNetAuthority::NK_NET_AUTHORITY_CLIENT` | `net::NkNetAuthority::NK_NetAuthority_Client` | valeur d'énumération |
| `net::NkNetAuthority::NK_NET_AUTHORITY_SERVER` | `net::NkNetAuthority::NK_NetAuthority_Server` | valeur d'énumération |
| `net::NkNetAuthority::NK_NET_AUTHORITY_SHARED` | `net::NkNetAuthority::NK_NetAuthority_Shared` | valeur d'énumération |
| `net::NkNetChannel::NK_NET_CHANNEL_RELIABLE_ORDERED` | `net::NkNetChannel::NK_NetChannel_Reliable_Ordered` | valeur d'énumération |
| `net::NkNetChannel::NK_NET_CHANNEL_RELIABLE_UNORDERED` | `net::NkNetChannel::NK_NetChannel_Reliable_Unordered` | valeur d'énumération |
| `net::NkNetChannel::NK_NET_CHANNEL_SEQUENCED` | `net::NkNetChannel::NK_NetChannel_Sequenced` | valeur d'énumération |
| `net::NkNetChannel::NK_NET_CHANNEL_SYSTEM` | `net::NkNetChannel::NK_NetChannel_System` | valeur d'énumération |
| `net::NkNetChannel::NK_NET_CHANNEL_UNRELIABLE` | `net::NkNetChannel::NK_NetChannel_Unreliable` | valeur d'énumération |
| `net::NkNetResult::NK_NET_ALREADY_CONNECTED` | `net::NkNetResult::NK_NetResult_Already_Connected` | valeur d'énumération |
| `net::NkNetResult::NK_NET_AUTH_FAILED` | `net::NkNetResult::NK_NetResult_Auth_Failed` | valeur d'énumération |
| `net::NkNetResult::NK_NET_BANNED` | `net::NkNetResult::NK_NetResult_Banned` | valeur d'énumération |
| `net::NkNetResult::NK_NET_BUFFER_FULL` | `net::NkNetResult::NK_NetResult_Buffer_Full` | valeur d'énumération |
| `net::NkNetResult::NK_NET_CONNECTION_REFUSED` | `net::NkNetResult::NK_NetResult_Connection_Refused` | valeur d'énumération |
| `net::NkNetResult::NK_NET_INVALID_ARG` | `net::NkNetResult::NK_NetResult_Invalid_Arg` | valeur d'énumération |
| `net::NkNetResult::NK_NET_NOT_CONNECTED` | `net::NkNetResult::NK_NetResult_Not_Connected` | valeur d'énumération |
| `net::NkNetResult::NK_NET_NOT_INITIALIZED` | `net::NkNetResult::NK_NetResult_Not_Initialized` | valeur d'énumération |
| `net::NkNetResult::NK_NET_OK` | `net::NkNetResult::NK_NetResult_OK` | valeur d'énumération |
| `net::NkNetResult::NK_NET_PACKET_TOO_LARGE` | `net::NkNetResult::NK_NetResult_Packet_Too_Large` | valeur d'énumération |
| `net::NkNetResult::NK_NET_PLATFORM_UNSUPPORTED` | `net::NkNetResult::NK_NetResult_Platform_Unsupported` | valeur d'énumération |
| `net::NkNetResult::NK_NET_SOCKET_ERROR` | `net::NkNetResult::NK_NetResult_Socket_Error` | valeur d'énumération |
| `net::NkNetResult::NK_NET_TIMEOUT` | `net::NkNetResult::NK_NetResult_Timeout` | valeur d'énumération |
| `net::NkNetResult::NK_NET_UNKNOWN` | `net::NkNetResult::NK_NetResult_Unknown` | valeur d'énumération |
| `net::NkNetWorld::MsgType::NK_REPL_DESPAWN` | `net::NkNetWorld::MsgType::NK_MsgType_Despawn` | valeur d'énumération |
| `net::NkNetWorld::MsgType::NK_REPL_INPUT` | `net::NkNetWorld::MsgType::NK_MsgType_Input` | valeur d'énumération |
| `net::NkNetWorld::MsgType::NK_REPL_SNAPSHOT` | `net::NkNetWorld::MsgType::NK_MsgType_Snapshot` | valeur d'énumération |
| `net::NkRPCReliability::NK_RELIABLE` | `net::NkRPCReliability::NK_RPCReliability_Reliable` | valeur d'énumération |
| `net::NkRPCReliability::NK_RELIABLE_ORD` | `net::NkRPCReliability::NK_RPCReliability_Reliable_Ord` | valeur d'énumération |
| `net::NkRPCReliability::NK_UNRELIABLE` | `net::NkRPCReliability::NK_RPCReliability_Unreliable` | valeur d'énumération |
| `net::NkRPCType::NK_CLIENT_RPC` | `net::NkRPCType::NK_RPCType_Client_Rpc` | valeur d'énumération |
| `net::NkRPCType::NK_MULTI_CAST_RPC` | `net::NkRPCType::NK_RPCType_Multi_Cast_Rpc` | valeur d'énumération |
| `net::NkRPCType::NK_SERVER_RPC` | `net::NkRPCType::NK_RPCType_Server_Rpc` | valeur d'énumération |
| `net::NkRUDPFlags::kFlagAck` | `net::NkRUDPFlags::NK_RUDPFlags_Ack` | valeur d'énumération |
| `net::NkRUDPFlags::kFlagDisconnect` | `net::NkRUDPFlags::NK_RUDPFlags_Disconnect` | valeur d'énumération |
| `net::NkRUDPFlags::kFlagEncrypted` | `net::NkRUDPFlags::NK_RUDPFlags_Encrypted` | valeur d'énumération |
| `net::NkRUDPFlags::kFlagFragment` | `net::NkRUDPFlags::NK_RUDPFlags_Fragment` | valeur d'énumération |
| `net::NkRUDPFlags::kFlagHandshake` | `net::NkRUDPFlags::NK_RUDPFlags_Handshake` | valeur d'énumération |
| `net::NkRUDPFlags::kFlagOrdered` | `net::NkRUDPFlags::NK_RUDPFlags_Ordered` | valeur d'énumération |
| `net::NkRUDPFlags::kFlagPing` | `net::NkRUDPFlags::NK_RUDPFlags_Ping` | valeur d'énumération |
| `net::NkRUDPFlags::kFlagReliable` | `net::NkRUDPFlags::NK_RUDPFlags_Reliable` | valeur d'énumération |
| `net::NkSessionState::NK_SESSION_ENDED` | `net::NkSessionState::NK_SessionState_Ended` | valeur d'énumération |
| `net::NkSessionState::NK_SESSION_IDLE` | `net::NkSessionState::NK_SessionState_Idle` | valeur d'énumération |
| `net::NkSessionState::NK_SESSION_IN_PROGRESS` | `net::NkSessionState::NK_SessionState_In_Progress` | valeur d'énumération |
| `net::NkSessionState::NK_SESSION_LOADING` | `net::NkSessionState::NK_SessionState_Loading` | valeur d'énumération |
| `net::NkSessionState::NK_SESSION_LOBBY` | `net::NkSessionState::NK_SessionState_Lobby` | valeur d'énumération |
| `net::NkSocket::Type::NK_TCP` | `net::NkSocket::Type::NK_Socket_TCP` | valeur d'énumération |
| `net::NkSocket::Type::NK_UDP` | `net::NkSocket::Type::NK_Socket_UDP` | valeur d'énumération |
| `net::NkTlsAutoritesDansDossier` | `net::NkTlsAuthoritiesInFolder` | fonction |
| `net::NkTlsDossiersAutoritesAndroid` | `net::NkTlsAndroidAuthorityFolders` | fonction |
| `net::NkTlsClient::Avancer` | `net::NkTlsClient::Advance` | méthode |
| `net::NkTlsClient::Commencer` | `net::NkTlsClient::Begin` | méthode |
| `net::NkWebSocketClient::Ajouter` | `net::NkWebSocketClient::Append` | méthode |
| `net::NkWebSocketClient::Couper` | `net::NkWebSocketClient::Cut` | méthode |
| `net::NkWebSocketClient::Delais` | `net::NkWebSocketClient::Delays` | méthode |
| `net::NkWebSocketClient::DemanderOuverture` | `net::NkWebSocketClient::RequestOpening` | méthode |
| `net::NkWebSocketClient::Envoyer` | `net::NkWebSocketClient::Send` | méthode |
| `net::NkWebSocketClient::Finir` | `net::NkWebSocketClient::Finish` | méthode |
| `net::NkWebSocketClient::Lire` | `net::NkWebSocketClient::Read` | méthode |
| `net::NkWebSocketClient::LireReponse` | `net::NkWebSocketClient::ReadResponse` | méthode |
| `net::NkWebSocketClient::LireTrames` | `net::NkWebSocketClient::ReadFrames` | méthode |
| `net::NkWebSocketClient::OuvrirTls` | `net::NkWebSocketClient::OpenTls` | méthode |
| `net::NkWebSocketClient::Pousser` | `net::NkWebSocketClient::Push` | méthode |
| `net::NkWebSocketClient::Recevoir` | `net::NkWebSocketClient::Receive` | méthode |
| `net::NkWebSocketClient::Vider` | `net::NkWebSocketClient::Drain` | méthode |
| `net::NkWebSocketHost::Accepter` | `net::NkWebSocketHost::Accept` | méthode |
| `net::NkWebSocketHost::Annoncer` | `net::NkWebSocketHost::Announce` | méthode |
| `net::NkWebSocketHost::Balayer` | `net::NkWebSocketHost::Sweep` | méthode |
| `net::NkWebSocketHost::Compter` | `net::NkWebSocketHost::Count` | méthode |
| `net::NkWebSocketHost::Couper` | `net::NkWebSocketHost::Cut` | méthode |
| `net::NkWebSocketHost::Delais` | `net::NkWebSocketHost::Delays` | méthode |
| `net::NkWebSocketHost::Envoyer` | `net::NkWebSocketHost::Send` | méthode |
| `net::NkWebSocketHost::Fermer` | `net::NkWebSocketHost::Close` | méthode |
| `net::NkWebSocketHost::JetonDeMessage` | `net::NkWebSocketHost::MessageToken` | méthode |
| `net::NkWebSocketHost::Lire` | `net::NkWebSocketHost::Read` | méthode |
| `net::NkWebSocketHost::LireOuverture` | `net::NkWebSocketHost::ReadOpening` | méthode |
| `net::NkWebSocketHost::LireTrames` | `net::NkWebSocketHost::ReadFrames` | méthode |
| `net::NkWebSocketHost::NkLien::EnvoiFini` | `net::NkWebSocketHost::NkLink::SendFinished` | méthode |
| `net::NkWebSocketHost::Ouvrir` | `net::NkWebSocketHost::Open` | méthode |
| `net::NkWebSocketHost::Pousser` | `net::NkWebSocketHost::Push` | méthode |
| `net::NkWebSocketHost::RecevoirMessage` | `net::NkWebSocketHost::ReceiveMessage` | méthode |
| `net::NkWebSocketHost::Recharger` | `net::NkWebSocketHost::Reload` | méthode |
| `net::NkWebSocketHost::RefuserClient` | `net::NkWebSocketHost::RefuseClient` | méthode |
| `net::NkWebSocketHost::RefuserOuverture` | `net::NkWebSocketHost::RefuseOpening` | méthode |
| `net::NkWebSocketHost::Servir` | `net::NkWebSocketHost::Serve` | méthode |
| `net::NkWebSocketHost::Trouver` | `net::NkWebSocketHost::Find` | méthode |
| `net::NkWebSocketHost::TrouverOuvert` | `net::NkWebSocketHost::FindOpen` | méthode |
| `net::NkWebSocketHost::Vider` | `net::NkWebSocketHost::Drain` | méthode |
| `net::NkWebSocketServer::AccepterSousProtocole` | `net::NkWebSocketServer::AcceptSubprotocol` | méthode |
| `net::NkWebSocketServer::ExigerEnTete` | `net::NkWebSocketServer::RequireHeader` | méthode |
| `net::NkWebSocketServer::RefusAuthentification` | `net::NkWebSocketServer::AuthenticationRefusal` | méthode |
| `net::NkWebSocketServer::SousProtocole` | `net::NkWebSocketServer::Subprotocol` | méthode |
| `net::NkHTTPRequest::surCorps` | `net::NkHTTPRequest::onBody` | champ |
| `net::NkTlsClient::mutationEpingleIgnoree` | `net::NkTlsClient::mutationPinIgnored` | champ |
| `net::NkTlsClient::mutationSansVerification` | `net::NkTlsClient::mutationNoVerification` | champ |
| `net::NkWebSocketClient::mAdieuEnvoye` | `net::NkWebSocketClient::mGoodbyeSent` | champ |
| `net::NkWebSocketClient::mAdieuRecu` | `net::NkWebSocketClient::mGoodbyeReceived` | champ |
| `net::NkWebSocketClient::mAnnonce` | `net::NkWebSocketClient::mAnnouncement` | champ |
| `net::NkWebSocketClient::mCle` | `net::NkWebSocketClient::mKey` | champ |
| `net::NkWebSocketClient::mDepuis` | `net::NkWebSocketClient::mSince` | champ |
| `net::NkWebSocketClient::mDernierRecu` | `net::NkWebSocketClient::mLastReceived` | champ |
| `net::NkWebSocketClient::mEnvoyes` | `net::NkWebSocketClient::mSent` | champ |
| `net::NkWebSocketClient::mErreur` | `net::NkWebSocketClient::mError` | champ |
| `net::NkWebSocketClient::mEtat` | `net::NkWebSocketClient::mState` | champ |
| `net::NkWebSocketClient::mEvenements` | `net::NkWebSocketClient::mEvents` | champ |
| `net::NkWebSocketClient::mFinFermeture` | `net::NkWebSocketClient::mCloseEnd` | champ |
| `net::NkWebSocketClient::mHeurePosee` | `net::NkWebSocketClient::mTimeSet` | champ |
| `net::NkWebSocketClient::mHorloge` | `net::NkWebSocketClient::mClock` | champ |
| `net::NkWebSocketClient::mLecteur` | `net::NkWebSocketClient::mReader` | champ |
| `net::NkWebSocketClient::mMasques` | `net::NkWebSocketClient::mMasks` | champ |
| `net::NkWebSocketClient::mMasquesPris` | `net::NkWebSocketClient::mMasksTaken` | champ |
| `net::NkWebSocketClient::mPingEnvoye` | `net::NkWebSocketClient::mPingSent` | champ |
| `net::NkWebSocketClient::mPrise` | `net::NkWebSocketClient::mSocket` | champ |
| `net::NkWebSocketClient::mProtocole` | `net::NkWebSocketClient::mProtocol` | champ |
| `net::NkWebSocketClient::mReponse` | `net::NkWebSocketClient::mResponse` | champ |
| `net::NkWebSocketClient::mSortie` | `net::NkWebSocketClient::mOutput` | champ |
| `net::NkWebSocketClient::mTampon` | `net::NkWebSocketClient::mBuffer` | champ |
| `net::NkWebSocketHost::mAdresse` | `net::NkWebSocketHost::mAddress` | champ |
| `net::NkWebSocketHost::mArret` | `net::NkWebSocketHost::mStop` | champ |
| `net::NkWebSocketHost::mBornes` | `net::NkWebSocketHost::mBounds` | champ |
| `net::NkWebSocketHost::mDernierNumero` | `net::NkWebSocketHost::mLastNumber` | champ |
| `net::NkWebSocketHost::mEcoute` | `net::NkWebSocketHost::mListen` | champ |
| `net::NkWebSocketHost::mEnTete` | `net::NkWebSocketHost::mHeader` | champ |
| `net::NkWebSocketHost::mErreur` | `net::NkWebSocketHost::mError` | champ |
| `net::NkWebSocketHost::mEvenements` | `net::NkWebSocketHost::mEvents` | champ |
| `net::NkWebSocketHost::mFenetreJournal` | `net::NkWebSocketHost::mLogWindow` | champ |
| `net::NkWebSocketHost::mHorloge` | `net::NkWebSocketHost::mClock` | champ |
| `net::NkWebSocketHost::mLiens` | `net::NkWebSocketHost::mLinks` | champ |
| `net::NkWebSocketHost::mLignesJournal` | `net::NkWebSocketHost::mLogLines` | champ |
| `net::NkWebSocketHost::mLignesTues` | `net::NkWebSocketHost::mSuppressedLines` | champ |
| `net::NkWebSocketHost::mOctetsEnAttente` | `net::NkWebSocketHost::mPendingBytes` | champ |
| `net::NkWebSocketHost::mOuverts` | `net::NkWebSocketHost::mOpen` | champ |
| `net::NkWebSocketHost::mOuvertures` | `net::NkWebSocketHost::mOpenings` | champ |
| `net::NkWebSocketHost::mPlaces` | `net::NkWebSocketHost::mSlots` | champ |
| `net::NkWebSocketHost::mProtocole` | `net::NkWebSocketHost::mProtocol` | champ |
| `net::NkWebSocketHost::mRefus` | `net::NkWebSocketHost::mRefusal` | champ |
| `net::NkWebSocketHost::mTampon` | `net::NkWebSocketHost::mBuffer` | champ |
| `net::NkWebSocketHost::mValeurEnTete` | `net::NkWebSocketHost::mHeaderValue` | champ |
| `net::NkWebSocketHost::NkLien::depuis` | `net::NkWebSocketHost::NkLink::since` | champ |
| `net::NkWebSocketHost::NkLien::dernierExces` | `net::NkWebSocketHost::NkLink::lastExcess` | champ |
| `net::NkWebSocketHost::NkLien::dernierRecu` | `net::NkWebSocketHost::NkLink::lastReceived` | champ |
| `net::NkWebSocketHost::NkLien::envoyes` | `net::NkWebSocketHost::NkLink::sent` | champ |
| `net::NkWebSocketHost::NkLien::etat` | `net::NkWebSocketHost::NkLink::state` | champ |
| `net::NkWebSocketHost::NkLien::exces` | `net::NkWebSocketHost::NkLink::excess` | champ |
| `net::NkWebSocketHost::NkLien::fermetureEnvoyee` | `net::NkWebSocketHost::NkLink::closeSent` | champ |
| `net::NkWebSocketHost::NkLien::fermetureRecue` | `net::NkWebSocketHost::NkLink::closeReceived` | champ |
| `net::NkWebSocketHost::NkLien::finFermeture` | `net::NkWebSocketHost::NkLink::closeEnd` | champ |
| `net::NkWebSocketHost::NkLien::jetonsMessages` | `net::NkWebSocketHost::NkLink::tokensMessages` | champ |
| `net::NkWebSocketHost::NkLien::jetonsOctets` | `net::NkWebSocketHost::NkLink::tokensBytes` | champ |
| `net::NkWebSocketHost::NkLien::lecteur` | `net::NkWebSocketHost::NkLink::reader` | champ |
| `net::NkWebSocketHost::NkLien::numero` | `net::NkWebSocketHost::NkLink::number` | champ |
| `net::NkWebSocketHost::NkLien::pingEnvoye` | `net::NkWebSocketHost::NkLink::pingSent` | champ |
| `net::NkWebSocketHost::NkLien::prise` | `net::NkWebSocketHost::NkLink::socket` | champ |
| `net::NkWebSocketHost::NkLien::requete` | `net::NkWebSocketHost::NkLink::request` | champ |
| `net::NkWebSocketHost::NkLien::sortie` | `net::NkWebSocketHost::NkLink::output` | champ |
| `net::NkWebSocketHost::NkLien::sourd` | `net::NkWebSocketHost::NkLink::deaf` | champ |
| `net::NkWebSocketServer::mEnTeteExige` | `net::NkWebSocketServer::mRequiredHeader` | champ |
| `net::NkWebSocketServer::mProtocoleAccepte` | `net::NkWebSocketServer::mProtocolAccepted` | champ |
| `net::NkWebSocketServer::mProtocoleRetenu` | `net::NkWebSocketServer::mProtocolKept` | champ |
| `net::NkWebSocketServer::mRefusAuth` | `net::NkWebSocketServer::mAuthRefusal` | champ |
| `net::NkWebSocketServer::mValeurExigee` | `net::NkWebSocketServer::mRequiredValue` | champ |
