"""What proofs earn (10 coins per star at a score of 100; Fermat needs claude, so it does not count, nor do the dog's coins) and what everything costs.
The shop and the sandbox must be payable without a single step under par. Whoever wants every hint as well needs some bonus coins: that is
intended, and the numbers say how many."""
import re
sv = open('src/gb/save.h').read(); d = lambda n: int(re.search(rf'#define {n} (\d+)', sv)[1])
s = open('src/gb/generated/data.c').read(); s = s[s.index('const Level levels'):]
nhint = [int(x) for x in re.findall(r'^\s*\{\d+, \d+, .*?, (\d+), \d+, \d+\},', s, re.M)]
hints = sum(d('HINT_PRICE') * max(2 * n - 1, 0) for n in nhint[8:])          # 5, 10, 10... in a level; free in the Tutorial (8 levels)
diff = [int(x) for x in re.findall(r'^\s*\{\d+, \d+, .*?, \d+, (\d+)\},', s, re.M)]
dh = open('src/gb/generated/data.h').read(); flt = int(re.search(r'FLT_LEVEL (\d+)', dh)[1]); nh = int(re.search(r'NHINTS (\d+)', dh)[1])
shop = [int(x) for x in re.search(r'shop_price\[NITEMS\] = \{(.*?)\}', open('src/gb/prices.h').read())[1].split(',')]
earn = d('START_COINS') + sum(10 * x for i, x in enumerate(diff) if i != flt)
cost = sum(shop) + d('SB_PRICE') + hints
if __name__ == '__main__': print(f'perfect proofs earn {earn}, everything costs {cost} (shop {sum(shop)}, sandbox {d("SB_PRICE")}, hints {hints}): {max(0, cost - earn)} bonus coins needed for all of it')
assert len(diff) == len(nhint) == 103 and sum(nhint) == nh and sum(shop) + d('SB_PRICE') <= earn
