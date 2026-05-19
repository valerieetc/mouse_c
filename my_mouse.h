#ifndef MY_MOUSE_H
#define MY_MOUSE_H

typedef struct {
    int lines;
    int cols;
    char full;
    char empty;
    char path;
    char start;
    char finish;
} maze_specs;

typedef struct {
    int size;
    char** row;
} grid;

typedef struct {
    int line;
    int col;
} cell;

typedef struct {
    cell parent;
    cell child;
} cell_pair;

typedef struct {
    cell* array;
    int size;
} cell_array;

typedef struct {
    cell_pair* array;
    int size;
} cell_pair_array;

void get_maze_specs(maze_specs* maze, char* str);
int get_maze_contents(int fd, grid* m_grid, maze_specs* maze);
int get_col_coord(grid* m_grid, int num, char c);
int is_wrong_char(char* str, maze_specs* maze, int line);
int is_in_array(cell_array visited, cell current);
int is_equal(cell compare, cell current);
int do_bfs(cell_array* queue, cell_array* visited, cell_pair_array* prev, grid* m_grid, maze_specs* maze, cell finish_cell);
void add_validated_cell(cell next, cell parent, cell_array* visited, cell_array* queue, cell_pair_array* prev);
void get_path(cell_array* path, cell_pair_array prev);
void print_maze_with_path(grid* m_grid, cell_array path, char path_char);
void free_grid(grid* m_grid);

#endif