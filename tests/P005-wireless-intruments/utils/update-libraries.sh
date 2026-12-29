#!/bin/bash

gy85="$HOME/Arduino/libraries/GY85"
wifiosc="$HOME/Arduino/libraries/WiFiOSC"

mkdir -p "$gy85"
mkdir -p "$wifiosc"

cp ./GY85.h ./GY85.cpp "$gy85/"
echo "Library files copied to $gy85"

cp ./WiFiOSC.h ./WiFiOSC.cpp "$wifiosc/"
echo "Library files copied to $wifiosc"
