#!/usr/bin/python3

def print_diff(data : dict, column_index : int, column_names : list):
  print(f"{column_names[column_index]} stats:")
  for key in data:
    entries = data[key]
    offset = len(entries) // 2
    diffs = []
    sm = 0.0
    for i in range(offset, len(entries)):
      with_huge = float(entries[i][column_index])
      without_huge = float(entries[i - offset][column_index])
      if without_huge == 0.0:
        diffs.append("inf")
      else:
        diffs.append(str(with_huge / without_huge))
        sm += with_huge / without_huge
    print(key, *diffs, f" average : {sm * 2.0 / len(entries)}")
    print()

sample_number = int(input("enter sample number: "))
f_name = f"sample_{sample_number}.csv"
f = open(f_name)
f_lines = f.readlines()
if len(f_lines) == 0:
  print(f"File {f_name} is empty")
  exit(0)
col_names = list(f_lines[0].strip(" \n").split(","))
if len(col_names) == 0:
  print("No columns")
  exit(0)

data = dict()
rows_parsed = []
for line in f_lines[1:]:
  word = ""
  line_words = []
  word_is_open = False
  for c in line.strip(" \n"):
    if c == "\"":
      word_is_open = not word_is_open
      continue
    if c == "," and not word_is_open:
      line_words.append(word)
      word = ""
      continue
    word += c
  line_words.append(word)
  if len(line_words) != len(col_names):
    print(f"invalid row {line}")
    exit(1)
  rows_parsed.append(line_words)
  
rows_parsed.sort()

for row in rows_parsed:
  name_formatted = ""
  for c in row[0]:
    if not c.isdigit():
      name_formatted += c
  name_formatted = name_formatted.replace("true", "")
  name_formatted = name_formatted.replace("false", "")
  if name_formatted not in data:
    data[name_formatted] = []
  data[name_formatted].append(row[1:])

col_names = col_names[1:]
print_diff(data, 0, col_names)
print_diff(data, 1, col_names)