#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
mkdir -p build

g++ -std=c++17 -Wall -Wextra -Iinclude \
  gui/gui_main.cpp \
  src/AVLTree.cpp \
  src/HistoryStore.cpp \
  src/Graph.cpp \
  src/LfuCache.cpp \
  src/BrowserSession.cpp \
  src/FileStore.cpp \
  $(pkg-config --cflags --libs raylib) \
  -o build/browser-gui
