# Set the terminal and output file
set terminal pngcairo size 800,600 enhanced font 'Verdana,10'
set output 'encrypt_decrypt_parquet.png'

# Set plot titles and labels
set title "Encrypting And Decrypting Various Sized Parquet Files Using AES256-GCM"
set xlabel "Parquet File Size"
set ylabel "Encryption/Decryption Duration (ms)"

set style data histogram
set style histogram cluster gap 1
set style fill solid border -1
set boxwidth 0.9

plot 'encrypt_decrypt_parquet.dat' using ($2/1e9):xtic(1) title 'Encryption', \
     '' using ($3/1e9) title 'Decryption'
