#!/usr/bin/env bash
set -e

CFLAGS=$(pkg-config --cflags vulkan glfw3)
LIBS=$(pkg-config --libs vulkan glfw3)

read -n 1 -p "[Y] Compile it? " usrOpt

if [ "$usrOpt" == "Y" ]; then 
	gcc -Wall -Wextra ezengine.c -o out/output.exe $CFLAGS $LIBS 
else
	gcc $CFLAGS $LIBS -fsyntax-only -Wall -Wextra ezengine.c
fi
