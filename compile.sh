#! /bin/bash
g++ -std=c++14 -O2 -o lab4 main.cpp
# ./lab4


# sudo apt update && sudo apt install -y libsdl2-dev libsdl2-ttf-dev pkg-config
g++ -std=c++14 -O2 -I. stream_viz_sdl.cpp -o stream_viz $(pkg-config --cflags --libs sdl2 SDL2_ttf)
# ./stream_viz