 ..\..\tools\magick.exe heightmap256.png -level 0,63! -level 0,127 heightmap256_64.png
..\..\tools\magick.exe  heightmap256_64.png -depth 8 heightmap256.gray
..\..\tools\terrain_hmap\terrain_hmap.py heightmap256.gray heightmap256.bin
