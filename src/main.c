#include "raylib.h"
#include "raymath.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

#define BOARD_SIZE 8
#define TILE_SIZE 42
#define TILE_SPACE 2
#define TILE_OFFSET (TILE_SIZE + TILE_SPACE)
#define TILE_TYPES 5
#define SCORE_TARGET_FONT_SIZE 32
#define FALL_SPEED 400
#define MAX_SCORE_POP_UPS 10

#define VIRTUAL_WIDTH 800
#define VIRTUAL_HEIGHT 450

typedef enum {
  STATE_FALLING,
  STATE_PLAY,
  STATE_MATCH_SHOW,
  STATE_SWAP_TILES,
} GameState;

typedef struct {
  Vector2 tile1;
  Vector2 tile2;
  Vector2 tile1_offset;
  Vector2 tile2_offset;
} TileSwap;

typedef struct {
  Vector2 location;
  int amount;
  float alpha;
} ScorePopUp;

const char tile_array[TILE_TYPES] = {'#', '$', '@', '&', '%'};

Texture2D background;
Font game_font;
Music background_music;
Sound match_sound;

char board[BOARD_SIZE][BOARD_SIZE];
bool matches[BOARD_SIZE][BOARD_SIZE];
float fall_offset[BOARD_SIZE][BOARD_SIZE];
ScorePopUp score_pop_ups[MAX_SCORE_POP_UPS];

Vector2 grid_origin;
int score = 0;
float score_size = SCORE_TARGET_FONT_SIZE;
Vector2 selected_tile = {-1, -1};
bool has_matches;
bool some_falling;
float fall_velocity;
float match_timer = 0.5f;
TileSwap tile_swap_offset;
float delta_time = 0.1f;
float offset_x;
float offset_y;

GameState game_state = STATE_MATCH_SHOW;

char random_tile() { return tile_array[rand() % TILE_TYPES]; }

void add_score_pop_up(int x, int y, int amount) {
  for (int i = 0; i < MAX_SCORE_POP_UPS; i++) {
    if (score_pop_ups[i].alpha <= 0) {
      score_pop_ups[i].location = (Vector2){
          grid_origin.x + x * TILE_OFFSET + TILE_SIZE / 2.0f,
          grid_origin.y + y * TILE_OFFSET + TILE_SIZE / 2.0f,
      };
      score_pop_ups[i].amount = amount;
      score_pop_ups[i].alpha = 1.0f;

      break;
    }
  }
}

void find_matches() {
  has_matches = false;
  int count = 0;
  Vector2 score_pop_up_loc = {-1, -1};

  for (int y = 0; y < BOARD_SIZE; y++) {
    int start = 0;

    for (int end = 1; end <= BOARD_SIZE; end++) {
      if (end == BOARD_SIZE || board[y][end] != board[y][start]) {

        int length = end - start;
        bool match = length >= 3;

        for (int x = start; x < end; x++) {
          matches[y][x] = match;
        }

        if (match) {
          has_matches = true;
          count += length;
          score_pop_up_loc.x = end - 2;
          score_pop_up_loc.y = y;
        }

        start = end;
      }
    }
  }

  for (int x = 0; x < BOARD_SIZE; x++) {
    int start = 0;

    for (int end = 1; end <= BOARD_SIZE; end++) {
      if (end == BOARD_SIZE || board[end][x] != board[start][x]) {

        int length = end - start;
        bool match = length >= 3;

        for (int y = start; y < end; y++) {
          matches[y][x] = matches[y][x] || match;
        }

        if (match) {
          has_matches = true;
          count += length;
          score_pop_up_loc.x = x;
          score_pop_up_loc.y = end - 2;
        }

        start = end;
      }
    }
  }

  if (has_matches) {
    int added_score = floorf(powf(1.5, count));
    score += added_score;
    score_size += 7;
    PlaySound(match_sound);
    add_score_pop_up(score_pop_up_loc.x, score_pop_up_loc.y, added_score);
  }
}

void init_board() {
  for (int y = 0; y < BOARD_SIZE; y++) {
    for (int x = 0; x < BOARD_SIZE; x++) {
      board[y][x] = random_tile();
    }
  }

  int grid_size = TILE_OFFSET * BOARD_SIZE;

  grid_origin = (Vector2){(VIRTUAL_WIDTH - grid_size) / 2.0,
                          (VIRTUAL_HEIGHT - grid_size) / 2.0};

  find_matches();
}

void draw_tiles() {
  for (int y = 0; y < BOARD_SIZE; y++) {
    for (int x = 0; x < BOARD_SIZE; x++) {
      Vector2 position = {x * TILE_SIZE + grid_origin.x + x * TILE_SPACE,
                          y * TILE_SIZE + grid_origin.y + y * TILE_SPACE -
                              fall_offset[y][x]};

      if (y == tile_swap_offset.tile1.y && x == tile_swap_offset.tile1.x) {
        position.x += tile_swap_offset.tile1_offset.x;
        position.y += tile_swap_offset.tile1_offset.y;
      }

      if (y == tile_swap_offset.tile2.y && x == tile_swap_offset.tile2.x) {
        position.x += tile_swap_offset.tile2_offset.x;
        position.y += tile_swap_offset.tile2_offset.y;
      }

      bool is_clicked = Vector2Equals(selected_tile, (Vector2){x, y});

      Rectangle rect = {position.x, position.y, TILE_SIZE, TILE_SIZE};

      DrawRectangleRec(rect, (Color){0, 20, 20, 150});
      DrawRectangleLinesEx(rect, 1, is_clicked ? YELLOW : DARKGRAY);

      const int text_offset = 12;
      DrawTextEx(game_font, TextFormat("%c", board[y][x]),
                 (Vector2){position.x + text_offset, position.y + text_offset},
                 20, 1, matches[y][x] ? GREEN : WHITE);
    }
  }
}

void draw_score_pop_ups() {
  for (int i = 0; i < MAX_SCORE_POP_UPS; i++) {
    if (score_pop_ups[i].alpha > 0) {
      DrawText(TextFormat("%d", score_pop_ups[i].amount),
               score_pop_ups[i].location.x, score_pop_ups[i].location.y, 20,
               Fade(YELLOW, score_pop_ups[i].alpha));
    }
  }
}

void draw() {
  DrawTexturePro(background,
                 (Rectangle){0, 0, background.width, background.height},
                 (Rectangle){0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT},
                 (Vector2){0, 0}, 0, (Color){255, 255, 255, 150});

  draw_tiles();
  draw_score_pop_ups();

  DrawTextEx(game_font, TextFormat("Score: %i", score), (Vector2){20, 20},
             score_size, 1.0f, YELLOW);
}

void resolve_matches() {
  for (int x = 0; x < BOARD_SIZE; x++) {

    int write_y = BOARD_SIZE - 1;

    for (int y = write_y; y >= 0; y--) {
      if (!matches[y][x]) {
        if (write_y != y) {
          board[write_y][x] = board[y][x];
          fall_offset[write_y][x] = (write_y - y) * TILE_OFFSET;
        }
        write_y--;
      } else {
        matches[y][x] = false;
      }
    }

    int max_fall = write_y + 4;
    while (write_y >= 0) {
      board[write_y][x] = random_tile();

      fall_offset[write_y][x] = max_fall * TILE_OFFSET;

      write_y--;
    }
  }

  has_matches = false;
  game_state = STATE_FALLING;
  match_timer = 0.1f;
}

Vector2 get_mouse_position() {
  Vector2 mouse = GetMousePosition();
  mouse.x =
      (mouse.x - offset_x) / (GetScreenWidth() - offset_x * 2) * VIRTUAL_WIDTH;

  mouse.y = (mouse.y - offset_y) / (GetScreenHeight() - offset_y * 2) *
            VIRTUAL_HEIGHT;

  return mouse;
}

void click() {
  Vector2 mouse = get_mouse_position();

  int x1 = (int)floor((mouse.x - grid_origin.x) / (float)TILE_OFFSET);
  int y1 = (int)floor((mouse.y - grid_origin.y) / (float)TILE_OFFSET);

  if (x1 < 0 || x1 >= BOARD_SIZE || y1 < 0 || y1 >= BOARD_SIZE) {
    selected_tile = (Vector2){-1, -1};
    return;
  }

  if (selected_tile.x == -1) {
    selected_tile = (Vector2){x1, y1};
    return;
  }

  int x2 = selected_tile.x;
  int y2 = selected_tile.y;

  if (!(abs(x1 - x2) == 1 && y1 - y2 == 0) &&
      !(abs(y1 - y2) == 1 && x1 - x2 == 0)) {
    selected_tile = (Vector2){-1, -1};
    return;
  }

  char tmp = board[y1][x1];
  board[y1][x1] = board[y2][x2];
  board[y2][x2] = tmp;

  find_matches();
  if (!has_matches) {
    board[y2][x2] = board[y1][x1];
    board[y1][x1] = tmp;
    tile_swap_offset = (TileSwap){(Vector2){x1, y1}, (Vector2){x2, y2},
                                  (Vector2){(x2 - x1) * 10, (y2 - y1) * 10},
                                  (Vector2){(x1 - x2) * 10, (y1 - y2) * 10}};
  } else {
    tile_swap_offset =
        (TileSwap){(Vector2){x1, y1}, (Vector2){x2, y2},
                   (Vector2){(x2 - x1) * TILE_OFFSET, (y2 - y1) * TILE_OFFSET},
                   (Vector2){(x1 - x2) * TILE_OFFSET, (y1 - y2) * TILE_OFFSET}};
  }

  selected_tile = (Vector2){-1, -1};
  game_state = STATE_SWAP_TILES;
}

void animate_falling() {
  bool still_falling = false;

  for (int y = 0; y < BOARD_SIZE; y++) {
    for (int x = 0; x < BOARD_SIZE; x++) {
      if (fall_offset[y][x] > 0) {
        fall_offset[y][x] -= fall_velocity * delta_time;

        if (fall_offset[y][x] < 0) {
          fall_offset[y][x] = 0;
        } else {
          still_falling = true;
        }
      }
    }
  }

  if (still_falling) {
    fall_velocity += FALL_SPEED * delta_time;
  } else {
    fall_velocity = 0;
    find_matches();

    game_state = has_matches ? STATE_MATCH_SHOW : STATE_PLAY;
  }
}

void animate_swap() {
  tile_swap_offset.tile1_offset.x +=
      (0 - tile_swap_offset.tile1_offset.x) * delta_time * 15;
  tile_swap_offset.tile1_offset.y +=
      (0 - tile_swap_offset.tile1_offset.y) * delta_time * 15;

  tile_swap_offset.tile2_offset.x +=
      (0 - tile_swap_offset.tile2_offset.x) * delta_time * 15;
  tile_swap_offset.tile2_offset.y +=
      (0 - tile_swap_offset.tile2_offset.y) * delta_time * 15;

  if (fabsf(0 - tile_swap_offset.tile1_offset.x) < 0.1f &&
      fabsf(0 - tile_swap_offset.tile1_offset.y) < 0.1f &&
      fabsf(0 - tile_swap_offset.tile2_offset.x) < 0.1f &&
      fabsf(0 - tile_swap_offset.tile2_offset.y) < 0.1f) {
    tile_swap_offset.tile1_offset.x = 0;
    tile_swap_offset.tile1_offset.x = 0;
    tile_swap_offset.tile2_offset.x = 0;
    tile_swap_offset.tile2_offset.x = 0;

    game_state = has_matches ? STATE_MATCH_SHOW : STATE_PLAY;
  }
}

void animate_score_pop_ups() {
  for (int i = 0; i < MAX_SCORE_POP_UPS; i++) {
    if (score_pop_ups[i].alpha > 0) {
      score_pop_ups[i].alpha -= delta_time;
      score_pop_ups[i].location.y -= delta_time * 75;
    }
  }
}

void step() {
  score_size += (SCORE_TARGET_FONT_SIZE - score_size) * delta_time * 10;
  animate_score_pop_ups();

  if (game_state == STATE_PLAY) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
      click();
  }

  if (game_state == STATE_FALLING) {
    animate_falling();
  }

  if (game_state == STATE_SWAP_TILES) {
    animate_swap();
  }

  if (game_state == STATE_MATCH_SHOW) {
    match_timer -= delta_time;

    if (match_timer < 0) {
      if (has_matches) {
        resolve_matches();
      }
    }
  }
}

void load_assets() {
  background = LoadTexture("../assets/background.png");
  game_font =
      LoadFontEx("../assets/04bo3.ttf", SCORE_TARGET_FONT_SIZE, NULL, 0);

  background_music = LoadMusicStream("../assets/bgm.mp3");
  match_sound = LoadSound("../assets/match.mp3");
}

void release_assets() {
  UnloadTexture(background);
  UnloadFont(game_font);
  StopMusicStream(background_music);
  UnloadMusicStream(background_music);
  UnloadSound(match_sound);
}

int main(void) {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);

  InitWindow(VIRTUAL_WIDTH, VIRTUAL_HEIGHT, "RAYLIB 2D ASKII MATCH ");
  InitAudioDevice();

  load_assets();

  RenderTexture2D target = LoadRenderTexture(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);

  srand(time(NULL));
  init_board();

  SetTargetFPS(120);

  PlayMusicStream(background_music);

  while (!WindowShouldClose()) {
    UpdateMusicStream(background_music);

    delta_time = GetFrameTime();
    step();

    BeginTextureMode(target);
    ClearBackground(BLACK);
    draw();

    EndTextureMode();

    float scale_x = (float)GetScreenWidth() / VIRTUAL_WIDTH;
    float scale_y = (float)GetScreenHeight() / VIRTUAL_HEIGHT;
    float scale =
        (scale_x < scale_y) ? scale_x : scale_y; // preserve aspect ratio

    int scaled_width = VIRTUAL_WIDTH * scale;
    int scaled_height = VIRTUAL_HEIGHT * scale;

    offset_x = (GetScreenWidth() - scaled_width) / 2.0;
    offset_y = (GetScreenHeight() - scaled_height) / 2.0;

    BeginDrawing();
    ClearBackground(BLACK);

    // Draw the scaled texture
    DrawTexturePro(
        target.texture,
        (Rectangle){0, 0, VIRTUAL_WIDTH, -VIRTUAL_HEIGHT}, // flip vertically
        (Rectangle){offset_x, offset_y, scaled_width, scaled_height},
        (Vector2){0, 0}, 0.0f, WHITE);

    EndDrawing();
  }

  release_assets();

  CloseAudioDevice();
  CloseWindow();

  return 0;
}
