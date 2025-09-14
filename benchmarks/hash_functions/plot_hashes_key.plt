set terminal pngcairo size 800,600
set output 'hashes_various_key_sizes.png'

set style data histograms
set style histogram cluster gap 1
set style fill solid 1.0 border -1
set boxwidth 0.9

set title 'Speed Of Hashing A Single Key At Various Key Sizes' font ',14'
set xlabel 'Hashing Algorithm'
set ylabel 'Key Hashing Speed (ns)'

plot 'hashes_key.dat' using 2:xtic(1) title '32 Byte Key', \
                 '' using 3 title '64 Byte Key', \
                 '' using 4 title '128 Byte Key'
