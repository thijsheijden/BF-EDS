# Set the terminal and output file
set terminal pngcairo size 800,600 enhanced font 'Verdana,10'
set output 'query_durations.png'

# Set plot titles and labels
set title "Querying 100k Files With Increasing Query Range Size"
set xlabel "Query Range Size"
set ylabel "Average Query Duration (ms)"

# Grid and style
set grid
set style data lines
set key off
set yrange [0.01:0.09]
set logscale x 2

# Plot the data
plot 'query_range_duration_100k.dat' using 1:2 with lines lt rgb "blue"