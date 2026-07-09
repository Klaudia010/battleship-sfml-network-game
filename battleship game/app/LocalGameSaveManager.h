#pragma once

#include <optional>
#include <fstream>
#include <filesystem>
#include "LocalGameSave.h"
#include "LocalSaveHelpers.h"

class LocalGameSaveManager {
public:
    // Check if a saved game file exists.
    static bool hasSave() {
        return std::filesystem::exists("battleship.dat");
    }

    // Save the current game state to a binary file.
    static void save(const LocalGameSave& originalSave) {
        FlatLocalGameSave flat = convertToFlat(originalSave); 
        std::ofstream ofs("battleship.dat", std::ios::binary | std::ios::trunc);
        if (ofs.is_open()) {
            ofs.write(reinterpret_cast<const char*>(&flat), sizeof(FlatLocalGameSave));
            ofs.close();
        }
    }

    // Load the game state from a binary file, if it exists. Returns std::nullopt if no save is found.
    static std::optional<LocalGameSave> load() {
        if (!hasSave()) return std::nullopt;

        FlatLocalGameSave flat;
        std::ifstream ifs("battleship.dat", std::ios::binary);
        if (ifs.is_open()) {
            ifs.read(reinterpret_cast<char*>(&flat), sizeof(FlatLocalGameSave));
            ifs.close();

            
            LocalGameSave s;
            s.hasSavedGame = flat.hasSavedGame;
            s.phase = flat.phase;
            s.currentTurn = flat.currentTurn;
            s.player1Ready = flat.player1Ready;
            s.player2Ready = flat.player2Ready;
            s.player1Layout = unflattenLayout(flat.player1Layout);
            s.player2Layout = unflattenLayout(flat.player2Layout);
            
            
            s.playerLogic.fleet = unflattenLayout(flat.playerLogic.fleet);
            s.enemyLogic.fleet = unflattenLayout(flat.enemyLogic.fleet);
            for (int r = 0; r < 10; ++r) {
                for (int c = 0; c < 10; ++c) {
                    s.playerLogic.shots[r][c] = flat.playerLogic.shots[r][c];
                    s.enemyLogic.shots[r][c] = flat.enemyLogic.shots[r][c];
                }
            }

            s.playerBoardView.fleet = unflattenLayout(flat.playerBoardView.fleet);
            s.playerBoardView.shipsVisible = flat.playerBoardView.shipsVisible;
            s.enemyBoardView.fleet = unflattenLayout(flat.enemyBoardView.fleet);
            s.enemyBoardView.shipsVisible = flat.enemyBoardView.shipsVisible;
            for(int r=0; r<10; ++r) for(int c=0; c<10; ++c) {
                s.playerBoardView.marks[r][c] = flat.playerBoardView.marks[r][c];
                s.enemyBoardView.marks[r][c] = flat.enemyBoardView.marks[r][c];
            }

            return s;
        }
        return std::nullopt;
    }

    static void clear() {
        if (hasSave()) std::filesystem::remove("battleship.dat");
    }
};