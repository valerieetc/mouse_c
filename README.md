# Welcome to My Mouse
***

## Task
The problem was to find the shortest path on a given maze and print it.

## Description
The program receives a file with a maze. It traverses the maze with breadth-first search (BFS), while keeping 
track of visited cells, and finds the shortest path, observing the priority of directions (up > left > right > down). 
It then prints out the maze with the shortest path marked on it.
The program also checks the validity of the maze: correct number of lines, their length and '\n' at the end; 
correct start and finish cells; no unmentioned characters on the maze; the existence of a solution. 
If the maze is invalid, the program prints out the message "MAP ERROR" and terminates.

## Installation
You can install the program by running make.
As a prerequisite you need to have a GCC compiler and the Make utility.

## Usage
A map can be created with the help of maze_generator.rb the following way:
```
ruby maze_generator.rb LINES COLS "[full char][empty char][path char][start char][finish char]" > filename
```
Example: ruby maze_generator.rb 10 10 "* o12" > 01.map

Once the map has been made, it can be passed into the my_mouse program the following way:
```
./my_mouse [filename]
```
Example: ./my_mouse 01.map
