import sys
import argparse
import itertools
import random
import csv
import math

opAddiWA0 = 0x0650
opAddiLA0 = 0x0690
opAddiWdA0 = 0x0668
opAddiLdA0 = 0x06a8

opRts = 0x4e75
opJmpA2 = 0x4ed2

fbWidth = 320
fbHeight = 176

frameCount = 460
screenBorder = 4

raw_particles = [
	[[3]],
	[[4]],
	[[0,1,0], [1,4,1], [0,1,0]],
	[[0,2,0], [2,5,2], [0,2,0]],
	[[0,0,1,0,0], [0,1,3,1,0], [1,3,5,3,1], [0,1,3,1,0], [0,0,1,0,0]],
	[[0,0,1,0,0], [0,1,4,1,0], [1,4,5,4,1], [0,1,4,1,0], [0,0,1,0,0]],
	[[0,0,0,1,0,0,0], [0,0,1,2,1,0,0], [0,1,2,3,2,1,0], [1,2,3,5,3,2,1], [0,1,2,3,2,1,0], [0,0,1,2,1,0,0], [0,0,0,1,0,0,0]],
	[[0,0,0,1,0,0,0], [0,0,1,2,1,0,0], [0,1,2,4,2,1,0], [1,2,4,6,4,2,1], [0,1,2,4,2,1,0], [0,0,1,2,1,0,0], [0,0,0,1,0,0,0]],
]

part_code = [
	0x341b, # move.w  (a3)+,d2
	0x204c, # movea.l a4,a0
	0x1a02, # move.b  d2,d5
	0xda05, # add.b   d5,d5
	0xd0c5, # adda.w  d5,a0
	0xc444, # and.w   d4,d2
	0x8443, # or.w    d3,d2
	0x2242, # movea.l d2,a1
	0x4ed1, # jmp     (a1)
]

def make_dst_part(filename, fluidsim_scene):
	is_drawing = list()
	code = []
	
	print("make_dst_part")

	for part in raw_particles:
		for xpos in range(8):
			part_tab = list()
			for line in part:
				half_line_len = len(line) >> 1
				tab = [0 for _ in range(16)]
				for i in range(len(line)):
					it = i - half_line_len + xpos
					if it >= -4 and it < 12:
						tab[it + 4] = line[i]
				part_tab.append((tab[0] << 12) | (tab[1] << 8) | (tab[2] << 4) | (tab[3] << 0))
				part_tab.append((tab[4] << 12) | (tab[5] << 8) | (tab[6] << 4) | (tab[7] << 0))
				part_tab.append((tab[8] << 12) | (tab[9] << 8) | (tab[10] << 4) | (tab[11] << 0))
				part_tab.append((tab[12] << 12) | (tab[13] << 8) | (tab[14] << 4) | (tab[15] << 0))
#			print(part_tab)
			for xoff in range(2):
				part_tab_xoff = part_tab[:]
				if xoff != 0:
					part_tab_xoff.insert(0, 0);
					part_tab_xoff.insert(0, 0);
					part_tab_xoff.insert(0, 0);
					part_tab_xoff.insert(0, 0);
				for half in range(2):
					spr_code = list()
					word_count = 0					
					for i in range(len(part_tab_xoff)):
						if part_tab_xoff[i] != 0 and (i & 4) == (half * 4):
							offset = (i >> 2) - half
							if i % 4 == 0:  offset += fbWidth * fbHeight // 8 - fbHeight
							if i % 4 == 2:  offset += fbWidth * fbHeight // 8
							if i % 4 == 3:  offset += fbHeight
							
							op = list()
							if offset == 0:
								op.append(opAddiWA0)
							else:
								op.append(opAddiWdA0)
							op.append(part_tab_xoff[i])
							word_count += 2
							if offset != 0:
								op.append(offset)
								word_count += 1
							spr_code.append(op)

					# word ops fusion -> long (opti)

					sorted_spr_code = sorted(spr_code, key = lambda itm: 0 if len(itm) <= 2 else itm[2])
#					print(sorted_spr_code)
					
					i = 0
					while i < len(sorted_spr_code) - 1:
						off = 0 if len(sorted_spr_code[i]) <= 2 else sorted_spr_code[i][2]
						off2 = 0 if len(sorted_spr_code[i + 1]) <= 2 else sorted_spr_code[i + 1][2]
						if off2 == off + 2:
							lop = list()
							if off == 0:
								lop.append(opAddiLA0)
								word_count -= 5
							else:
								lop.append(opAddiLdA0)
								word_count -= 6
							lop.append(sorted_spr_code[i][1])
							lop.append(sorted_spr_code[i + 1][1])
							word_count += 3
							if off != 0:
								lop.append(off)
								word_count += 1
							
							sorted_spr_code.pop(i + 1)
							sorted_spr_code.pop(i)
							sorted_spr_code.insert(i, lop)
						i += 1
					
					is_drawing.append(word_count != 0);
					
					sorted_spr_code.append(part_code)
					word_count += len(part_code)
						
#					print(sorted_spr_code)
						
					code += sorted_spr_code
					code += [[0] for _ in range(32 - word_count)]
					
	data = list()	
	for op in code:
		for word in op:
			data.append((word >> 8) & 0xff)
			data.append(word & 0xff)
	
	# part version 0 is the terminator
	term_part = [opJmpA2 >> 8, opJmpA2 & 0xff] + [0] * 62
	data = term_part * 2 + data[2 * 64 : ]
	is_drawing[0] = False
	is_drawing[1] = False
		
	print("%8d bytes" % len(data))

	f = open(filename, 'wb')			
	f.write(bytes(data))
	f.close()
	
	return is_drawing
		
		
def make_dst_anim(csvfn, filename, fluidsim_scene, is_drawing):
	global frameCount
	
	print("make_dst_anim")

	enc_parts = list()
	xyzparts = list()
	xyzparts_alt = list()
	part_counts = list()
	
	part_count = 0
	part_pos = 0
	with open(csvfn, newline='') as csvfile:
		for irow, row in enumerate(csv.reader(csvfile, delimiter=',')):
			if part_count == 0 and fluidsim_scene:
				part_count = int(row[0])
				part_counts.append(part_count)
			else:
				xyzparts.append([float(row[0]), float(row[1]), float(row[2])])
				if fluidsim_scene:
					part_count -= 1
					
	reported_part_count = 0
	
	if fluidsim_scene:
		frameCount = min(frameCount, len(part_counts))
	else:
		xyzparts_alt = xyzparts[len(xyzparts)//2:]
		xyzparts = xyzparts[:len(xyzparts)//2]
		
		xyzparts_alt = sorted(xyzparts_alt, key = lambda v: v[0] * 5.0 + v[1])
		xyzparts = sorted(xyzparts, key = lambda v: v[0] * 5.0 + v[1])
	
	for t in range(frameCount):
		parts = list()
		parts_xy_dict = dict()
		for ip, xyz in enumerate(xyzparts[part_pos : len(xyzparts) if len(part_counts) == 0 else part_pos + part_counts[t]]):
			x = xyz[0]
			y = xyz[1]
			z = -xyz[2] * 1.33
			angle1 = -math.pi / 4
			angle2 = -math.pi / 4
			zoom = 4.0

			# d2v
			if not fluidsim_scene:
				speed = 1.0
				time = t / (2 *frameCount / 3)
				
				angle1 = time * 3.0 * math.pi * speed
				angle2 = -math.pi / 2.5 + time * math.pi * speed
				zoom = time * 500.0 * speed + 100.0
				z = xyz[2]

				alpha = 0
				start = (448 - 7) * frameCount / 672
				if t >= start:
					strength = 4.0
					alpha = (t - start) / (frameCount - start)
					alpha = math.tanh(alpha * strength) / math.tanh(strength)
				alpha_rev = 1.0 - alpha
				
				zoom = alpha_rev * zoom + alpha * 150.0
				angle1 = alpha_rev * angle1 + alpha * 4 * math.pi
				angle2 = alpha_rev * angle2 + alpha * math.pi

				angle1 = -angle1
				
				ip_a = len(xyzparts) - 1 - ip

				x = alpha_rev * x + alpha * xyzparts_alt[ip_a][0]
				y = alpha_rev * y + alpha * xyzparts_alt[ip_a][1]
				z = alpha_rev * z + alpha * -xyzparts_alt[ip_a][2] * 0.67
				
				z *= 2.5

			nz = -x*(math.cos(angle1)*math.cos(angle2))-y*(math.sin(angle1)*math.cos(angle2))-z*math.sin(angle2)+256
			nx = (-x*math.sin(angle1)+y*math.cos(angle1))/nz
			ny = (-x*(math.cos(angle1)*math.sin(angle2))-y*(math.sin(angle1)*math.sin(angle2))+z*math.cos(angle2))/nz

			xp = round(nx*fbWidth * zoom)+fbWidth // 2
			yp = round(ny*fbHeight * zoom)+fbHeight // 2 + 6
			zp = round((300 - nz) / 30)

			# d2v
			if not fluidsim_scene:
				zp = round((256.5 - nz) * 4.25)

			zs = min(max(zp * (len(raw_particles) - 1) // 3, 0), len(raw_particles) - 1)

			hidden_part = False
			if fluidsim_scene:
				hidden_part |= yp < 12 # in FB letterbox
				hidden_part |= xp < 40 and yp >= 32 and yp < 80 # under water pipe
				
			if xp >= screenBorder and xp < fbWidth - screenBorder and yp >= 0 and yp < fbHeight - screenBorder and not hidden_part:
				if (xp, yp) not in parts_xy_dict:
						parts.append([xp, yp, zs])
						parts_xy_dict[(xp, yp)] = len(parts) - 1
				# else:
					# if zs > parts[parts_xy_dict[(xp, yp)]][2]:
						# parts[parts_xy_dict[(xp, yp)]][2] = zs

		if fluidsim_scene:
			part_pos += part_counts[t]

		reported_part_count += len(parts)
		
		for x in range(0, fbWidth, 8):
			for part in parts:
				if part[0] >= x and part[0] < x + 8:
					enc_part = ((part[1] & 1) << 7) | (part[1] >> 1) | ((part[0] % 8) + (part[2] * 8)) << 8
					if is_drawing[((enc_part >> 6) & ~1) + (t & 1)]:
						enc_parts.append(enc_part)
			enc_parts.append(0)

	data = list()	
	data.append((frameCount >> 8) & 0xff)
	data.append(frameCount & 0xff)
	for part in enc_parts:
		data.append((part >> 8) & 0xff)
		data.append(part & 0xff)
		
	print("%8d bytes, %d frames, %g avg. particles per frame" % (len(data), frameCount, reported_part_count / frameCount))

	f = open(filename, 'wb')			
	f.write(bytes(data))
	f.close()

def main(args):
	global fbWidth
	global fbHeight
	global screenBorder	
	global frameCount
	
	fbWidth = args.width
	fbHeight = args.height
	screenBorder = args.border
	frameCount = args.frc
	
	is_drawing = make_dst_part(args.dst_part, args.fluidsim)
	make_dst_anim(args.src_csv, args.dst_anim, args.fluidsim, is_drawing)
	
if __name__ == '__main__':
	arg_parse = argparse.ArgumentParser(description = 'Generate data for blended particles FX')
	arg_parse.add_argument('src_csv', help = 'Source vertices file')
	arg_parse.add_argument('dst_part', help = 'Destination particles file')
	arg_parse.add_argument('dst_anim', help = 'Destination animation file')
	
	arg_parse.add_argument('-width', help = 'FB width', type = int, default = fbWidth);
	arg_parse.add_argument('-height', help = 'FB height', type = int, default = fbHeight);
	arg_parse.add_argument('-border', help = 'FB border', type = int, default = screenBorder);
	arg_parse.add_argument('-frc', help = 'Frame count', type = int, default = frameCount);
	arg_parse.add_argument('-v', help = 'Verbose output', action = 'store_true');
	arg_parse.add_argument('-fluidsim', help = 'Fluids simulation scene', action = 'store_true');

	main(arg_parse.parse_args())
