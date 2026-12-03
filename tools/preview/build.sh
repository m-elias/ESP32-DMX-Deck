#!/bin/sh
# usage: build.sh <sketch dir>
set -e
cd "$(dirname "$0")"; mkdir -p out shots
g++ -std=c++17 -Istub -I"$1" -o out/dump dump.cpp && out/dump
