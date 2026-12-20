#include <iostream>
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <stdexcept>

enum class Mark : uint8_t {
    X = 'X',
    O = 'O',
    Empty = ' ',
};

class Cell {
private:
    Mark value = Mark::Empty;

public:
    Mark get_mark_value() const {
        return value;
    }

    void set_value(const Mark value) {
        this->value = value;
    }

    bool is_empty() const {
        return (this->value == Mark::Empty);
    }
};

class Player {
private:
    std::string name;
    Mark mark_value = Mark::Empty;

public:
    Player(const std::string& _name, const Mark _value)
        : name(_name)
        , mark_value(_value)
    {
        if (mark_value == Mark::Empty) {
            throw std::invalid_argument("Cannot have 'Empty' as cell mark value");
        }
    }

    const std::string& get_name() const {
        return name;
    }

    Mark get_mark_value() const {
        return mark_value;
    }
};

class Board {
private:
    int size;
    std::vector<std::vector<Cell>> grid;

public:
    Board(const int _size)
        : size(_size)
    {
        if (size <= 0) {
            throw std::invalid_argument("Board size must be positive");
        }
        grid.resize(size, std::vector<Cell>(size));
    }

    bool play_move(const int row, const int col, const Player& player)
    {
        Cell& curr_cell = grid[row][col];
        if (!curr_cell.is_empty()) {
            return false;
        }

        curr_cell.set_value(player.get_mark_value());
        return true;
    }

    Mark get_mark_value(const int row, const int col) const
    {
        return grid[row][col].get_mark_value();
    }

    int get_size() const
    {
        return this->size;
    }
};

class Game {
private:
    Board board;
    std::vector<Player> players;

    int total_moves = 0;
    int current_player = 0;
    std::optional<int> winner_idx;

    bool check_winner(const Player& player)
    {
        // check all rows
        for (int row = 0 ; row < board.get_size() ; ++row) {
            int count = 0;
            for (int col = 0 ; col < board.get_size() ; ++col) {
                count += (board.get_mark_value(row, col) == player.get_mark_value());
            }
            if (count == board.get_size()) {
                return true;
            }
        }

        // check all columns
        for (int col = 0 ; col < board.get_size() ; ++col) {
            int count = 0;
            for (int row = 0 ; row < board.get_size() ; ++row) {
                count += (board.get_mark_value(row, col) == player.get_mark_value());
            }
            if (count == board.get_size()) {
                return true;
            }
        }

        // check diagonals
        int count = 0;
        for (int index = 0 ; index < board.get_size() ; ++index) {
            count += (board.get_mark_value(index, index) == player.get_mark_value());
        }
        if (count == board.get_size()) {
            return true;
        }
        
        count = 0;
        int col = board.get_size() - 1;
        int row = 0;
        while (row < board.get_size() && col >= 0) {
            count += (board.get_mark_value(row, col) == player.get_mark_value());
            ++row; --col;
        }
        if (count == board.get_size()) {
            return true;
        }

        return false;
    }

public:
    Game(Board _board, std::vector<Player> _players)
        : board(std::move(_board))
        , players(std::move(_players))
    {
        if (players.size() != 2) {
            throw std::invalid_argument("Tic-Tac-Toe requires exactly two players");
        }
        if (players[0].get_mark_value() == players[1].get_mark_value()) {
            throw std::invalid_argument("Players must have different marks");
        }
    }

    bool play(const int row, const int col)
    {
        // game already completed
        if (is_complete()) {
            return false;
        }

        // invalid board moves
        if (row < 0 || row >= board.get_size() || col < 0 || col >= board.get_size()) [[unlikely]] {
            return false;
        }

        if (!board.play_move(row, col, players[current_player])) {
            return false;
        }

        if (check_winner(players[current_player])) {
            winner_idx = current_player;
            ++total_moves;
            return true;
        }

        ++total_moves;
        current_player = (current_player + 1) % players.size();
        return true;
    }

    bool is_draw() const
    {
        return (total_moves == board.get_size() * board.get_size());
    }

    const Player& get_winner() const
    {
        return players[winner_idx.value()];
    }

    bool is_complete() const
    {
        return winner_idx.has_value() || is_draw();
    }
};

int main()
{
    Board board(3);
    std::vector<Player> players = {Player("ABC", Mark::X), Player("XYZ", Mark::O)};

    Game game(board, players);
    while (!game.is_complete() && !game.is_draw()) {
        bool is_move_complete = false;
        while (!is_move_complete) {
            int row;
            int col;
            std::cout << "Enter -> row col" <<std::endl;
            std::cin >> row >> col;
            is_move_complete = game.play(row, col);
        }
        std::cout << "Move validated and complete\n";
    }
    if (game.is_complete()) {
        std::cout << "Winner : " << game.get_winner().get_name() << '\n';
    } else {
        std::cout << "Draw\n";
    }

    return 0;
}
