#include "NetworkSetup.h"
#include "../common/PacketType.h"
#include "../common/FleetLayout.h"
#include <iostream>
#include <thread>
#include <cstdint>
#include <fstream>
#include <ctime>

namespace {

    // Helper function to center status text on the screen
    void centerStatusText(sf::Text& text, float x = 500.f, float y = 300.f) {
        auto bounds = text.getLocalBounds();
        text.setOrigin({
            bounds.position.x + bounds.size.x / 2.f,
            bounds.position.y + bounds.size.y / 2.f
        });
        text.setPosition({x, y});
    }

    // Serialization helpers for FleetLayout and BoardViewSnapshot
    void writeFleetLayout(sf::Packet& packet, const FleetLayout& layout) {
        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 10; ++c) {
                packet << layout.grid[r][c];
            }
        }

        packet << static_cast<std::uint32_t>(layout.ships.size());
        for (const auto& ship : layout.ships) {
            packet << ship.start.row
                   << ship.start.col
                   << ship.length
                   << ship.horizontal;
        }
    }

    // Deserialization helper for FleetLayout
    void readFleetLayout(sf::Packet& packet, FleetLayout& layout) {
        layout.clear();

        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 10; ++c) {
                packet >> layout.grid[r][c];
            }
        }

        std::uint32_t shipCount = 0;
        packet >> shipCount;

        for (std::uint32_t i = 0; i < shipCount; ++i) {
            ShipPlacement ship{};
            packet >> ship.start.row
                   >> ship.start.col
                   >> ship.length
                   >> ship.horizontal;
            layout.ships.push_back(ship);
        }
    }

    // Serialization helper for BoardViewSnapshot
    void writeBoardViewSnapshot(sf::Packet& packet, const BoardViewSnapshot& view) {
        writeFleetLayout(packet, view.fleet);
        packet << view.shipsVisible;

        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 10; ++c) {
                packet << static_cast<std::int32_t>(view.marks[r][c]);
            }
        }
    }

    // Deserialization helper for BoardViewSnapshot
    void readBoardViewSnapshot(sf::Packet& packet, BoardViewSnapshot& view) {
        readFleetLayout(packet, view.fleet);
        packet >> view.shipsVisible;

        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 10; ++c) {
                std::int32_t mark = 0;
                packet >> mark;
                view.marks[r][c] = static_cast<BoardMarkSnapshot>(mark);
            }
        }
    }

}

NetworkSetup::NetworkSetup(const sf::Vector2f& windowSize)
    : btnHost(windowSize.x / 2 - 210, 200, 200, 50, "Host Game"),
      btnJoin(windowSize.x / 2 + 10, 200, 200, 50, "Join Game"),
      btnBack(windowSize.x / 2 - 100, 400, 200, 50, "Back"),
      statusText(font)
{
    if (!font.openFromFile("C:/Users/Klaud/Desktop/Sem 6/CaDP/project/Consolas-Regular.ttf")) {
        std::cerr << "Could not load font for NetworkSetup." << std::endl;
    }

    statusText.setFont(font);
    statusText.setCharacterSize(24);
    statusText.setFillColor(sf::Color::Yellow);
    statusText.setString("Select Network Role");
    centerStatusText(statusText, windowSize.x / 2.f, 300.f);
}

NetworkSetup::~NetworkSetup() {
    resetNetworkRuntime();
}

// Clean up network resources and stop threads
void NetworkSetup::startReceiving() {
    stopRequested = false;

    if (connectionThread.joinable()) {
        connectionThread.join();
    }

    connectionThread = std::thread(&NetworkSetup::receiveLoop, this);
}

void NetworkSetup::bindMatchState(
    GamePhase& phase,
    BattleTurn& currentTurn,
    bool& player1Ready,
    bool& player2Ready,
    bool& networkStartRequested,
    bool& networkPlayAgainRequested,
    Board& playerBoard,
    Board& enemyBoard
) {
    phasePtr = &phase;
    currentTurnPtr = &currentTurn;

    player1ReadyPtr = &player1Ready;
    player2ReadyPtr = &player2Ready;
    networkStartRequestedPtr = &networkStartRequested;
    networkPlayAgainRequestedPtr = &networkPlayAgainRequested;

    playerBoardPtr = &playerBoard;
    enemyBoardPtr = &enemyBoard;
}

bool NetworkSetup::consumeIncomingSyncState(SyncStateData& outState) {
    std::lock_guard<std::mutex> lock(syncStateMutex);

    if (!hasPendingSyncState) {
        return false;
    }

    outState = pendingSyncState;
    hasPendingSyncState = false;
    return true;
}

void NetworkSetup::saveSession(const std::string& id) {
    std::ofstream ofs("guest_session.txt");
    ofs << id; // Save the key to disk
}

std::string NetworkSetup::loadSession() {
    std::ifstream ifs("guest_session.txt");
    std::string id;
    ifs >> id; // Load the key back after restart
    return id;
}

void NetworkSetup::clearSavedSession() {
    currentSessionId.clear();
    std::ofstream ofs("guest_session.txt", std::ios::trunc);
}

void NetworkSetup::beginLocalClientDisconnectGrace() {
    localClientWaitingForReconnect = true;
    clientDisconnectTimedOut = false;
    localDisconnectClock.restart();

    connected = false;
    socket.disconnect();

    queueStatusMessage("YOU DISCONNECTED - RECONNECT IN 30 SEC TO CONTINUE", sf::Color::Yellow);

    if (connectionThread.joinable()) {
        connectionThread.join();
    }
}

void NetworkSetup::queueStatusMessage(const std::string& text, const sf::Color& color) {
    std::lock_guard<std::mutex> lock(statusMutex);
    pendingStatusMessage.text = text;
    pendingStatusMessage.color = color;
    pendingStatusMessage.pending = true;
}

void NetworkSetup::applyQueuedStatusMessage() {
    std::lock_guard<std::mutex> lock(statusMutex);
    if (!pendingStatusMessage.pending) {
        return;
    }

    statusText.setString(pendingStatusMessage.text);
    statusText.setFillColor(pendingStatusMessage.color);
    centerStatusText(statusText);

    pendingStatusMessage.pending = false;
}

void NetworkSetup::hostLogic() {
    sf::UdpSocket discoverySocket;

    if (discoverySocket.bind(54000) != sf::Socket::Status::Done) {
        std::cerr << "Could not bind UDP discovery socket." << std::endl;
    }
    discoverySocket.setBlocking(false);

    if (listener.listen(53000) == sf::Socket::Status::Done) {
        while (connecting && !connected && !stopRequested) {
            sf::Packet discoveryPacket;

            std::optional<sf::IpAddress> sender;
            unsigned short senderPort;

            if (!connecting || stopRequested) break;

            if (discoverySocket.receive(discoveryPacket, sender, senderPort) == sf::Socket::Status::Done) {
                std::string message;
                discoveryPacket >> message;
                if (message == "DISCOVER_BATTLESHIP_REQUEST" && sender.has_value()) {
                    sf::Packet response;
                    response << "BATTLESHIP_HOST_HERE";
                    (void)discoverySocket.send(response, sender.value(), senderPort);
                }
            }

            listener.setBlocking(false);
            if (listener.accept(socket) == sf::Socket::Status::Done) {
                connected = true;
                socket.setBlocking(true); 

                //for reconnecting logic
                currentSessionId = "SESSION_" + std::to_string(std::time(nullptr));
                sf::Packet idPacket;
                idPacket << static_cast<std::int32_t>(PacketType::SessionId) << currentSessionId;
                socket.send(idPacket);
            }
            sf::sleep(sf::milliseconds(100));
        }
    }
    connecting = false;
}

// Attempt to connect to a host, with fallback to LAN discovery if direct connection fails
void NetworkSetup::joinLogic(const std::string& ip) {

    //for reconnecting
    if (localClientWaitingForReconnect) {
        currentSessionId = loadSession();
    } else {
        clearSavedSession();
    } 

    if (stopRequested) {
        connecting = false;
        return;
    }

    auto targetIp = sf::IpAddress::resolve(ip);

    // Try Direct Connection first
    if (targetIp.has_value()) {
        if (socket.connect(targetIp.value(), 53000, sf::seconds(2)) == sf::Socket::Status::Done) {
            connected = true;
            
            if (localClientWaitingForReconnect && !currentSessionId.empty()) {
                sf::Packet rejoinPacket;
                rejoinPacket << static_cast<std::int32_t>(PacketType::RejoinRequest) << currentSessionId;
                sf::Socket::Status status = socket.send(rejoinPacket);
                if (status == sf::Socket::Status::Disconnected) {
                    std::cout << "Rejoin failed: Host disconnected." << std::endl;
                }
            }

            localClientWaitingForReconnect = false;
            clientDisconnectTimedOut = false;
            connecting = false;
            return;
        }
    }
    
    /* For normal first game logic*/
    sf::UdpSocket udp;
    udp.setBlocking(false);
    
    sf::IpAddress broadcastAddr = sf::IpAddress::Broadcast; 
    
    sf::Packet discoveryPacket;
    discoveryPacket << "DISCOVER_BATTLESHIP_REQUEST";

    bool hostFound = false;
    std::optional<sf::IpAddress> discoveredIp;

    for (int i = 0; i < 50; ++i) {
        if (!connecting || stopRequested) {
            break;
        }

        (void)udp.send(discoveryPacket, broadcastAddr, 54000);

        sf::Packet response;
        std::optional<sf::IpAddress> sender;
        unsigned short port;

        if (udp.receive(response, sender, port) == sf::Socket::Status::Done) {
            std::string reply;
            response >> reply;
            if (reply == "BATTLESHIP_HOST_HERE" && sender.has_value()) {
                discoveredIp = sender;
                hostFound = true;
                break;
            }
        }
        sf::sleep(sf::milliseconds(100));
    }

    if (hostFound && discoveredIp.has_value()) {
        std::cout << "Found host at: " << discoveredIp->toString() << std::endl;
        if (socket.connect(discoveredIp.value(), 53000, sf::seconds(5)) == sf::Socket::Status::Done) {
            connected = true;
            if (localClientWaitingForReconnect && !currentSessionId.empty()) {
                sf::Packet rejoinPacket;
                rejoinPacket << static_cast<std::int32_t>(PacketType::RejoinRequest) << currentSessionId;
                socket.send(rejoinPacket);
            }

            localClientWaitingForReconnect = false;
            clientDisconnectTimedOut = false;
        }
    } else {
        std::cerr << "No host discovered on the network." << std::endl;
        queueStatusMessage("No host discovered on the network.", sf::Color::Yellow);
    }
    
    connecting = false;
}

// Wait for a guest to reconnect after an unexpected disconnect, with a timeout
bool NetworkSetup::waitForGuestReconnect(float timeoutSeconds) {
    waitingForReconnect = true;
    returnToLobbyRequested = false;
    clientDisconnectTimedOut = false;

    socket.disconnect();

    // Keep the host listener alive. Do not close and re-bind it here.
    listener.setBlocking(false);

    sf::Clock reconnectClock;
    int lastLoggedSecond = -1;

    while (waitingForReconnect &&
        !stopRequested &&
        reconnectClock.getElapsedTime().asSeconds() < timeoutSeconds) {


        float timeElapsed = reconnectClock.getElapsedTime().asSeconds();
        int timeLeft = static_cast<int>(timeoutSeconds - timeElapsed);

        // update the reconnect countdown every second
        if (timeLeft != lastLoggedSecond && timeLeft >= 0) {
            lastLoggedSecond = timeLeft;
            std::string msg = "Time left: " + std::to_string(timeLeft) + "s";
            queueStatusMessage(msg, sf::Color::White); 
        }

        if (listener.accept(socket) == sf::Socket::Status::Done) {
            connected = true;
            waitingForReconnect = false;
            socket.setBlocking(true);

            // Re-send session id after reconnect
            sf::Packet idPacket;
            idPacket << static_cast<std::int32_t>(PacketType::SessionId) << currentSessionId;
            (void)socket.send(idPacket);
            setReconnectedSuccessfully(true);
            
            // Send full game snapshot after reconnect
            sendSyncStateToReconnectedClient();
            

            return true;
        }

        sf::sleep(sf::milliseconds(100));
    }

    if (!waitingForReconnect || stopRequested) {
        return false;
    }

    waitingForReconnect = false;
    clientDisconnectTimedOut = true;
    returnToLobbyRequested = true;
    return false;
}

// After a guest reconnects, the host needs to send the full game state so the client can resync
void NetworkSetup::sendSyncStateToReconnectedClient() {
    if (!phasePtr || !currentTurnPtr ||
        !player1ReadyPtr || !player2ReadyPtr ||
        !networkStartRequestedPtr || !networkPlayAgainRequestedPtr ||
        !playerBoardPtr || !enemyBoardPtr) {
        return;
    }

    SyncStateData sync{};
    sync.phase = *phasePtr;
    sync.currentTurn = *currentTurnPtr;
    sync.player1Ready = *player1ReadyPtr;
    sync.player2Ready = *player2ReadyPtr;
    sync.networkStartRequested = *networkStartRequestedPtr;
    sync.networkPlayAgainRequested = *networkPlayAgainRequestedPtr;

    sync.opponentReady = opponentReady.load();
    sync.opponentStartRequested = opponentStartRequested.load();
    sync.opponentPlayAgainRequested = opponentPlayAgainRequested.load();
    sync.opponentGameOver = opponentGameOver.load();

    // Host sends CLIENT perspective:
    sync.playerBoardView = enemyBoardPtr->exportViewSnapshot();
    sync.enemyBoardView = playerBoardPtr->exportViewSnapshot();

    // The client must see their own ships after reconnect.
    sync.playerBoardView.shipsVisible = true;

    // The enemy board should stay hidden.
    sync.enemyBoardView.shipsVisible = false;

    sf::Packet packet;
    packet << static_cast<std::int32_t>(PacketType::SyncState)
           << static_cast<std::int32_t>(sync.phase)
           << static_cast<std::int32_t>(sync.currentTurn)
           << sync.player1Ready
           << sync.player2Ready
           << sync.networkStartRequested
           << sync.networkPlayAgainRequested
           << sync.opponentReady
            << sync.opponentStartRequested
            << sync.opponentPlayAgainRequested
            << sync.opponentGameOver;

    writeBoardViewSnapshot(packet, sync.playerBoardView);
    writeBoardViewSnapshot(packet, sync.enemyBoardView);

    (void)socket.send(packet);
}

void NetworkSetup::applyIncomingSyncFlags(const SyncStateData& sync) {
    opponentReady = sync.opponentReady;
    opponentStartRequested = sync.opponentStartRequested;
    opponentPlayAgainRequested = sync.opponentPlayAgainRequested;
    opponentGameOver = sync.opponentGameOver;
}

// Main loop for receiving packets from the network and updating game state accordingly
void NetworkSetup::receiveLoop() {
    while (connected) {
        if (stopRequested) {
            break;
        }

        sf::Packet packet;
        auto status = socket.receive(packet);

        if (status == sf::Socket::Status::Done) {
            std::int32_t type = 0;
            packet >> type;

            if (type == static_cast<std::int32_t>(PacketType::Ready)) {
                FleetLayout guestLayout;
                guestLayout.clear();

                std::int32_t shipCount = 0;
                packet >> shipCount;

                for (int i = 0; i < shipCount; ++i) {
                    std::int32_t r = 0;
                    std::int32_t c = 0;
                    std::int32_t s = 0;
                    bool h = false;

                    packet >> r >> c >> s >> h;

                    ShipPlacement ship{};
                    ship.start = { static_cast<int>(r), static_cast<int>(c) };
                    ship.length = static_cast<int>(s);
                    ship.horizontal = h;

                    guestLayout.ships.push_back(ship);

                    for (int j = 0; j < ship.length; ++j) {
                        int row = ship.start.row + (ship.horizontal ? 0 : j);
                        int col = ship.start.col + (ship.horizontal ? j : 0);

                        if (row >= 0 && row < 10 && col >= 0 && col < 10) {
                            guestLayout.grid[row][col] = 1;
                        }
                    }
                }

                if (enemyLogicPtr) {
                    enemyLogicPtr->clear();
                    enemyLogicPtr->placeFleet(guestLayout);
                }

                if (enemyBoardPtr) {
                    enemyBoardPtr->importFleetLayout(guestLayout);
                    enemyBoardPtr->setShipsVisible(false);
                }

                opponentReady = true;
            }
            else if (type == static_cast<std::int32_t>(PacketType::Shot)) {
                std::int32_t r = 0;
                std::int32_t c = 0;
                packet >> r >> c;
                lastReceivedShot.store({ static_cast<int8_t>(r), static_cast<int8_t>(c), true });
            }
            else if (type == static_cast<std::int32_t>(PacketType::Result)) {
                std::int32_t res = 0;
                std::int32_t r = 0;
                std::int32_t c = 0;
                std::int32_t count = 0;

                packet >> res >> r >> c >> count;

                IncomingResult received{};
                received.res = res;
                received.row = static_cast<int8_t>(r);
                received.col = static_cast<int8_t>(c);
                received.sunkCount = static_cast<int8_t>(count);
                received.pending = true;

                for (int i = 0; i < count && i < 10; ++i) {
                    std::int32_t sr = 0;
                    std::int32_t sc = 0;
                    packet >> sr >> sc;
                    received.sunkRows[i] = static_cast<int8_t>(sr);
                    received.sunkCols[i] = static_cast<int8_t>(sc);
                }

                lastReceivedResult.store(received);
            }
            else if (type == static_cast<std::int32_t>(PacketType::StartGame)) {
                opponentStartRequested = true;
            }
            else if (type == static_cast<std::int32_t>(PacketType::GameOver)) {
                opponentGameOver = true;
            }
            else if (type == static_cast<std::int32_t>(PacketType::PlayAgain)) {
                opponentPlayAgainRequested = true;
            }
            else if (type == static_cast<std::int32_t>(PacketType::SessionId)) {
                packet >> currentSessionId;
                saveSession(currentSessionId);
            }
            else if (type == static_cast<std::int32_t>(PacketType::LeaveMatch)) {
                connected = false;

                if (isHostUser) {
                    queueStatusMessage("Client disconnected.\nWaiting for reconnect...\nGame paused.", sf::Color::White);

                    if (waitForGuestReconnect(30.f)) {
                        continue;
                    }

                    queueStatusMessage("YOU DISCONNECTED - GAME OVER", sf::Color::Red);
                    returnToLobbyRequested = true;
                }

                break;
            }
            else if (type == static_cast<std::int32_t>(PacketType::HostShutdown)) {
                waitingForReconnect = false;
                connected = false;
                clearSavedSession();

                queueStatusMessage("HOST DISCONNECTED - GAME OVER", sf::Color::Red);
                returnToLobbyRequested = true;
                break;
            }
            else if (type == static_cast<std::int32_t>(PacketType::SyncState)) {
                SyncStateData sync{};

                std::int32_t phaseValue = 0;
                std::int32_t turnValue = 0;

                packet >> phaseValue
                       >> turnValue
                       >> sync.player1Ready
                       >> sync.player2Ready
                       >> sync.networkStartRequested
                       >> sync.networkPlayAgainRequested
                       >> sync.opponentReady
                       >> sync.opponentStartRequested
                       >> sync.opponentPlayAgainRequested
                       >> sync.opponentGameOver;

                sync.phase = static_cast<GamePhase>(phaseValue);
                sync.currentTurn = static_cast<BattleTurn>(turnValue);

                readBoardViewSnapshot(packet, sync.playerBoardView);
                readBoardViewSnapshot(packet, sync.enemyBoardView);

                std::lock_guard<std::mutex> lock(syncStateMutex);
                pendingSyncState = sync;
                hasPendingSyncState = true;
            }
        }
        else if (status == sf::Socket::Status::Disconnected || status == sf::Socket::Status::Error) {
            connected = false;

            if (stopRequested) {
                break;
            }

            if (isHostUser) {
                queueStatusMessage("Client disconnected.\nWaiting for reconnect...\nGame paused.", sf::Color::White);

                if (waitForGuestReconnect(30.f)) {
                    continue;
                }

                queueStatusMessage("CLIENT DISCONNECTED - GAME OVER", sf::Color::Red);
                returnToLobbyRequested = true;
            } else {
                clearSavedSession();
                queueStatusMessage("HOST DISCONNECTED - GAME OVER", sf::Color::Red);
                returnToLobbyRequested = true;
            }

            break;
        }
    }
}

NetworkSetup::ShotData NetworkSetup::getIncomingShot() {
    IncomingShot s = lastReceivedShot.load();
    if (s.pending) {
        lastReceivedShot.store({s.row, s.col, false});
        return { (int)s.row, (int)s.col, true };
    }
    return {0, 0, false};
}

NetworkSetup::ResultData NetworkSetup::getIncomingResult() {
    IncomingResult r = lastReceivedResult.load();

    if (r.pending) {
        lastReceivedResult.store(IncomingResult{});

        ResultData result{};
        result.res = r.res;
        result.r = static_cast<int>(r.row);
        result.c = static_cast<int>(r.col);
        result.pending = true;
        result.sunkCount = static_cast<int>(r.sunkCount);

        for (int i = 0; i < result.sunkCount && i < 10; ++i) {
            result.sunkRows[i] = static_cast<int>(r.sunkRows[i]);
            result.sunkCols[i] = static_cast<int>(r.sunkCols[i]);
        }

        return result;
    }

    return ResultData{};
}

// Handle user input events for the network setup screen, including button clicks and status message timing
GameMode NetworkSetup::handleEvents(sf::RenderWindow& window, const sf::Event& event) {
    applyQueuedStatusMessage();

    if (btnBack.isClicked(window, event)){ 
        if (connecting) {
            resetNetworkRuntime();
            statusText.setString("Select Network Role");
            statusText.setFillColor(sf::Color::Yellow);
            centerStatusText(statusText);
            return GameMode::Network; 
        } else {
            return GameMode::Menu;
        }
    }

    if (connecting) return GameMode::Network;

    if (btnHost.isClicked(window, event)) {
        resetNetworkRuntime();

        connecting = true;
        isHostUser = true;
        statusText.setString("Waiting for a client...");
        statusText.setFillColor(sf::Color::Yellow);
        centerStatusText(statusText);

        connectionThread = std::thread(&NetworkSetup::hostLogic, this);
    }

    if (btnJoin.isClicked(window, event)) {
        if (!localClientWaitingForReconnect) {
            resetNetworkRuntime();
        } else {
            stopRequested = false;
            connecting = false;
            connected = false;

            if (connectionThread.joinable()) {
                connectionThread.join();
            }
        }

        connecting = true;
        isHostUser = false;
        statusText.setString("Connecting...");
        statusText.setFillColor(sf::Color::Yellow);
        centerStatusText(statusText);

        connectionThread = std::thread(&NetworkSetup::joinLogic, this, "127.0.0.1");
    }

    if (showingErrorStatus) {
        if (errorDisplayClock.getElapsedTime().asSeconds() > 4.0f) {
            statusText.setString("Select Network Role");
            statusText.setFillColor(sf::Color::Yellow);
            centerStatusText(statusText);
            showingErrorStatus = false;
        }
    }

    
    if (connected) return GameMode::NetworkGame;

    return GameMode::Network;
}

void NetworkSetup::draw(sf::RenderWindow& window) {
    applyQueuedStatusMessage();

    // Host-side timeout: client did not reconnect in time
    if (clientDisconnectTimedOut) {
        statusText.setString("CLIENT DISCONNECTED - GAME OVER");
        statusText.setFillColor(sf::Color::Red);
        centerStatusText(statusText);
        showingErrorStatus = true;
        errorDisplayClock.restart();
        clientDisconnectTimedOut = false;
    }

    // Client-side timeout: this client disconnected and did not reconnect in 30s
    if (localClientWaitingForReconnect &&
        localDisconnectClock.getElapsedTime().asSeconds() >= 30.f) {
        statusText.setString("YOU DISCONNECTED - GAME OVER");
        statusText.setFillColor(sf::Color::Red);
        centerStatusText(statusText);

        localClientWaitingForReconnect = false;
        clientDisconnectTimedOut = true;
        returnToLobbyRequested = true;
        clearSavedSession();

        showingErrorStatus = true;
        errorDisplayClock.restart();
    }

    window.draw(statusText);

    if (connecting) {
        btnBack.setText("Quit / Cancel");
    } else {
        btnBack.setText("Back");
        btnHost.draw(window);
        btnJoin.draw(window);
    }

    btnBack.draw(window);
}

void NetworkSetup::resetMatchFlags() {
    opponentReady = false;
    opponentStartRequested = false;
    opponentGameOver = false;
    opponentPlayAgainRequested = false;

    lastReceivedShot.store(IncomingShot{});
    lastReceivedResult.store(IncomingResult{});
}

void NetworkSetup::disconnect() {
    stopRequested = true;
    waitingForReconnect = false;

    connected = false;
    connecting = false;

    socket.disconnect();
    listener.close();

    localClientWaitingForReconnect = false;
    clientDisconnectTimedOut = false;
    returnToLobbyRequested = false;

    if (isHostUser) {
        statusText.setString("YOU DISCONNECTED - GAME OVER");
        statusText.setFillColor(sf::Color::Red);
        centerStatusText(statusText);
    } else {
        beginLocalClientDisconnectGrace();
        return;
    }

    if (connectionThread.joinable()) {
        connectionThread.join();
    }

    stopRequested = false;
}

void NetworkSetup::resetNetworkRuntime() {
    stopRequested = true;
    connecting = false;
    connected = false;
    waitingForReconnect = false;

    socket.disconnect();
    listener.close();

    if (connectionThread.joinable()) {
        //connectionThread.join();
        connectionThread.detach();
    }

    opponentReady = false;
    opponentStartRequested = false;
    opponentGameOver = false;
    opponentPlayAgainRequested = false;

    lastReceivedShot.store(IncomingShot{});
    lastReceivedResult.store(IncomingResult{});

    localClientWaitingForReconnect = false;
    clientDisconnectTimedOut = false;
    showingErrorStatus = false;

    stopRequested = false;
}

bool NetworkSetup::getPendingStatusText(std::string& outText) {
    std::lock_guard<std::mutex> lock(statusMutex);
    
    // Zwracamy tekst tylko wtedy, gdy wątek sieciowy wrzucił coś nowego
    if (!pendingStatusMessage.pending) {
        return false;
    }
    
    outText = pendingStatusMessage.text;
    pendingStatusMessage.pending = false; // Czyścimy flagę oczekiwania
    return true;
}