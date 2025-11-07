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
    // Board fixed to 6 rows x 7 cols
    ConnectN(int connectN)
        : n(connectN), rows(6), cols(7), currentPlayer('X') {
        board.resize(rows, std::vector<char>(cols, ' '));
    }

    // copy/defaults fine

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

    // utilities for search

    // true if column has space
    bool canPlay(int col) const {
        if (col < 0 || col >= cols) return false;
        return board[0][col] == ' ';
    }

    // returns true if playing in col would immediately win for currentPlayer (without modifying this)
    bool isWinningMove(int col) const {
        if (!canPlay(col)) return false;
        ConnectN tmp = *this;
        if (!tmp.dropPiece(col)) return false;
        return tmp.checkWin();
    }

    // count pieces played
    int countPieces() const {
        int cnt = 0;
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c)
                if (board[r][c] != ' ') ++cnt;
        return cnt;
    }
};

// Depth-limited negamax with alpha-beta following your sample.
// Scores are in "moves" units: positive means win for current player, 0 draw.
// maxDepth controls search effort. depth is current ply (root = 0 or 1 depending on call).
static int negamax(ConnectN state, int alpha, int beta, int maxDepth, int depth) {
    // terminal or depth limit
    if (state.isFull() || depth >= maxDepth) return 0;

    int totalCells = state.getRows() * state.getCols();
    int played = state.countPieces();
    int remaining = totalCells - played;

    // immediate winning move check
    for (int x = 0; x < state.getCols(); ++x) {
        if (state.canPlay(x) && state.isWinningMove(x)) {
            // scale like sample: number of half-moves left gives priority to faster wins
            return (remaining + 1) / 2;
        }
    }

    // upper bound for current player (can't win in more than remaining moves/2)
    int maxScore = (remaining - 1) / 2;
    if (beta > maxScore) {
        beta = maxScore;
        if (alpha >= beta) return beta;
    }

    // move ordering: center-first to improve pruning
    std::vector<int> order;
    int center = state.getCols() / 2;
    order.push_back(center);
    for (int d = 1; d <= state.getCols(); ++d) {
        int r1 = center - d;
        int r2 = center + d;
        if (r2 < state.getCols()) order.push_back(r2);
        if (r1 >= 0) order.push_back(r1);
        if ((int)order.size() >= state.getCols()) break;
    }

    for (int idx = 0; idx < (int)order.size(); ++idx) {
        int x = order[idx];
        if (!state.canPlay(x)) continue;
        ConnectN child = state;
        child.dropPiece(x);
        // if that move was winning, we already caught it above, but safe to check here
        if (child.checkWin()) return (remaining + 1) / 2;
        child.switchPlayer();
        int score = -negamax(child, -beta, -alpha, maxDepth, depth + 1);
        if (score >= beta) return score; // beta cutoff
        if (score > alpha) alpha = score;
    }
    return alpha;
}

// Find best move using alpha-beta negamax with depth limit. Returns column or -1 if none.
static int findBestMove(const ConnectN &state, int maxDepth) {
    int bestCol = -1;
    int bestScore = std::numeric_limits<int>::min();
    int cols = state.getCols();

    // root window can be wide; using large bounds safe because negamax clamps.
    int alpha = std::numeric_limits<int>::min() / 4;
    int beta = std::numeric_limits<int>::max() / 4;

    // center-first order
    std::vector<int> order;
    int center = cols / 2;
    order.push_back(center);
    for (int d = 1; d <= cols; ++d) {
        int r1 = center - d;
        int r2 = center + d;
        if (r2 < cols) order.push_back(r2);
        if (r1 >= 0) order.push_back(r1);
        if ((int)order.size() >= cols) break;
    }

    for (int i = 0; i < (int)order.size(); ++i) {
        int col = order[i];
        if (!state.canPlay(col)) continue;
        ConnectN child = state;
        if (!child.dropPiece(col)) continue;
        if (child.checkWin()) return col; // immediate win for root player
        child.switchPlayer();
        int score = -negamax(child, -beta, -alpha, maxDepth, 1);
        if (score > bestScore) {
            bestScore = score;
            bestCol = col;
        }
        if (score > alpha) alpha = score; // update alpha for root
    }
    return bestCol;
}

int main() {
    int n;
    std::cout << "Enter n for Connect-N game (3-6): ";
    while (true) {
        if (!(std::cin >> n) || n < 3 || n > 6) {
            std::cout << "Invalid n. Please enter a number between 3 and 6: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        } else break;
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

    const int SEARCH_DEPTH = 8; // tweak depth for strength/performance

    std::cout << "Connect " << n << " Game on a 6x7 board! You play as "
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
            // Before asking the human, compute a recommendation for the human move
            int recommendation = findBestMove(game, SEARCH_DEPTH);
            if (recommendation >= 0) {
                std::cout << "Recommended move: column " << recommendation << " (based on search depth " << SEARCH_DEPTH << ")\n";
            } else {
                std::cout << "No recommended move available (game may be drawn or no legal moves).\n";
            }

            // human move
            int col = -1;
            std::cout << "Player " << game.getCurrentPlayer() << "'s turn. Enter column (0-" << (game.getCols() - 1) << "): ";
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