"""Everything there is to buy must cost no more than perfect proofs of all levels but Fermat's Last Theorem earn, so that no
order of buying can lock a player out (Fermat needs claude, so its coins do not count, nor do the dog's)."""
import re
sv = open('gb/save.h').read(); d = lambda n: int(re.search(rf'#define {n} (\d+)', sv)[1])
s = open('gb/data.c').read(); s = s[s.index('const Level levels'):]
diff = [int(x) for x in re.findall(r'^\s*\{\d+, \d+, .*?, \d+, (\d+)\},', s, re.M)]
dh = open('gb/data.h').read(); flt = int(re.search(r'FLT_LEVEL (\d+)', dh)[1]); nh = int(re.search(r'NHINTS (\d+)', dh)[1])
shop = [int(x) for x in re.search(r'shop_price\[NSHOP\] = \{(.*?)\}', open('gb/shop.c').read())[1].split(',')]
earn = d('START_COINS') + sum(10 * x + d('PERFECT_COINS') for i, x in enumerate(diff) if i != flt)
cost = sum(shop) + d('SB_PRICE') + nh * d('HINT_PRICE')
print(f'perfect proofs earn {earn}, everything costs {cost} (shop {sum(shop)}, sandbox {d("SB_PRICE")}, hints {nh * d("HINT_PRICE")})')
assert len(diff) == 102 and cost <= earn
