#pragma once
#include <cstdint>

enum class PacketType : std::int32_t {
    Ready = 1,
    Shot = 2,
    Result = 3,
    StartGame = 4,
    GameOver = 5,
    PlayAgain = 6,
    SessionId = 7,
    SyncState = 8,
    RejoinRequest = 9,
    LeaveMatch = 10,
    HostShutdown = 11
};
