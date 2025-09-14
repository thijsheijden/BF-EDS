import json
import pandas as pd
import random
import re
import string

regex = re.compile('[^a-z]') # Regex to remove all non-alpha characters, including spaces

def shorten_and_remove_non_alpha_chars(val: string):
    val = val.lower() # Make string lowercase
    val = regex.sub('', val) # Remove non-alpha characters
    # val = val[:100] # Shorten to 100 characters or less
    return val

# Load a random sample of rows from the Reddit bitcoin Power BI dataset
filename = "/Users/thijsheijden/Downloads/Reddit_Comments_7M_2019.csv"
n = 10 # every 100th line = 1% of the lines, with this dataset results in about 42000 rows
df = pd.read_csv(filename, header=0, usecols=['body', 'author'], dtype={'body': str, 'author': str})

df = df.dropna()

print("Before modification:")
print(df.head(5))

# Limit each row to at most 100 characters, remove non-alpha characters and make the string lowercase
df['body'] = df['body'].apply(shorten_and_remove_non_alpha_chars)
df['author'] = df['author'].apply(shorten_and_remove_non_alpha_chars)
print("After modification:")
print(df.head(5))

# Drop columns that contain null values
df = df[df['body'] != '']
df = df[df['author'] != '']

# Drop column duplicates
df_non_duplicate_authors = df.drop_duplicates(subset='author')
df_non_duplicate_body = df.drop_duplicates(subset='body')

print(f"Average body length: {df_non_duplicate_body['body'].apply(len).mean()}, min length: {df_non_duplicate_body['body'].apply(len).min()}, max length: {df_non_duplicate_body['body'].apply(len).max()}, stddev: {df_non_duplicate_body['body'].apply(len).std()}, row count: {len(df_non_duplicate_body)}")
print(f"Average author length: {df_non_duplicate_authors['author'].apply(len).mean()}, min length: {df_non_duplicate_authors['author'].apply(len).min()}, max length: {df_non_duplicate_authors['author'].apply(len).max()}, stddev: {df_non_duplicate_authors['author'].apply(len).std()}, row count: {len(df_non_duplicate_authors)}")

# Convert DF column to list and sort this list
list = df_non_duplicate_authors['author'].tolist()
# list = df_non_duplicate_body['body'].tolist()
list.sort()

# Remove empty elements
i = 0
while list[i] == "":
    i += 1
del list[0:i]

# Write to JSON file to be loaded in C++ benchmarks
with open('reddit_body.json', 'w') as f:
    json.dump({'strings': list}, f)