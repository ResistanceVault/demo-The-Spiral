import sys
import argparse
import itertools
import random
import csv

import png

frame_width_px = -1
frame_height_px = -1

tile_size = 8

def load_png(file_name):
	global frame_width_px
	global frame_height_px

	print('load_png %s' % file_name)
	rdr = png.Reader(filename = file_name)
	rdr.read()
	img = rdr.asRGBA8()
	frame_width_px = img[0]
	frame_height_px = img[1]
	print('%d x %d' % (frame_width_px, frame_height_px))
	return list(img[2])


def generate_vertices(pix, filename, vert_cnt, attenuation, threshold, zxy):
	random.seed(42381337)
	
	tot_dens = 0
	dens = [[0 for _ in range(frame_width_px // tile_size)] for _ in range(frame_height_px // tile_size)]
	for y in range(frame_height_px):
		for x in range(frame_width_px):
			tot_dens += pix[y][x * 4 + 1]
			dens[y // tile_size][x // tile_size] += pix[y][x * 4 + 1]
	
	verts = list()
	
	for it in range(vert_cnt):
		accepted = False
		
		while not accepted:
			vert = [random.randrange(frame_width_px), random.randrange(frame_height_px)]
			z = pix[vert[1]][vert[0] * 4 + 0] / 255.0
			vert.append(random.uniform(-z / attenuation, z / attenuation))

			tile_dens = dens[vert[1] // tile_size][vert[0] // tile_size]
			tile_vdens = 0
			for v in verts:
				if v[0] // tile_size == vert[0] // tile_size and v[1] // tile_size == vert[1] // tile_size:
					tile_vdens += 1
#			print(tile_vdens, vert_cnt, tile_dens, tot_dens)
			accepted = (tile_vdens + threshold) / vert_cnt <= tile_dens / tot_dens
		
		verts.append(vert)
			
	with open(filename, 'w', newline='') as csvfile:
		vertwriter = csv.writer(csvfile, delimiter=',', quotechar='|', quoting=csv.QUOTE_MINIMAL)
		for v in verts:
			if zxy:
				vertwriter.writerow([v[2], v[0] / frame_width_px - 0.5, v[1] / frame_height_px - 0.5])
			else:
				vertwriter.writerow([v[0] / frame_width_px - 0.5, v[1] / frame_height_px - 0.5, v[2]])
	
def main(args):
	global tile_size
	
	tile_size = args.tlsz
	
	pix = load_png(args.src_png)
	generate_vertices(pix, args.dst_csv, args.vert_cnt, args.atten, args.thres, args.zxy)
	
if __name__ == '__main__':
	arg_parse = argparse.ArgumentParser(description = 'Generate vertices from red/green density / height PNG')
	arg_parse.add_argument('src_png', help = 'Source PNG file')
	arg_parse.add_argument('dst_csv', help = 'Destination CSV vertices')
	arg_parse.add_argument('vert_cnt', type = int, help = 'Vertices count')

	arg_parse.add_argument('-atten', help = 'Z attenuation', type = float, default = 17.5);
	arg_parse.add_argument('-thres', help = 'Density threshold', type = float, default = 0.166);
	arg_parse.add_argument('-tlsz', help = 'Tile size', type = int, default = tile_size);
	arg_parse.add_argument('-zxy', help = 'ZXY coordinates', action = 'store_true');
	
	arg_parse.add_argument('-v', help = 'Verbose output', action = 'store_true');
	
	main(arg_parse.parse_args())
