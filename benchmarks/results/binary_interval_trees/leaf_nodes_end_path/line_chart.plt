set terminal png size 800,600
set output "leaf_nodes_calculation.png"

set title 'Leaf Node Calculation Speed'
set xlabel 'Tree Size (bits)'
set ylabel 'Execution Time (ns)'
set logscale x 2

plot 'run_38551e57547ddada31d4986cd1432d032156a44a_4.dat' using 1:2 with linespoints title 'Original Leaf Node Calculation',\
	'run_e2dcbde0c05348f5117981e6da3e43a1d0458f56.dat' using 1:2 with linespoints title 'Leaf Node Calculation Using Bit-level Operations'
