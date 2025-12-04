python ..\..\tools\blendpart_gen\density_to_vertices.py galaxy_map.png galaxy.csv 390 -atten 35
python ..\..\tools\blendpart_gen\density_to_vertices.py ..\..\work\logo_dmap.png logo.csv 390 -zxy -thres 0.4 -tlsz 4
copy /b galaxy.csv+logo.csv galaxy_logo.csv
python ..\..\tools\blendpart_gen\blendpart_gen.py galaxy_logo.csv part.bin anim.bin -frc 672
python ..\..\tools\blendpart_gen\blendpart_gen.py galaxy_logo.csv part.bin anim_fifty.bin -frc 575