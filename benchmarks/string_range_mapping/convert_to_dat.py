import os

import pandas as pd

df = pd.read_csv("out.csv")

# Extract the two parameters from the 'name' column
print(df.head())

with open("out.dat", 'w') as f:
    # Write initial block header
    current_m = df.iloc[0]['m']
    f.write(f"# m = {current_m}\n")

    num_rows = len(df)
    for index, row in df.iterrows():
        if row['m'] != current_m:
            current_m = row['m']
            f.write("\n\n")
            f.write(f"# m = {current_m}\n")
        f.write(f"{row['b']} {row['accuracy']}\n")