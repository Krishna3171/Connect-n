#include <iostream>
#include <vector>
#include <string>
#include <limits>
#include <algorithm>

class ConnectN {
private:
    int n;              // Number to connect
    int rows;
    int cols;
    std::vector<std::vector<char>> board;
    char currentPlayer;

public:
    ConnectN(int connectN) 
        : n(connectN), rows(connectN + 2), cols(connectN + 3), currentPlayer('X') {
        board.resize(rows, std::vector<char>(cols, ' '));
    }

    // getters
    int getCols() const { return cols; }
    int getRows() const { return rows; }
    int getN() const { return n; }
    char getCurrentPlayer() const { return currentPlayer; }

    void displayBoard() const {
        std::cout << "\n";
        for (int i = 0; i < rows; i++) {
            std::cout << "|";
            for (int j = 0; j < cols; j++) {
                std::cout << board[i][j] << "|";
            }
            std::cout << "\n";
        }
        for (int i = 0; i < cols; i++) {
            std::cout << " " << i;
        }
        std::cout << "\n\n";
    }

    // dropPiece places the current player's piece; returns false if invalid move
    bool dropPiece(int col) {
        if (col < 0 || col >= cols) return false;
        
        for (int row = rows - 1; row >= 0; row--) {
            if (board[row][col] == ' ') {
                board[row][col] = currentPlayer;
                return true;
            }
        }
        return false;
    }

    bool checkWin() const {
        // Check horizontal
        for (int r = 0; r < rows; r++) {
            for (int c = 0; c <= cols - n; c++) {
                bool win = true;
                for (int i = 0; i < n; i++) {
                    if (board[r][c + i] != currentPlayer) {
                        win = false;
                        break;
                    }
                }
                if (win) return true;
            }
        }

        // Check vertical
        for (int r = 0; r <= rows - n; r++) {
            for (int c = 0; c < cols; c++) {
                bool win = true;
                for (int i = 0; i < n; i++) {
                    if (board[r + i][c] != currentPlayer) {
                        win = false;
                        break;
                    }
                }
                if (win) return true;
            }
        }

        // Check diagonal (down-right)
        for (int r = 0; r <= rows - n; r++) {
            for (int c = 0; c <= cols - n; c++) {
                bool win = true;
                for (int i = 0; i < n; i++) {
                    if (board[r + i][c + i] != currentPlayer) {
                        win = false;
                        break;
                    }
                }
                if (win) return true;
            }
        }

        // Check diagonal (down-left)
        for (int r = 0; r <= rows - n; r++) {
            for (int c = n - 1; c < cols; c++) {
                bool win = true;
                for (int i = 0; i < n; i++) {
                    if (board[r + i][c - i] != currentPlayer) {
                        win = false;
                        break;
                    }
                }
                if (win) return true;
            }
        }

        return false;
    }

    bool isFull() const {
        for (int c = 0; c < cols; c++) {
            if (board[0][c] == ' ') return false;
        }
        return true;
    }

    void switchPlayer() {
        currentPlayer = (currentPlayer == 'X') ? 'O' : 'X';
    }
};

// Search constants
static const int WIN_SCORE = 100000;

// Depth-limited negamax. Returns score relative to the current player of 'state'.
// depth starts at 0. maxDepth controls search effort.
static int negamax(ConnectN state, int depth, int maxDepth) {
    // draw or reached max depth
    if (state.isFull() || depth >= maxDepth) return 0;

    int cols = state.getCols();

    int bestScore = -WIN_SCORE;
    for (int col = 0; col < cols; ++col) {
        ConnectN t = state;
        if (!t.dropPiece(col)) continue;
        // If this move wins for the current player, return a winning score favoring faster wins.
        if (t.checkWin()) {
            return WIN_SCORE - depth;
        }
        t.switchPlayer();
        int score = -negamax(t, depth + 1, maxDepth);
        if (score > bestScore) bestScore = score;
    }

    // If no legal moves, it's a draw.
    if (bestScore == -WIN_SCORE) return 0;
    return bestScore;
}

// Find best move using negamax with depth limit. Returns column or -1 if none.
static int findBestMove(const ConnectN &state, int maxDepth) {
    int bestCol = -1;
    int bestScore = -WIN_SCORE;
    int cols = state.getCols();

    for (int col = 0; col < cols; ++col) {
        ConnectN child = state;
        if (!child.dropPiece(col)) continue;
        if (child.checkWin()) return col; // immediate win
        child.switchPlayer();
        int score = -negamax(child, 1, maxDepth);
        if (score > bestScore) {
            bestScore = score;
            bestCol = col;
        }
    }
    return bestCol;
}

int main() {
    int n;
    std::cout << "Enter n for Connect-N game: ";
    if (!(std::cin >> n) || n < 1) {
        std::cout << "Invalid n.\n";
        return 1;
    }

    int botPlayerNum = 0;
    std::cout << "Which player is the bot? Enter 1 (player1=X) or 2 (player2=O): ";
    while (true) {
        if (!(std::cin >> botPlayerNum) || (botPlayerNum != 1 && botPlayerNum != 2)) {
            std::cout << "Invalid choice. Enter 1 or 2: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        } else break;
    }

    ConnectN game(n);
    char botPlayer = (botPlayerNum == 1) ? 'X' : 'O';

    const int SEARCH_DEPTH = 6; // tweak this for stronger/weaker bot

    std::cout << "Connect " << n << " Game! You play as "
              << ((botPlayer == 'X') ? 'O' : 'X') << ".\n";

    while (true) {
        game.displayBoard();

        if (game.getCurrentPlayer() == botPlayer) {
            std::cout << "Bot (" << botPlayer << ") is thinking...\n";
            int best = findBestMove(game, SEARCH_DEPTH);
            if (best < 0 || !game.dropPiece(best)) {
                std::cout << "Bot has no move. Game ends in a draw.\n";
                break;
            } else {
                std::cout << "Bot plays column " << best << ".\n";
            }
        } else {
            // human move
            int col = -1;
            std::cout << "Player " << game.getCurrentPlayer() << "'s turn. Enter column (0-" << game.getCols() - 1 << "): ";
            if (!(std::cin >> col)) {
                std::cout << "Invalid input. Try again.\n";
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                continue;
            }
            if (!game.dropPiece(col)) {
                std::cout << "Invalid move! Try again.\n";
                continue;
            }
        }

        // moved; display and check outcomes
        game.displayBoard();

        if (game.checkWin()) {
            std::cout << "Player " << game.getCurrentPlayer() << " wins!\n";
            break;
        }

        if (game.isFull()) {
            std::cout << "Game is a draw!\n";
            break;
        }

        game.switchPlayer();
    }

    return 0;
}