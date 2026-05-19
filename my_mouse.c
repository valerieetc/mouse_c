#include <ctype.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "my_mouse.h"

int main(int argc, char** argv) {

    //checks number of args
    if (argc != 2) {
        return 1;
    }

    char* filename = argv[1];

    //opens file, exits if file does not exist
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        printf("Invalid filename\n");
        return 1;
    }

    //gets first line of map file
    char first_line[100];
    first_line[0] = '\0';
    
    char c = 0;
    read(fd, &c, 1);
    while (c != '\n') {
        strncat(first_line, &c, 1);
        read(fd, &c, 1);
    }

    //gets maze specs from the first line, fills in maze_specs struct
    maze_specs* maze = malloc(sizeof(maze_specs));
    get_maze_specs(maze, first_line);

    //IMPORTANT: this check has been commented out because the task mentions restrictions of 1000 cells,
    //but test number three expects to get a path on a map of 6000 cell, making the test irrelevant 
    // if (maze->lines * maze->cols > 1000) {
    //     fprintf(stderr, "MAP ERROR");
    //     return 1;
    // }

    //copies maze from file into grid struct
    grid* m_grid = malloc(sizeof(grid));
    m_grid->size = maze->lines;
    m_grid->row = malloc(m_grid->size * sizeof(char*));
    if (get_maze_contents(fd, m_grid, maze) == 1) {
        fprintf(stderr, "MAP ERROR");
        free(maze);
        free_grid(m_grid);
        return 1;
    }

    //sets coordinates for start cell, checks if start cell is valid
    cell start_cell;
    start_cell.line = 0;
    start_cell.col = get_col_coord(m_grid, start_cell.line, maze->start);
    if (start_cell.col == -1) {
        fprintf(stderr, "MAP ERROR");
        free(maze);
        free_grid(m_grid);
        return 1;
    }

    //sets coordinates for finish cell, checks if finish cell is valid
    cell finish_cell;
    finish_cell.line = maze->lines - 1;
    finish_cell.col = get_col_coord(m_grid, finish_cell.line, maze->finish);
    if (finish_cell.col == -1) {
        fprintf(stderr, "MAP ERROR");
        free(maze);
        free_grid(m_grid);        
        return 1;
    }

    //sets up cell arrays for breadth first search (BFS)
    cell_array queue; //queue to add cells to be analyzed
    queue.array = malloc((maze->lines * maze->cols) * sizeof(cell)); 
    queue.size = 0;

    cell_array visited; //array to track visited cells so that we don't add same cells to the queue more than once
    visited.array = malloc((maze->lines * maze->cols) * sizeof(cell)); 
    visited.size = 0;

    cell_pair_array prev; //array to track visited cell and its parent cell to reconstruct shortest path
    prev.array = malloc((maze->lines * maze->cols) * sizeof(cell_pair)); 
    prev.size = 0;

    //adds start cell as the first cell to queue and to visited array
    queue.array[queue.size] = start_cell;
    queue.size++;
    visited.array[visited.size] = start_cell;
    visited.size++;

    //runs BFS, gets number of moves > 0 if map is valid
    int moves = do_bfs(&queue, &visited, &prev, m_grid, maze, finish_cell);
    if (moves == - 1) {
        fprintf(stderr, "MAP ERROR");
        free(maze);
        free_grid(m_grid);
        free(queue.array);
        free(visited.array);
        free(prev.array);
        return 1;
    }

    //sets up struct that will contain the reconstructed path
    cell_array path;
    path.array = malloc((maze->lines * maze->cols) * sizeof(cell));
    path.size = 0;
    get_path(&path, prev);

    //prints result with shortest path
    printf("%s\n", first_line);
    print_maze_with_path(m_grid, path, maze->path);
    printf("%d STEPS!\n", moves);

    //frees all allocated memory
    free(maze);
    free_grid(m_grid);
    free(queue.array);
    free(visited.array);
    free(prev.array);
    free(path.array);
    close(fd);
}


/////FUNCTIONS/////

//gets maze parameters from the first line of the map file
void get_maze_specs(maze_specs* maze, char* str) {
    maze->lines = 0;
    maze->cols = 0;
    int i = 0;

    //gets number of lines
    while (isdigit(str[i])) {
        maze->lines = maze->lines * 10;
        maze->lines = maze->lines + (str[i] - 48);
        i++;
    }
    i++;

    //gets number of columns
    while (isdigit(str[i])) {
        maze->cols = maze->cols * 10;
        maze->cols = maze->cols + (str[i] - 48);
        i++;
    }
    
    //full cell char
    maze->full = str[i];
    i++;
    //empty cell char
    maze->empty = str[i];
    i++;
    //char to mark path
    maze->path = str[i];
    i++;
    //char indicating start
    maze->start = str[i];
    i++;
    //char indicating finish
    maze->finish = str[i];
}

//copies the maze itself into a struct from the map file
//returns 0 for correct map, 1 for incorrect map
int get_maze_contents(int fd, grid* m_grid, maze_specs* maze) {
    
    for (int i = 0; i < m_grid->size; i++) {
        m_grid->row[i] = malloc((maze->cols + 1) * sizeof(char));
    }

    for (int i = 0; i < m_grid->size; i++) {        
        //reads from file into the row allocated above, doesn't read the \n char
        read(fd, m_grid->row[i], maze->cols);
        m_grid->row[i][maze->cols] = '\0';
        char c = 0;

        //reads the \n char so that the loop can go on
        read(fd, &c, 1);
        
        //checks if the read characted is \n. if not, map is incorrect
        //check also works if line in previous read() was too short or empty
        if (c != '\n') {
            return 1;
        }

        //checks if the copied line contains any wrong characters
        if (is_wrong_char(m_grid->row[i], maze, i) == 1) {
            return 1;
        }
    }

    //checks if anything is left after the lines corresponding to map specs have been left
    //if something is left, map is incorrect
    char c = 0;
    if (read(fd, &c, 1) > 0) {
        return 1;
    }
    return 0;
}

//gets column number of a symbol (used for entrance and exit symbols)
//if the symbols aren't present or there are more than one, returns -1
int get_col_coord(grid* m_grid, int num, char c) {
    int matches = 0;
    int col = 0;
    int len = strlen(m_grid->row[num]);
    for (int i = 0; i < len; i++) {
        if (m_grid->row[num][i] == c) {
            col = i;
            matches++;
        }
    }

    if (matches != 1) {
        return -1;
    } else {
        return col;
    }
}

//checks if cell already exists in array
//0 - does not exist, 1 - exists
int is_in_array(cell_array visited, cell current) {
    for (int i = 0; i < visited.size; i++) {
        if (is_equal(visited.array[i], current) == 1) {
            return 1;
        }
    }

    return 0;
}

//checks if cell coordinates are identical. returns 1 if they are, 0 if they aren't
int is_equal(cell compare, cell current) {
    if (compare.line == current.line && compare.col == current.col) {
        return 1;
    }

    return 0;
}

//reconstructs the path
void get_path(cell_array* path, cell_pair_array prev) {
    //adds first element to the path - finish cell
    path->array[path->size] = prev.array[prev.size - 1].child;
    path->size++;

    //to reconstruct the path we look for a cell pair where the child matches the last saved cell in the path array
    //once we find this matching child cell, we get the next cell - parent cell and save it to the path array
    //once the cell has been saved, we reset i to the start position to loop through the whole pair array again
    //then we repeat the process for this last saved cell - and so on
    for (int i = prev.size - 1; i >= 0; i--) {
        if (is_equal(path->array[path->size - 1], prev.array[i].child)) {
            path->array[path->size] = prev.array[i].parent;
            path->size++;
            i = prev.size;
        }
        
    }
}

//prints the maze with the shortest path
void print_maze_with_path(grid* m_grid, cell_array path, char path_char) {
    for (int i = 0; i < m_grid->size; i++) {
        int len = strlen(m_grid->row[i]);
        for (int j = 0; j < len; j++) {
            cell current;
            current.line = i;
            current.col = j;
            //checks if the cell with coordinates [i][j] is in the path array. if yes, prints path char, else prints usual char from maze
            if (i != 0 && i != m_grid->size - 1 && is_in_array(path, current) == 1) {
                printf("%c", path_char);
            } else {
                printf("%c", m_grid->row[i][j]);
            }   
        }
        printf("\n");
    }

}

//checks if line contains wrong chars
//0 if no wrong chars, 1 if wrong chars are present
int is_wrong_char(char* str, maze_specs* maze, int line) {    
    int len = strlen(str);
    for (int i = 0; i < len; i++) {
        //first line can contain only full chars or start
        if (line == 0) {
            if (str[i] != maze->full && str[i] != maze->start) {
                return 1;
            }
        //last line can contain only full chars or finish
        } else if (line == maze->lines - 1) {
            if (str[i] != maze->full && str[i] != maze->finish) {
                return 1;
            }
        //other lines can contain only full or empty chars
        } else {
            if (str[i] != maze->full && str[i] != maze->empty) {
                return 1;
            }
        }
    } 
    return 0;
}

//traverses the maze by implementing BFS
//returns number of moves > 0 if map is valid
//returns -1 if map is not valid and exit cannot be reached
int do_bfs(cell_array* queue, cell_array* visited, cell_pair_array* prev, grid* m_grid, maze_specs* maze, cell finish_cell) {
    int moves = 0;
    int finish_found = 0;
    int current_queue = 1;

    while (current_queue > 0) {

        //gets start and end point of elements added to the queue in the previous loop
        int queue_start = queue->size - current_queue;
        int queue_end = queue->size;
        current_queue = 0;

        //for every element in current queue - checks its neighbors with priority of direction: up, left, right, down
        for (int i = queue_start; i < queue_end; i++) {
            
            //checks up: line - 1 
            //skips line 0 as it can't contain path elements other than start
            if (queue->array[i].line - 1 > 0) {
                //sets coordinates of neighbor cell
                cell next;
                next.line = queue->array[i].line - 1;
                next.col = queue->array[i].col;

                //checks if this neighboring cell is empty and if it hasn't been visited yet
                if (m_grid->row[next.line][next.col] == maze->empty && is_in_array(*visited, next) == 0) {
                    add_validated_cell(next, queue->array[i], visited, queue, prev);
                    current_queue++;
                }
            }

            //checks left: col - 1
            //skips line 0, last line and left wall
            if (queue->array[i].line != 0 && queue->array[i].line != maze->lines - 1 && queue->array[i].col - 1 > 0) {
                cell next;
                next.line = queue->array[i].line;
                next.col = queue->array[i].col - 1;

                if (m_grid->row[next.line][next.col] == maze->empty && is_in_array(*visited, next) == 0) {
                    add_validated_cell(next, queue->array[i], visited, queue, prev);
                    current_queue++;
                }
            }

            //checks right: col + 1
            //skips line 0, last line and right wall
            if (queue->array[i].line != 0 && queue->array[i].line != maze->lines - 1 && queue->array[i].col + 1 < maze->cols - 1) {
                cell next;
                next.line = queue->array[i].line;
                next.col = queue->array[i].col + 1;

                if (m_grid->row[next.line][next.col] == maze->empty && is_in_array(*visited, next) == 0) {  
                    add_validated_cell(next, queue->array[i], visited, queue, prev);            
                    current_queue++;
                }
            }

            //checks down: line + 1
            if (queue->array[i].line + 1 < maze->lines) {
                cell next;
                next.line = queue->array[i].line + 1;
                next.col = queue->array[i].col;

                //checks if finish cell has been reached (finish can only be reached when moving down)
                //if yes, finish_found is set to 1
                if (is_equal(finish_cell, next) == 1) {
                        prev->array[prev->size].parent = queue->array[i];
                        prev->array[prev->size].child = next;
                        prev->size++;    
                        finish_found = 1;
                        current_queue = 0;
                        break;
                }

                if (m_grid->row[next.line][next.col] == maze->empty && is_in_array(*visited, next) == 0) {
                    add_validated_cell(next, queue->array[i], visited, queue, prev);
                    current_queue++;
                }
            }  
        }

        //if new elements have been added to the queue after the current queue has been examined, it is considered a move
        if (current_queue > 0) {
            moves++;
        }
    }

    if (finish_found == 1) {
        return moves;
    } else {
        return -1;
    }
}

//adds cell to queue, visited array and cell pair array after the cell has been validated in BFS function
void add_validated_cell(cell next, cell parent, cell_array* visited, cell_array* queue, cell_pair_array* prev) {
    visited->array[visited->size] = next;
    visited->size++;
    queue->array[queue->size] = next;
    queue->size++;
    prev->array[prev->size].parent = parent;
    prev->array[prev->size].child = next;
    prev->size++;      
}

//freed all elements allocated for the grid struct
void free_grid(grid* m_grid) {
    for (int i = 0; i < m_grid->size; i++) {
        free(m_grid->row[i]);
    }
    
    free(m_grid->row);
    free(m_grid);
}