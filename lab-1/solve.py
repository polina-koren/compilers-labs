import re

with open("legacy.c", "r") as f:
    text = f.read().replace('\n', '').replace(' ', '')

match = re.search(r'S\*a\[1024\]=\{(.*?)\};', text)
elements = match.group(1).split(',')

flag = ""
for i, el in enumerate(elements):
    val = el.count('z')

    op = i % 7
    if op == 0:   c = val ^ 0x63
    elif op == 1: c = val ^ 48
    elif op == 2: c = val >> 4
    elif op == 3: c = val >> 2
    elif op == 4: c = val // 55
    elif op == 5: c = val - 97
    elif op == 6: c = val - 44

    if not (32 <= c <= 126):
        break

    flag += chr(c)

print("Флаг:", flag)