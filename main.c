#include <assert.h>
#include <float.h>
#include <math.h>
#include <raylib.h>
#include <stdbool.h>
#include <stdlib.h>

#define STB_DS_IMPLEMENTATION
#include "stb_ds.h"

#define BACKGROUND_COLOR GetColor(0x181818FF)

#define FONT_SIZE 20

#define TEXT_COLOR WHITE

#define OBSTACLE_COLOR (DARKGRAY)
#define START_NODE_COLOR (GREEN)
#define GOAL_NODE_COLOR (RED)
#define VISITED_NODE_COLOR (SKYBLUE)
#define OPEN_LIST_NODE_COLOR (GRAY)
#define CURRENT_NODE_COLOR (BLUE)
#define PATH_COLOR (ORANGE)

#define TILE_OUTLINE_COLOR (WHITE)
#define TILE_OUTLINE_THICKNESS (1)

int gcd(int a, int b) {
    while (b != 0) {
        int temp = b;
        b = a % b;
        a = temp;
    }
    return a;
}

Vector2 directions[] = {
    {0, -1},   // UP
    {1, -1},   // UP-RIGHT
    {1, 0},    // RIGHT
    {1, 1},    // DOWN-RIGHT
    {0, 1},    // DOWN
    {-1, 1},   // DOWN-LEFT
    {-1, 0},   // LEFT
    {-1, -1},  // UP-LEFT
};

#define ARR_LEN(arr) (sizeof(arr) / sizeof(*arr))

typedef struct Node {
    struct Node *parent;
    bool walkable;
    bool visited;
    int x, y;
    float f;
    float g;
    float h;
} Node;

typedef struct {
    Node *items;
    size_t width;
    size_t height;
} Grid;

#define MAT_RESIZE(mat, w, h)                                                \
    do {                                                                     \
        size_t _width = (w);                                                 \
        size_t _height = (h);                                                \
        size_t count = _width * _height;                                     \
        (mat)->items = realloc((mat)->items, count * sizeof(*(mat)->items)); \
        assert((mat)->items != NULL && "could not allocate memory");         \
        (mat)->width = _width;                                               \
        (mat)->height = _height;                                             \
    } while (0)

#define MAT_CELL(mat, x, y) (mat)->items[(y) * (mat)->width + (x)]

float calculate_h(Node target, Node goal) {
    return (float)(abs(target.x - goal.x) + abs(target.y - goal.y));
}

void initialize_grid(Grid *grid, size_t width, size_t height) {
    MAT_RESIZE(grid, width, height);

    for (size_t y = 0; y < grid->height; y++) {
        for (size_t x = 0; x < grid->width; x++) {
            MAT_CELL(grid, x, y).parent = NULL;
            MAT_CELL(grid, x, y).walkable = true;
            MAT_CELL(grid, x, y).visited = false;
            MAT_CELL(grid, x, y).x = x;
            MAT_CELL(grid, x, y).y = y;
            MAT_CELL(grid, x, y).f = FLT_MAX;
            MAT_CELL(grid, x, y).g = FLT_MAX;
            MAT_CELL(grid, x, y).h = 0;
        }
    }
}

void update_grid_h_values(Grid *grid, Node goal_node) {
    for (size_t y = 0; y < grid->height; y++) {
        for (size_t x = 0; x < grid->width; x++) {
            MAT_CELL(grid, x, y).h = calculate_h(MAT_CELL(grid, x, y), goal_node);
        }
    }
}

void generate_obstacles(Grid *grid) {
    /* for (int i = 0; i < grid->height; i++) {
        MAT_CELL(grid, (int)grid->width / 2, i).walkable = false;
    } */

    Vector2 mid = {grid->width / 2, grid->height / 2};
    Vector2 up = {mid.x, mid.y - 1};
    Vector2 down = {mid.x, mid.y + 1};

    Vector2 obstacles[] = {mid, up, down};
    int count = ARR_LEN(obstacles);

    for (int i = 0; i < count; i++) {
        MAT_CELL(grid, (int)obstacles[i].x, (int)obstacles[i].y).walkable = false;
    }
}

void draw_grid(Grid *grid, Node *start_node, Node *goal_node, Node *current_node, bool goal_found, bool path_impossible, Node **open_list, int tile_size) {
    for (size_t y = 0; y < grid->height; y++) {
        for (size_t x = 0; x < grid->width; x++) {
            Rectangle rec = {
                .x = x * tile_size,
                .y = y * tile_size,
                .width = tile_size,
                .height = tile_size,
            };

            Node *node = &MAT_CELL(grid, x, y);

            if (!node->walkable) {
                DrawRectangleRec(rec, OBSTACLE_COLOR);
            }

            for (size_t i = 0; i < (size_t)arrlen(open_list); i++) {
                if (node == open_list[i]) {
                    DrawRectangleRec(rec, OPEN_LIST_NODE_COLOR);
                    break;
                }
            }

            if (node->visited) {
                DrawRectangleRec(rec, VISITED_NODE_COLOR);
            }

            if (node == current_node) {
                DrawRectangleRec(rec, CURRENT_NODE_COLOR);
            }

            DrawRectangleLinesEx(rec, TILE_OUTLINE_THICKNESS, TILE_OUTLINE_COLOR);
        }
    }

    if (goal_found) {
        Node *cursor = goal_node;

        while (cursor != NULL) {
            Rectangle rec = {
                .x = cursor->x * tile_size,
                .y = cursor->y * tile_size,
                .width = tile_size,
                .height = tile_size,
            };

            DrawRectangleRec(rec, PATH_COLOR);

            cursor = cursor->parent;
        }
    }

    DrawRectangle(start_node->x * tile_size, start_node->y * tile_size, tile_size, tile_size, START_NODE_COLOR);

    DrawRectangle(goal_node->x * tile_size, goal_node->y * tile_size, tile_size, tile_size, GOAL_NODE_COLOR);

    if (path_impossible) {
        const char *text = "No Path Found!";
        int font_size = 70;
        size_t text_size = MeasureText("No Path Found!", font_size);
        DrawText(text, (grid->width * tile_size - text_size) / 2, (grid->height * tile_size - font_size) / 2, font_size, WHITE);
    }

    for (size_t y = 0; y < grid->height; y++) {
        for (size_t x = 0; x < grid->width; x++) {
            Node *node = &MAT_CELL(grid, x, y);
            Rectangle rec = {
                .x = x * tile_size,
                .y = y * tile_size,
                .width = tile_size,
                .height = tile_size,
            };

            if (node->f != FLT_MAX) {
                DrawText(TextFormat("%.2f", node->f), x * rec.width, y * rec.height, FONT_SIZE, TEXT_COLOR);
                DrawText(TextFormat("%.2f", node->g), x * rec.width, (y + 1) * rec.height - FONT_SIZE, FONT_SIZE, TEXT_COLOR);

                const char *text = TextFormat("%.2f", node->h);
                size_t text_width = MeasureText(text, FONT_SIZE);
                DrawText(text, (x + 1) * rec.width - text_width - 10, (y + 1) * rec.height - FONT_SIZE, FONT_SIZE, TEXT_COLOR);
            }
        }
    }
}

void heap_push(Node ***heap, Node *value) {
    arrput(*heap, value);

    ptrdiff_t current_index = arrlen(*heap) - 1;

    if (current_index == 0) return;

    ptrdiff_t parent_index = (current_index - 1) / 2;

    while (current_index > 0 && (*heap)[current_index]->f < (*heap)[parent_index]->f) {
        Node *temp = (*heap)[current_index];
        (*heap)[current_index] = (*heap)[parent_index];
        (*heap)[parent_index] = temp;

        current_index = parent_index;
        parent_index = (current_index - 1) / 2;
    }
}

Node *heap_pop(Node ***heap) {
    ptrdiff_t last_index = arrlen(*heap) - 1;

    if (last_index < 0) return NULL;

    Node *temp = (*heap)[0];
    (*heap)[0] = (*heap)[last_index];
    (*heap)[last_index] = temp;

    Node *min_node = arrpop(*heap);

    if (--last_index <= 0) return min_node;

    ptrdiff_t current_index = 0;

    while (true) {
        ptrdiff_t left_child = 2 * current_index + 1;
        ptrdiff_t right_child = 2 * current_index + 2;

        if (left_child > last_index) break;

        ptrdiff_t min_child = left_child;

        if (right_child <= last_index && (*heap)[left_child]->f > (*heap)[right_child]->f) {
            min_child = right_child;
        }

        if ((*heap)[current_index]->f > (*heap)[min_child]->f) {
            temp = (*heap)[current_index];
            (*heap)[current_index] = (*heap)[min_child];
            (*heap)[min_child] = temp;

            current_index = min_child;
        } else {
            break;
        }
    }

    return min_node;
}

void get_neighbors(Grid *grid, Node *target, Node ***neighbors) {
    arrsetlen(*neighbors, 0);

    for (size_t i = 0; i < ARR_LEN(directions); i++) {
        Vector2 dir = directions[i];
        int nx = target->x + (int)dir.x;
        int ny = target->y + (int)dir.y;

        if (!(0 <= nx && nx < (int)grid->width && 0 <= ny && ny < (int)grid->height)) continue;

        Node *candidate = &MAT_CELL(grid, nx, ny);

        if (!(candidate->walkable && !candidate->visited)) continue;

        // corner cutting check
        if (dir.x != 0 && dir.y != 0) {
            Node *side1 = &MAT_CELL(grid, target->x, ny);
            Node *side2 = &MAT_CELL(grid, nx, target->y);

            if (!side1->walkable || !side2->walkable) continue;
        }

        arrput(*neighbors, candidate);
    }
}

int main(void) {
    Grid grid = {0};

    int window_width = 1100;
    int window_height = 900;

    int tile_size = gcd(window_width, window_height);

    size_t grid_width = window_width / tile_size;
    size_t grid_height = window_height / tile_size;

    initialize_grid(&grid, grid_width, grid_height);
    generate_obstacles(&grid);

    Node *start_node = &MAT_CELL(&grid, grid.width / 4, grid.height / 2);
    Node *goal_node = &MAT_CELL(&grid, 3 * grid.width / 4, grid.height / 2);

    update_grid_h_values(&grid, *goal_node);

    Node **open_list = NULL;
    Node **neighbors = NULL;
    heap_push(&open_list, start_node);

    bool goal_found = false;

    bool path_impossible = false;

    start_node->f = start_node->h;
    start_node->g = 0;
    Node *current_node = NULL;

    InitWindow(window_width, window_height, "A* Search Algorithm");
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) {
            if (!goal_found && !path_impossible) {
                current_node = heap_pop(&open_list);

                if (current_node == NULL) {
                    path_impossible = true;
                    continue;
                }

                if (current_node->visited) continue;

                get_neighbors(&grid, current_node, &neighbors);

                for (size_t i = 0; i < (size_t)arrlen(neighbors); i++) {
                    float distance = (current_node->x != neighbors[i]->x && current_node->y != neighbors[i]->y) ? 1.41f : 1.0f;

                    float tentative_g = current_node->g + distance;
                    float tentative_f = tentative_g + neighbors[i]->h;

                    if (tentative_f >= neighbors[i]->f) continue;

                    neighbors[i]->parent = current_node;
                    neighbors[i]->f = tentative_f;
                    neighbors[i]->g = tentative_g;

                    heap_push(&open_list, neighbors[i]);

                    if (neighbors[i] == goal_node) {
                        goal_found = true;
                        break;
                    }
                }

                current_node->visited = true;
            }
        }

        BeginDrawing();
        ClearBackground(BACKGROUND_COLOR);

        draw_grid(&grid, start_node, goal_node, current_node, goal_found, path_impossible, open_list, tile_size);

        EndDrawing();
    }
    CloseWindow();
    return 0;
}
