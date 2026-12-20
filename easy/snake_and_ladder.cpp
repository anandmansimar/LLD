#include <iostream>
#include <vector>
#include <memory>
#include <string>

enum class PlayerColorEnum : uint8_t {
    Red,
    Green,
    Blue,
    Yellow
};

std::string player_color_enum_to_string(const PlayerColorEnum color) {
    switch (color) {
        case PlayerColorEnum::Red:
            return "Red";
        case PlayerColorEnum::Green:
            return "Green";
        case PlayerColorEnum::Blue:
            return "Blue";
        case PlayerColorEnum::Yellow:
            return "Yellow";
    }
}

class Player {
private:
    PlayerColorEnum color;
    std::string name;
    size_t position;

public:
    Player(const PlayerColorEnum _color, const std::string _name)
        : color(_color)
        , name(_name)
        , position(0)
    {}

    PlayerColorEnum get_color() const {
        return color;
    }

    std::string get_name() const {
        return name;
    };

    size_t get_position() const {
        return position;
    }

    void set_position(const int new_position) {
        this->position = new_position;
    }
};

class Cell {
protected:
    size_t destination;

public:
    Cell(const size_t _dst) : destination(_dst) {}

    virtual size_t get_destination(const size_t position) = 0;

    virtual ~Cell() = default;
};

class NormalCell : public Cell {
public:
    NormalCell() : Cell(0) {}

    size_t get_destination(const size_t position) override {
        return position;
    }
};

class Snake : public Cell {
public:
    Snake(const size_t _dst) : Cell(_dst) {}

    size_t get_destination(const size_t position) override {
        return this->destination;
    }
};

class Ladder : public Cell {
public:
    Ladder(const size_t _dst) : Cell(_dst) {}

    size_t get_destination(const size_t position) override {
        return this->destination;
    }
};

class Board {
private:
    std::vector<std::unique_ptr<Cell>> board;

    bool move_valid(const int position) const {
        return (position < board.size());
    }

public:
    Board(std::vector<std::unique_ptr<Cell>>&& _board) : board(std::move(_board)) {}

    bool reach_end(const size_t pos) const {
        return (pos == board.size() - 1);
    }

    size_t get_next_position(const Player& player, const size_t dice) {
        size_t next_position = player.get_position() + dice;
        if (!move_valid(next_position)) {
            return player.get_position();
        }

        return board[next_position]->get_destination(next_position);
    }
};

class Dice {
private:
    size_t num_of_faces;

public:
    Dice(const int _num_of_faces) : num_of_faces(_num_of_faces) {}

    size_t roll_dice() const {
        return (rand() % num_of_faces) + 1;
    }
};

class Game {
private:
    Dice dice;
    Board board;
    std::vector<Player> players;

public:
    Game(Dice dice, Board board, std::vector<Player> players)
        : dice(std::move(dice))
        , board (std::move(board))
        , players(std::move(players))
    {}

    void play() {
        size_t player_index = 0;
        while (true) {
            Player& curr_player = players[player_index];

            size_t dice_roll = dice.roll_dice();
            size_t next_position = board.get_next_position(curr_player, dice_roll);

            curr_player.set_position(next_position);
            if (board.reach_end(curr_player.get_position())) {
                std::cout << "Player: " << player_color_enum_to_string(curr_player.get_color()) << " has WON the game\n";
                return;
            }

            player_index = (player_index + 1) % players.size();
        }
    }
};

int main()
{
    Dice dice(2);

    std::vector<std::unique_ptr<Cell>> cells;
    cells.emplace_back(std::make_unique<NormalCell>()); // 0
    cells.emplace_back(std::make_unique<Ladder>(3));    // 1
    cells.emplace_back(std::make_unique<NormalCell>()); // 2
    cells.emplace_back(std::make_unique<NormalCell>()); // 3
    cells.emplace_back(std::make_unique<Snake>(2));     // 4
    cells.emplace_back(std::make_unique<NormalCell>()); // 5
    Board board(std::move(cells));

    std::vector<Player> players = {
        Player(PlayerColorEnum::Red, "Red Man"),
        Player(PlayerColorEnum::Green, "Green Man")
    };
    
    Game game(dice, std::move(board), std::move(players));
    game.play();

    return 0;
}
