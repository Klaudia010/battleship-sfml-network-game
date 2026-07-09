#ifndef NETWORK_SETUP_H
#define NETWORK_SETUP_H

#include <SFML/Graphics.hpp>
#include <SFML/Network.hpp>
#include "../Button.h"
#include "../Board.h"
#include "../common/GameMode.h"
#include "../common/GamePhase.h"
#include "../common/BattleTurn.h"
#include "../core/GameBoard.h"
#include <mutex>
#include <thread>
#include <atomic>
#include <cstdint>
#include <array>
#include <string>

/* NetworkSetup class to manage hosting/joining games, sending/receiving game state, and synchronizing game 
flow between two players over the network.*/
class NetworkSetup {
public:
    // Structs for thread-safe data transfer
    struct ShotData {
        int r = 0;
        int c = 0;
        bool pending = false;
    };

    struct ResultData {
        std::int32_t res = 0;
        int r = 0;
        int c = 0;
        bool pending = false;

        int sunkCount = 0;
        std::array<int, 10> sunkRows{};
        std::array<int, 10> sunkCols{};
    };

    struct SyncStateData {
        GamePhase phase = GamePhase::Player1Setup;
        BattleTurn currentTurn = BattleTurn::Player1;

        bool player1Ready = false;
        bool player2Ready = false;
        bool networkStartRequested = false;
        bool networkPlayAgainRequested = false;

        BoardViewSnapshot playerBoardView;
        BoardViewSnapshot enemyBoardView;

        bool opponentReady = false;
        bool opponentStartRequested = false;
        bool opponentPlayAgainRequested = false;
        bool opponentGameOver = false;
    };

    void bindMatchState(
        GamePhase& phase,
        BattleTurn& currentTurn,
        bool& player1Ready,
        bool& player2Ready,
        bool& networkStartRequested,
        bool& networkPlayAgainRequested,
        Board& playerBoard,
        Board& enemyBoard
    );

    bool consumeIncomingSyncState(SyncStateData& outState);

    NetworkSetup(const sf::Vector2f& windowSize);
    ~NetworkSetup();

    // Prevent copying to avoid thread/socket issues
    NetworkSetup(const NetworkSetup&) = delete;
    NetworkSetup& operator=(const NetworkSetup&) = delete;

    // Interface for main loop
    GameMode handleEvents(sf::RenderWindow& window, const sf::Event& event);
    void draw(sf::RenderWindow& window);
    
    // Getters for networking state
    sf::TcpSocket& getSocket() { return socket; }
    bool isConnected() const { return connected; }
    bool isHost() const { return isHostUser; }
    std::atomic<bool>& isOpponentReady() { return opponentReady; }
    std::atomic<bool>& isOpponentStartRequested() { return opponentStartRequested; }
    std::atomic<bool>& isOpponentGameOver() { return opponentGameOver; }
    std::atomic<bool>& isOpponentPlayAgainRequested() { return opponentPlayAgainRequested; }

    void resetMatchFlags();

    // Concurrency: Thread management and data consumption
    void startReceiving();
    void saveSession(const std::string &id);
    std::string loadSession();
    ShotData getIncomingShot();
    ResultData getIncomingResult();

    const std::string& getSessionId() const { return currentSessionId; }
    sf::TcpListener& getListener() { return listener; }
    void setConnected(bool value) { connected = value; }

    void setLogicBoards(GameBoard& player, GameBoard& enemy) {
        playerLogicPtr = &player;
        enemyLogicPtr = &enemy;
    }

    void disconnect();

    bool isWaitingForReconnect() const { return waitingForReconnect; }
    bool isReconnectedSuccessfully() const { return reconnectedSuccessfully; }
    void setReconnectedSuccessfully(bool value) { reconnectedSuccessfully = value; }

    bool consumeReturnToLobbyRequested() {
        return returnToLobbyRequested.exchange(false);
    }

    struct PendingStatusMessage {
        std::string text = "";
        sf::Color color = sf::Color::Yellow;
        bool pending = false;
    };

    void applyIncomingSyncFlags(const SyncStateData& sync);

    bool isLocalClientWaitingForReconnect() const { return localClientWaitingForReconnect; }
    bool hasClientDisconnectTimedOut() const { return clientDisconnectTimedOut; }

    void beginLocalClientDisconnectGrace();
    void clearSavedSession();
    bool getPendingStatusText(std::string &outText);

private:

    std::string currentSessionId;

    // Internal data structures (32-bit aligned for atomic safety)
    struct IncomingShot {
        int8_t row, col;
        bool pending = false;
    };

    struct IncomingResult {
        std::int32_t res = 0;
        int8_t row = 0;
        int8_t col = 0;
        int8_t sunkCount = 0;
        std::array<int8_t, 10> sunkRows{};
        std::array<int8_t, 10> sunkCols{};
        bool pending = false;
    };

    // UI Elements
    Button btnHost;
    Button btnJoin;
    Button btnBack;
    sf::Font font;
    sf::Text statusText;

    // Networking
    sf::TcpSocket socket;
    sf::TcpListener listener;
    bool isHostUser = false;

    // Thread-safe state flags
    std::atomic<bool> connected{false};
    std::atomic<bool> connecting{false};
    std::atomic<bool> opponentReady{false};
    std::atomic<bool> opponentStartRequested{false};
    std::atomic<bool> opponentGameOver{false};
    std::atomic<bool> opponentPlayAgainRequested{false};
    std::atomic<bool> waitingForReconnect{false};
    std::atomic<bool> reconnectedSuccessfully{false};
    std::atomic<bool> returnToLobbyRequested{false};
    std::atomic<bool> clientDisconnectTimedOut{false};
    std::atomic<IncomingShot> lastReceivedShot{IncomingShot{}};
    std::atomic<IncomingResult> lastReceivedResult{IncomingResult{}};
    std::atomic<bool> stopRequested{false};
    
    std::thread connectionThread;

    // Logic functions
    void hostLogic();
    void joinLogic(const std::string& ip);
    void receiveLoop();

    bool waitForGuestReconnect(float timeoutSeconds = 30.f);
    void sendSyncStateToReconnectedClient();

    //For reconnecting logic
    GameBoard* playerLogicPtr = nullptr;
    GameBoard* enemyLogicPtr = nullptr;

    GamePhase* phasePtr = nullptr;
    BattleTurn* currentTurnPtr = nullptr;

    bool* player1ReadyPtr = nullptr;
    bool* player2ReadyPtr = nullptr;
    bool* networkStartRequestedPtr = nullptr;
    bool* networkPlayAgainRequestedPtr = nullptr;

    Board* playerBoardPtr = nullptr;
    Board* enemyBoardPtr = nullptr;

    std::mutex syncStateMutex;
    SyncStateData pendingSyncState;
    bool hasPendingSyncState = false;

    sf::Clock errorDisplayClock;
    bool showingErrorStatus = false;

    bool localClientWaitingForReconnect = false;
    sf::Clock localDisconnectClock;

    std::mutex statusMutex;
    PendingStatusMessage pendingStatusMessage;

    void queueStatusMessage(const std::string& text, const sf::Color& color);
    void applyQueuedStatusMessage();
    void resetNetworkRuntime();
};

#endif
