set terminal png size 800,600
set output 'bf_enc_comparison.png'

set title 'Bloom Filter Encryption Speed Comparison'
set xlabel 'Key Size (bytes)'
set ylabel 'Execution Time (ns)'
set logscale x 2

plot 'data.dat' every ::0::6 using 1:2 with linespoints title 'SHA256 EVP', \
	'data.dat' every ::7::13 using 1:2 with linespoints title 'SHA256', \
	'data.dat' every ::14::20 using 1:2 with linespoints title 'Murmur3'
