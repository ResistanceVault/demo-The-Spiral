import sys
import argparse
import itertools

import png

md68kFreqNTSC = 7670453;
mdScanlinesNTSC = 262;

opLEAdA0A0 = 0x41e8;
opLEAdA1A1 = 0x41e8 | 0x0201;

opAddqWA0 = 0x5048;

opMoveWixA0 = 0x307c;

opMoveBdA0A1p = 0x12e8;
opMoveWdA0A1p = 0x32e8;
opMoveLdA0A1p = 0x22e8;

opMoveBD0dA1 = 0x1340;
opMoveWD0dA1 = 0x3340;
opMoveLD0dA1 = 0x2340;

opMoveBD0A1p = 0x12c0;

opMoveBdA0D0 = 0x1028;
opMoveWdA0D0 = 0x3028;
opMoveLdA0D0 = 0x2028;

opMoveBA0A1p = 0x12d0;
opMoveWA0A1p = 0x32d0;
opMoveLA0A1p = 0x22d0;

opMoveBA0pA1p = 0x12d8;
opMoveWA0pA1p = 0x32d8;
opMoveLA0pA1p = 0x22d8;

opMoveBmA0A1p = 0x12e0;
opMoveWmA0A1p = 0x32e0;
opMoveLmA0A1p = 0x22e0;

opLEAdA0A0Time = 8;

opAddqWA0Time = 4;

opMoveWixA0Time = 8;

opMoveBdA0A1pTime = 16;
opMoveWdA0A1pTime = 16;
opMoveLdA0A1pTime = 24;

opMoveBD0dA1Time = 8;
opMoveWD0dA1Time = 8;
opMoveLD0dA1Time = 12;

opMoveBD0A1pTime = 8;

opMoveBdA0D0Time = 12;
opMoveWdA0D0Time = 12;
opMoveLdA0D0Time = 16;

opMoveBA0A1pTime = 12;
opMoveWA0A1pTime = 12;
opMoveLA0A1pTime = 20;

opMoveBA0pA1pTime = 12;
opMoveWA0pA1pTime = 12;
opMoveLA0pA1pTime = 20;

opMoveBmA0A1pTime = 14;
opMoveWmA0A1pTime = 14;
opMoveLmA0A1pTime = 22;

opRts = 0x4e75;

opNoDstReg = 0xf1ff;
opNoSrcReg = 0xfff8;

tile_width = 8
tile_size = 32

frame_width = -1
frame_height = -1

def load_png(file_name):
	global frame_width
	global frame_height

	print('load_png %s' % file_name)
	rdr = png.Reader(filename = file_name)
	rdr.read()
	img = rdr.asRGBA8()
	frame_width_px = img[0]
	frame_height_px = img[1]
	print('%d x %d' % (frame_width_px, frame_height_px))
	if frame_height_px > 224:
		frame_width = int(frame_width_px / 8)
		frame_height = int(frame_height_px / 8)
		return list(img[2])
	else:
		frame_width = int(frame_width_px / 4)
		frame_height = int(frame_height_px / 4)
		arr = list()
		for yv in list(img[2]):
			line = list()
			for i in range(0,len(yv),4):
				line.append(yv[i+0])
				line.append(yv[i+1])
				line.append(yv[i+2])
				line.append(yv[i+3])
				line.append(yv[i+0])
				line.append(yv[i+1])
				line.append(yv[i+2])
				line.append(yv[i+3])
			arr.append(line[:])
			arr.append(line[:])
		return arr

def pix_to_moves(pix, lossy):
	print('pix_to_moves %d' % lossy)

	moves_a = list()
	moves_b = list()
	
	def get_uv(u, v):
		return (v & 0xff) | ((u & 0xff) << 8)
	
	def add_pruned_pxs_a(pxs, pxs_a):
		mn = sum(pxs) / len(pxs)
		cnt = len(pxs_a)
		while len(pxs_a) > cnt // 2:
			pxs_a_dis = [abs(v - mn) for v in pxs_a]
			pxs_a.remove(pxs_a[pxs_a_dis.index(max(pxs_a_dis))])
		pxs += pxs_a
		return pxs
	
	def do_1px(x, y, puv):
		upxs = [pix[y + 0][x * 4 + 0], pix[y + 0][x * 4 + 4], pix[y + 0][x * 4 + 8], pix[y + 0][x * 4 + 12],
			pix[y + 1][x * 4 + 0], pix[y + 1][x * 4 + 4], pix[y + 1][x * 4 + 8], pix[y + 1][x * 4 + 12]]

		if lossy > 1:
			upxs_a = [(min(upxs) - 1) & 0xff, (max(upxs) + 1) & 0xff]
			if x * 4 + 16 < len(pix[y]):
				upxs_a.append(pix[y + 0][x * 4 + 16])
				upxs_a.append(pix[y + 1][x * 4 + 16])
			upxs = add_pruned_pxs_a(upxs, upxs_a)

		vpxs = [pix[y + 0][x * 4 + 1], pix[y + 0][x * 4 + 5], pix[y + 0][x * 4 + 9], pix[y + 0][x * 4 + 13],
			pix[y + 1][x * 4 + 1], pix[y + 1][x * 4 + 5], pix[y + 1][x * 4 + 9], pix[y + 1][x * 4 + 13]]

		if lossy > 1:
			vpxs_a = [(min(vpxs) - 1) & 0xff, (max(vpxs) + 1) & 0xff]
			if x * 4 + 17 < len(pix[y]):
				vpxs_a.append(pix[y + 0][x * 4 + 17])
				vpxs_a.append(pix[y + 1][x * 4 + 17])
			vpxs = add_pruned_pxs_a(vpxs, vpxs_a)

		if lossy > 0:
			uvs = list()
			for comb in itertools.product(upxs, vpxs):
				uvs.append(get_uv(comb[0], comb[1]))
			
			uv = puv if puv >= min(uvs) and puv <= max(uvs) else sorted(uvs)[len(uvs) // 2]
		else:
			uv = get_uv(upxs[0], vpxs[0])
			
		transp = pix[y + 0][x * 4 + 2] == 255
		puv = uv + 1

		if y & 2:
			moves_b.append([uv, len(moves_b), 1, transp])
		else:
			moves_a.append([uv, len(moves_a), 1, transp])
			
		return puv
		
	w = frame_width * tile_width
	h = frame_height * tile_width
	puv = -1
	
	for x in range(0, w, 16):
		for y in range(0, h, 2):
			puv = do_1px(x + 0, y, puv)
			puv = do_1px(x + 4, y, puv)

	for x in range(0, w, 16):
		for y in range(0, h, 2):
			puv = do_1px(x + 8, y, puv)
			puv = do_1px(x + 12, y, puv)
			
	print('%d / %d moves' % (len(moves_a), len(moves_a) + len(moves_b)))

	return moves_a, moves_b

def optimise_moves(moves):
	print('optimise_moves')
	
	new_moves = moves[:]

	for im, move in enumerate(new_moves):
		ep0 = move[0]
		ep1 = move[1]
		if ((ep0 | ep1) & 1) == 0 and im < len(new_moves) - 3 and move[2] == 1 and \
				new_moves[im + 1][2] == 1 and new_moves[im + 1][0] == ep0 + 1 and new_moves[im + 1][1] == ep1 + 1 and \
				new_moves[im + 2][2] == 1 and new_moves[im + 2][0] == ep0 + 2 and new_moves[im + 2][1] == ep1 + 2 and \
				new_moves[im + 3][2] == 1 and new_moves[im + 3][0] == ep0 + 3 and new_moves[im + 3][1] == ep1 + 3:
			new_moves[im + 0][2] = 4
			new_moves[im + 1][2] = 0
			new_moves[im + 2][2] = 0
			new_moves[im + 3][2] = 0
			new_moves[im + 0][3] &= new_moves[im + 1][3]
			new_moves[im + 0][3] &= new_moves[im + 2][3]
			new_moves[im + 0][3] &= new_moves[im + 3][3]
			
	new_moves = [m for m in new_moves if m[2] != 0]

	for im, move in enumerate(new_moves):
		ep0 = move[0]
		ep1 = move[1]
		if ((ep0 | ep1) & 1) == 0 and im < len(new_moves) - 1 and move[2] == 1 and \
				new_moves[im + 1][2] == 1 and new_moves[im + 1][0] == ep0 + 1 and new_moves[im + 1][1] == ep1 + 1:
			new_moves[im + 0][2] = 2
			new_moves[im + 1][2] = 0
			new_moves[im + 0][3] &= new_moves[im + 1][3]
			
	new_moves = [m for m in new_moves if m[2] != 0]

	print('%d moves' % len(new_moves))
	
	return new_moves

def moves_to_ops(moves):
	print('moves_to_ops')

	ops = list()
	transp = False
	transp_off = 0

	for im,move in enumerate(moves):
		prev_transp = transp
		transp = move[3]
		
		if transp and not prev_transp:
			transp_off = 0
		elif not transp and prev_transp:
			op = opLEAdA1A1
			op |= (transp_off & 0xffff) << 16
			ops.append(op)

		if not transp:
			op = opMoveBdA0A1p
			if move[2] == 2: op = opMoveWdA0A1p
			if move[2] == 4: op = opMoveLdA0A1p
			op |= ((move[0] & 0xffff) << 16) | (1 << 32)
			ops.append(op)
		else:
			transp_off += move[2]
							
	return ops

def moves_to_ops_optimized(moves, ahead = 256):
	ops = list()
	
	transp = False
	transp_off = 0
	transp_op = 0

	pos0s = [mm[0] for mm in moves]

	pmove = None
	regs = [0, 1, 2, 3, 4, 5, 6, 7]
	ppos = [-sys.maxsize for _ in regs]
	
	def belady(next, forced_i = -sys.maxsize, forced_pp = -sys.maxsize):
		best_v = -1
		best_i = -1
		for i, pp in enumerate(ppos):
			if i == forced_i: pp = forced_pp
			nidx = sys.maxsize
			if pp in next:
				nidx = next.index(pp)
			if nidx > best_v:
				best_v = nidx
				best_i = i
		return best_i
	
	for im, move in enumerate(moves + [[0, 0, 0, True]]):
		prev_transp = transp
		transp = move[3]
		
		if transp and not prev_transp:
			transp_off = 0
		elif not transp and prev_transp:
			transp_op = opLEAdA1A1
			transp_op |= (transp_off & 0xffff) << 16

		if not transp:
			if pmove != None:
				pos = pmove[0]

				def do_moves():
					move_done = False
					if pos not in ppos or pmove[2] > 1:
						next_pos0s = pos0s[im:]
						has_reuse = False

						if pos in next_pos0s[:ahead] and pmove[2] == 1:
							best_i = belady(next_pos0s)
							next_i = belady(next_pos0s[1:], best_i, pos)
							has_reuse = next_i != best_i

						if has_reuse:
							ppos[best_i] = pos
							op = opMoveBdA0D0
							op |= regs[best_i] << 9
						else:
							move_done = True
							op = opMoveBdA0A1p
							if pmove[2] == 2: op = opMoveWdA0A1p
							if pmove[2] == 4: op = opMoveLdA0A1p

						op |= ((pos & 0xffff) << 16) | (1 << 32)
						ops.append(op)

					if not move_done:
						regi = ppos.index(pos)
						op = opMoveBD0A1p | regs[regi]
						ops.append(op)
						
				do_moves()

			pmove = move
		else:
			transp_off += move[2]
	
		if transp_op:
			ops.append(transp_op)
			transp_op = 0

	do_moves()

	return ops

def estimate_fps(ops, verbose):
	time = 0;
	
	for op_raw in ops:
		op = op_raw & opNoSrcReg
		if op == opMoveBdA0A1p: time += opMoveBdA0A1pTime
		if op == opMoveWdA0A1p: time += opMoveWdA0A1pTime
		if op == opMoveLdA0A1p: time += opMoveLdA0A1pTime
		if op == opMoveBA0A1p: time += opMoveBA0A1pTime
		if op == opMoveWA0A1p: time += opMoveWA0A1pTime
		if op == opMoveLA0A1p: time += opMoveLA0A1pTime
		if op == opMoveBA0pA1p: time += opMoveBA0pA1pTime
		if op == opMoveWA0pA1p: time += opMoveWA0pA1pTime
		if op == opMoveLA0pA1p: time += opMoveLA0pA1pTime
		if op == opMoveBmA0A1p: time += opMoveBmA0A1pTime
		if op == opMoveWmA0A1p: time += opMoveWmA0A1pTime
		if op == opMoveLmA0A1p: time += opMoveLmA0A1pTime
		if op == opMoveBD0A1p: time += opMoveBD0A1pTime
		if op == opMoveBD0dA1: time += opMoveBD0dA1Time
		if op == opMoveWD0dA1: time += opMoveWD0dA1Time
		if op == opMoveLD0dA1: time += opMoveLD0dA1Time
		op = op_raw & opNoDstReg
		if op == opMoveWixA0: time += opMoveWixA0Time
		if op == opMoveBdA0D0: time += opMoveBdA0D0Time
		if op == opMoveWdA0D0: time += opMoveWdA0D0Time
		if op == opMoveLdA0D0: time += opMoveLdA0D0Time
		op = op_raw & opNoSrcReg & opNoDstReg
		if op == opAddqWA0: time += opAddqWA0Time
		if op == opLEAdA0A0: time += opLEAdA0A0Time
		
	fps = md68kFreqNTSC / (time + md68kFreqNTSC * (mdScanlinesNTSC - frame_height * tile_width // 2) / (mdScanlinesNTSC * 60));
	
	if verbose:
		print("%8d cycles\t%.3f fps" % (time, fps))
	
	return fps

def save_ops(filename, ops):
	print('save_ops %s' % filename)

	data = list()	
	for op in ops:
		data.append((op >> 8) & 0xff)
		data.append(op & 0xff)
		if op > 65535:
			data.append((op >> 24) & 0xff)
			data.append((op >> 16) & 0xff)
	data.append(opRts >> 8)
	data.append(opRts & 0xff)
		
	print("%8d bytes" % len(data))

	f = open(filename, 'wb')			
	f.write(bytes(data))
	f.close()

def main(args):
	pix = load_png(args.src_png)
	moves_a, moves_b = pix_to_moves(pix, list([[0,1],[2,2]])[args.ll][args.l])

	if args.b:
		ops_a = moves_to_ops(moves_a)
	else:
		moves_a = optimise_moves(moves_a)
		ops_a = moves_to_ops_optimized(moves_a)
		
	estimate_fps(ops_a, True)
	save_ops(args.dst_rcu_a, ops_a)

	if args.b:
		ops_b = moves_to_ops(moves_b)
	else:
		moves_b = optimise_moves(moves_b)
		ops_b = moves_to_ops_optimized(moves_b)
		
	estimate_fps(ops_b, True)
	save_ops(args.dst_rcu_b, ops_b)
	
if __name__ == '__main__':
	arg_parse = argparse.ArgumentParser(description = 'Convert red U / green V / blue transparent  PNG to 68k compiled UV-map')
	arg_parse.add_argument('src_png', help = 'Source PNG file')
	arg_parse.add_argument('dst_rcu_a', help = 'Destination RCU file for field A')
	arg_parse.add_argument('dst_rcu_b', help = 'Destination RCU file for field B')
	arg_parse.add_argument('-v', help = 'Verbose output', action = 'store_true');
	arg_parse.add_argument('-b', help = 'Basic deoptimized mode', action = 'store_true');
	arg_parse.add_argument('-l', help = 'Lossy optimisation', action = 'store_true');
	arg_parse.add_argument('-ll', help = 'Super lossy optimisation', action = 'store_true');
	
	main(arg_parse.parse_args())
