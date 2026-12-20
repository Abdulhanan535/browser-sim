# AGENTS.md

## Project
CS 216L Data Structures Lab project P18: Web Browser History and Cache
Simulator. C++17, compiled with g++ on the lab PCs.

## Modules & ownership
| Module                    | Files                                              | Owner      | GitHub                |
|---------------------------|----------------------------------------------------|------------|-----------------------|
| LFU cache + min-heap      | include/MinHeap.hpp, include/LfuCache.hpp, src/LfuCache.cpp | Abdulhanan | @Abdulhanan535        |
| History (AVL + hash)      | include/HashTable.hpp, include/AVLTree.hpp, src/AVLTree.cpp, include/HistoryStore.hpp, src/HistoryStore.cpp | Aitzaz | @aitzaaz              |
| Page graph (BFS + queue)  | include/Queue.hpp, include/Graph.hpp, src/Graph.cpp | Abdullah   | @2501778-maker        |
| Session (stacks + tabs)   | include/Stack.hpp, include/CircularList.hpp, include/BrowserSession.hpp, src/BrowserSession.cpp | Haroon | @haroon-forge         |
| CLI, files, dataset       | include/FileStore.hpp, src/FileStore.cpp, include/Cli.hpp, src/Cli.cpp, src/main.cpp, data/generate.cpp, data/dataset.txt, README.txt | Rabia | @rabiabushra751-rb |

## Tasks
- Abdulhanan: optional GUI frontend in gui/ (separate from the graded console
  build; backend stays as is)

## Build
    g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o build/browser

## Dataset generator
    g++ -std=c++17 data/generate.cpp -o build/generate
    ./build/generate

## Constraints
- Only these standard headers are allowed: iostream, fstream, string,
  cmath, ctime, cstdlib. No STL containers or algorithms.
- Every structure is written from scratch with classes, pointers and
  dynamic memory. Every new has a matching delete.
- Menu driven console interface, input validation on every prompt.
- Data persists in data/state.txt between runs.

## Rules
- A module owner edits only their own files.
- Headers are the contract; changes to them must stay additive.
- `#pragma once`; no `using namespace std;` in headers.

## Style
- Short functions, short files, full words over abbreviations.
- Members end with `_`, locals are plain nouns.
- Comments stay minimal and only explain the non obvious why.
