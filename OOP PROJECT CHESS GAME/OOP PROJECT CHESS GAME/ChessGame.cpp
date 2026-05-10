#include <raylib.h>
#include <iostream>
#include <string>
#include <cmath>

using namespace std;

// logic definitions
enum PieceType
{
    EMPTY,
    WHITE_KING, WHITE_QUEEN, WHITE_ROOK, WHITE_BISHOP, WHITE_KNIGHT, WHITE_PAWN,
    BLACK_KING, BLACK_QUEEN, BLACK_ROOK, BLACK_BISHOP, BLACK_KNIGHT, BLACK_PAWN
};

enum TeamColor { WHTE, BLCK };

// piece base class
class Piece
{
protected:
    TeamColor team;
    PieceType piece_kind;

public:
    // piece constructor
    Piece(TeamColor team_color, PieceType type) : team(team_color), piece_kind(type)
    {
    }

    // piece destructor
    virtual ~Piece()
    {
    }

    TeamColor GetTeam() const { return team; }
    PieceType GetKind() const { return piece_kind; }

    // check if move is valid
    virtual bool IsValidMove(int start_row, int start_col, int target_row, int target_col, Piece* board[8][8]) = 0;

    // check if piece threatens square
    virtual bool IsAttacking(int start_row, int start_col, int target_row, int target_col, Piece* board[8][8])
    {
        return IsValidMove(start_row, start_col, target_row, target_col, board);
    }
};

// rook class
class Rook : virtual public Piece
{
public:
    Rook(TeamColor team_color, PieceType type) : Piece(team_color, type) {}

    bool IsValidMove(int start_row, int start_col, int target_row, int target_col, Piece* board[8][8]) override
    {
        if (start_row != target_row && start_col != target_col)
        {
            return false;
        }

        int row_direction = (target_row == start_row) ? 0 : (target_row > start_row ? 1 : -1);
        int col_direction = (target_col == start_col) ? 0 : (target_col > start_col ? 1 : -1);

        for (int r = start_row + row_direction, c = start_col + col_direction; r != target_row || c != target_col; r += row_direction, c += col_direction)
        {
            if (board[r][c] != nullptr)
            {
                return false;
            }
        }
        return true;
    }
};

// bishop class
class Bishop : virtual public Piece
{
public:
    Bishop(TeamColor team_color, PieceType type) : Piece(team_color, type) {}

    bool IsValidMove(int start_row, int start_col, int target_row, int target_col, Piece* board[8][8]) override
    {
        if (abs(start_row - target_row) != abs(start_col - target_col))
        {
            return false;
        }

        int row_direction = (target_row > start_row) ? 1 : -1;
        int col_direction = (target_col > start_col) ? 1 : -1;

        for (int r = start_row + row_direction, c = start_col + col_direction; r != target_row; r += row_direction, c += col_direction)
        {
            if (board[r][c] != nullptr)
            {
                return false;
            }
        }
        return true;
    }
};

// queen class
class Queen : public Bishop, public Rook
{
public:
    Queen(TeamColor team_color, PieceType type) : Piece(team_color, type), Bishop(team_color, type), Rook(team_color, type)
    {
    }

    bool IsValidMove(int start_row, int start_col, int target_row, int target_col, Piece* board[8][8]) override
    {
        return Rook::IsValidMove(start_row, start_col, target_row, target_col, board) ||
            Bishop::IsValidMove(start_row, start_col, target_row, target_col, board);
    }
};

// pawn class
class Pawn : public Piece
{
public:
    Pawn(TeamColor team_color, PieceType type) : Piece(team_color, type) {}

    bool IsValidMove(int start_row, int start_col, int target_row, int target_col, Piece* board[8][8]) override
    {
        int forward_direction = (team == WHTE) ? -1 : 1;
        int initial_rank = (team == WHTE) ? 6 : 1;

        if (start_col == target_col && target_row == start_row + forward_direction && board[target_row][target_col] == nullptr)
        {
            return true;
        }
        if (start_row == initial_rank && start_col == target_col && target_row == start_row + 2 * forward_direction &&
            board[start_row + forward_direction][start_col] == nullptr && board[target_row][target_col] == nullptr)
        {
            return true;
        }
        if (abs(start_col - target_col) == 1 && target_row == start_row + forward_direction && board[target_row][target_col] != nullptr)
        {
            return true;
        }
        return false;
    }

    bool IsAttacking(int start_row, int start_col, int target_row, int target_col, Piece* board[8][8]) override
    {
        int forward_direction = (team == WHTE) ? -1 : 1;
        return abs(start_col - target_col) == 1 && target_row == start_row + forward_direction;
    }
};

// king class
class King : public Piece
{
public:
    King(TeamColor team_color, PieceType type) : Piece(team_color, type) {}

    bool IsValidMove(int start_row, int start_col, int target_row, int target_col, Piece* board[8][8]) override
    {
        int row_difference = abs(start_row - target_row);
        int col_difference = abs(start_col - target_col);

        if (row_difference <= 1 && col_difference <= 1)
        {
            return true;
        }

        if (row_difference == 0 && col_difference == 2)
        {
            int step = (target_col > start_col) ? 1 : -1;
            int rook_column = (step == 1) ? 7 : 0;
            for (int c = start_col + step; c != rook_column; c += step)
            {
                if (board[start_row][c] != nullptr)
                {
                    return false;
                }
            }
            return true;
        }
        return false;
    }
};

// knight class
class Knight : public Piece
{
public:
    Knight(TeamColor team_color, PieceType type) : Piece(team_color, type) {}

    bool IsValidMove(int start_row, int start_col, int target_row, int target_col, Piece* board[8][8]) override
    {
        int row_difference = abs(start_row - target_row);
        int col_difference = abs(start_col - target_col);
        return (row_difference == 2 && col_difference == 1) || (row_difference == 1 && col_difference == 2);
    }
};

// engine class
class BackEnd
{
public:
    Piece* board_matrix[8][8];

    // Board constructor
    BackEnd()
    {
        for (int r = 0; r < 8; r++)
        {
            for (int c = 0; c < 8; c++)
            {
                board_matrix[r][c] = nullptr;
            }
        }

        // setup black pieces
        board_matrix[0][0] = new Rook(BLCK, BLACK_ROOK);   board_matrix[0][7] = new Rook(BLCK, BLACK_ROOK);
        board_matrix[0][1] = new Knight(BLCK, BLACK_KNIGHT); board_matrix[0][6] = new Knight(BLCK, BLACK_KNIGHT);
        board_matrix[0][2] = new Bishop(BLCK, BLACK_BISHOP); board_matrix[0][5] = new Bishop(BLCK, BLACK_BISHOP);
        board_matrix[0][3] = new Queen(BLCK, BLACK_QUEEN);   board_matrix[0][4] = new King(BLCK, BLACK_KING);
        for (int i = 0; i < 8; i++) board_matrix[1][i] = new Pawn(BLCK, BLACK_PAWN);

        // setup white pieces
        board_matrix[7][0] = new Rook(WHTE, WHITE_ROOK);   board_matrix[7][7] = new Rook(WHTE, WHITE_ROOK);
        board_matrix[7][1] = new Knight(WHTE, WHITE_KNIGHT); board_matrix[7][6] = new Knight(WHTE, WHITE_KNIGHT);
        board_matrix[7][2] = new Bishop(WHTE, WHITE_BISHOP); board_matrix[7][5] = new Bishop(WHTE, WHITE_BISHOP);
        board_matrix[7][3] = new Queen(WHTE, WHITE_QUEEN);   board_matrix[7][4] = new King(WHTE, WHITE_KING);
        for (int i = 0; i < 8; i++) board_matrix[6][i] = new Pawn(WHTE, WHITE_PAWN);
    }

    // Board destructor
    ~BackEnd()
    {
        for (int r = 0; r < 8; r++)
        {
            for (int c = 0; c < 8; c++)
            {
                if (board_matrix[r][c]) delete board_matrix[r][c];
            }
        }
    }

    // check if king is in check
    bool IsCheck(TeamColor turn)
    {
        int king_row, king_col;
        PieceType king_type = (turn == WHTE) ? WHITE_KING : BLACK_KING;
        for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++) if (board_matrix[r][c] && board_matrix[r][c]->GetKind() == king_type) { king_row = r; king_col = c; }
        TeamColor enemy_team = (turn == WHTE) ? BLCK : WHTE;
        for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++)
            if (board_matrix[r][c] && board_matrix[r][c]->GetTeam() == enemy_team && board_matrix[r][c]->IsAttacking(r, c, king_row, king_col, board_matrix)) return true;
        return false;
    }

    // check for checkmate
    bool IsCheckmate(TeamColor turn)
    {
        if (!IsCheck(turn)) return false;
        for (int r = 0; r < 8; r++) for (int c = 0; c < 8; c++)
        {
            if (board_matrix[r][c] && board_matrix[r][c]->GetTeam() == turn)
                for (int target_row = 0; target_row < 8; target_row++) for (int target_col = 0; target_col < 8; target_col++)
                {
                    if (board_matrix[target_row][target_col] && board_matrix[target_row][target_col]->GetTeam() == turn) continue;
                    if (board_matrix[r][c]->IsValidMove(r, c, target_row, target_col, board_matrix))
                    {
                        Piece* captured_piece = board_matrix[target_row][target_col];
                        board_matrix[target_row][target_col] = board_matrix[r][c]; board_matrix[r][c] = nullptr;
                        bool still_checked = IsCheck(turn);
                        board_matrix[r][c] = board_matrix[target_row][target_col]; board_matrix[target_row][target_col] = captured_piece;
                        if (!still_checked) return false;
                    }
                }
        }
        return true;
    }

    // execute move
    bool AttemptMove(int start_row, int start_col, int target_row, int target_col, TeamColor turn, string& error_message, char promotion_choice = 'q')
    {
        Piece* moving_piece = board_matrix[start_row][start_col];
        if (!moving_piece || moving_piece->GetTeam() != turn) { error_message = "Not your piece!"; return false; }
        if (!moving_piece->IsValidMove(start_row, start_col, target_row, target_col, board_matrix)) { error_message = "Illegal move!"; return false; }

        Piece* captured_piece = board_matrix[target_row][target_col];
        board_matrix[target_row][target_col] = board_matrix[start_row][start_col];
        board_matrix[start_row][start_col] = nullptr;

        if (IsCheck(turn))
        {
            board_matrix[start_row][start_col] = board_matrix[target_row][target_col];
            board_matrix[target_row][target_col] = captured_piece;
            error_message = "In Check!";
            return false;
        }

        // pawn promotion
        Piece* temp_piece = board_matrix[target_row][target_col];
        if ((temp_piece->GetKind() == WHITE_PAWN && target_row == 0) || (temp_piece->GetKind() == BLACK_PAWN && target_row == 7))
        {
            delete board_matrix[target_row][target_col];
            if (promotion_choice == 'r') board_matrix[target_row][target_col] = new Rook(turn, (turn == WHTE ? WHITE_ROOK : BLACK_ROOK));
            else if (promotion_choice == 'b') board_matrix[target_row][target_col] = new Bishop(turn, (turn == WHTE ? WHITE_BISHOP : BLACK_BISHOP));
            else if (promotion_choice == 'n') board_matrix[target_row][target_col] = new Knight(turn, (turn == WHTE ? WHITE_KNIGHT : BLACK_KNIGHT));
            else board_matrix[target_row][target_col] = new Queen(turn, (turn == WHTE ? WHITE_QUEEN : BLACK_QUEEN));
        }

        if (captured_piece) delete captured_piece;
        return true;
    }
};

// main loop
int main()
{
    InitWindow(1000, 650, "Chess BY 3 IDIOTS");
    SetTargetFPS(60);

    BackEnd chess_game;
    Texture2D piece_textures[13] = { 0 };

    // colors
    Color color_dark_background = { 49, 46, 43, 255 };
    Color color_light_square = { 235, 236, 208, 255 };
    Color color_dark_square = { 119, 149, 86, 255 };

    // resource loading
    Image temp_img;

    temp_img = LoadImage("assets/wK.png"); piece_textures[WHITE_KING] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/wQ.png"); piece_textures[WHITE_QUEEN] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/wR.png"); piece_textures[WHITE_ROOK] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/wB.png"); piece_textures[WHITE_BISHOP] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/wN.png"); piece_textures[WHITE_KNIGHT] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/wP.png"); piece_textures[WHITE_PAWN] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);

    temp_img = LoadImage("assets/bK.png"); piece_textures[BLACK_KING] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/bQ.png"); piece_textures[BLACK_QUEEN] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/bR.png"); piece_textures[BLACK_ROOK] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/bB.png"); piece_textures[BLACK_BISHOP] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/bN.png"); piece_textures[BLACK_KNIGHT] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);
    temp_img = LoadImage("assets/bP.png"); piece_textures[BLACK_PAWN] = LoadTextureFromImage(temp_img); UnloadImage(temp_img);

    bool is_white_turn = true;
    string input_buffer = "", turn_label = "White's turn", error_message = "";

    // window loop
    while (!WindowShouldClose())
    {
        // handle text input up to 5 characters
        int char_code = GetCharPressed();
        while (char_code > 0)
        {
            if (input_buffer.length() < 5) input_buffer += (char)char_code;
            char_code = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && !input_buffer.empty()) input_buffer.pop_back();

        // process move on enter
        if (IsKeyPressed(KEY_ENTER) && (input_buffer.length() == 4 || input_buffer.length() == 5))
        {
            int start_column = input_buffer[0] - 'a';
            int start_row = 8 - (input_buffer[1] - '0');
            int end_column = input_buffer[2] - 'a';
            int end_row = 8 - (input_buffer[3] - '0');

            // get promotion choice if 5th char exists
            char promo = (input_buffer.length() == 5) ? input_buffer[4] : 'q';

            if (chess_game.AttemptMove(start_row, start_column, end_row, end_column, is_white_turn ? WHTE : BLCK, error_message, promo))
            {
                is_white_turn = !is_white_turn;
                error_message = "";
                turn_label = is_white_turn ? "White's turn" : "Black's turn";
            }
            input_buffer = "";
        }

        // check for win
        if (chess_game.IsCheckmate(is_white_turn ? WHTE : BLCK)) turn_label = "CHECKMATE!";

        // drawing section
        BeginDrawing();
        ClearBackground(color_dark_background);

        int cell_size = 70;
        int board_start_x = 50;
        int board_start_y = 40;

        // draw board tiles and pieces
        for (int r = 0; r < 8; r++)
        {
            for (int c = 0; c < 8; c++)
            {
                // draw squares
                Color tile_color = ((r + c) % 2 == 0) ? color_light_square : color_dark_square;
                DrawRectangle(board_start_x + c * cell_size, board_start_y + r * cell_size, cell_size, cell_size, tile_color);

                // draw pieces
                Piece* current_piece = chess_game.board_matrix[r][c];
                if (current_piece)
                {
                    int piece_index = (int)current_piece->GetKind();
                    DrawTextureEx(piece_textures[piece_index], { (float)board_start_x + c * cell_size, (float)board_start_y + r * cell_size }, 0, (float)cell_size / piece_textures[piece_index].width, WHITE);
                }
            }
        }

        // draw rank numbers
        for (int i = 0; i < 8; i++)
        {
            DrawText(to_string(8 - i).c_str(), board_start_x - 25, board_start_y + i * cell_size + 25, 20, LIGHTGRAY);
        }

        // draw file letters
        const char* file_letters[] = { "a", "b", "c", "d", "e", "f", "g", "h" };
        for (int i = 0; i < 8; i++)
        {
            DrawText(file_letters[i], board_start_x + i * cell_size + 30, board_start_y + 8 * cell_size + 10, 20, LIGHTGRAY);
        }

        // draw info panel
        DrawText(turn_label.c_str(), 650, 50, 28, WHITE);
        DrawText("Command:", 650, 110, 20, LIGHTGRAY);

        // draw input box
        DrawRectangle(650, 140, 180, 55, BLACK);
        DrawRectangleLines(650, 140, 180, 55, GRAY);
        DrawText(input_buffer.c_str(), 670, 150, 40, GREEN);

        if (!error_message.empty()) DrawText(error_message.c_str(), 650, 210, 20, RED);

        EndDrawing();
    }

    // cleanup
    for (int i = 0; i < 13; i++) if (piece_textures[i].id > 0) UnloadTexture(piece_textures[i]);
    CloseWindow();

    return 0;
}