CS 216L Data Structures Lab - Semester Project
Project P18: Web Browser History and Cache Simulator

Group members:
  Abdulhanan    - LFU cache and min-heap
  Aitzaz        - hash table, AVL tree, history store
  Abdullah      - page link graph, queue, BFS crawler
  Haroon        - navigation stacks, circular tab list, session wiring
  Rabia         - menu CLI, file persistence, dataset generator

Compile and run:
  g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o build/browser
  ./build/browser [cache-capacity]

Dataset generator (writes data/dataset.txt with 1500 records):
  g++ -std=c++17 data/generate.cpp -o build/generate
  ./build/generate

Run steps:
  1. Start the program with ./build/browser 5
  2. Choose 17 to load data/dataset.txt (1500 records)
  3. Use the numbered menu for navigation, tabs, history, graph and cache
  4. Choose 18 to save state; the state is also saved on exit
  5. Choose 19 to load the saved state, or just restart the program

Data structures used:
  - Two stacks (Stack) for back and forward navigation
  - Circular doubly linked list (CircularList) for open tabs
  - AVL tree (AVLTree) for history ordered by visit time
  - Hash table (HashTable) for URL lookup, page lookup and history index
  - Min-heap (MinHeap) for the LFU page cache eviction order
  - Directed graph (Graph) for page links
  - Queue (Queue) for BFS crawling
  - LFU cache (LfuCache) of fixed size

GitHub repository: https://github.com/Abdulhanan535/browser-sim
Demo video link: (add after recording)
