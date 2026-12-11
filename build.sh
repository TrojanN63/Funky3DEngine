#!/bin/bash

CC=g++
CPPFLAGS=$(pkg-config --cflags glew assimp)
LDFLAGS=$(pkg-config --libs glew assimp)
LDFLAGS="$LDFLAGS -lglut -lX11"

$CC main.cpp transform.cpp camera.cpp projection.cpp math.cpp stb_image.cpp texture.cpp mesh.cpp $LDFLAGS -o build/test
