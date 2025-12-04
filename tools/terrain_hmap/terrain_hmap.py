import argparse

def main(args):
	f = open(args.src, "rb")
	data = f.read(-1)
	f.close()
	
	f = open(args.dst, "wb")
	for d in data + data[:256]:
		v = 0x8080 - d
		f.write(bytes([v >> 8]))
		f.write(bytes([v & 0xff]))
	f.close()
	
if __name__ == '__main__':
	arg_parse = argparse.ArgumentParser(description = 'terrain_hmap')
	arg_parse.add_argument('src', help = 'Source GRAY file')
	arg_parse.add_argument('dst', help = 'Destination BIN file')
	
	main(arg_parse.parse_args())
