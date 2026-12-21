"""A small existing Python function imported from bridge.cai."""

from decimal import Decimal, ROUND_HALF_UP


def including_tax(price, rate="0.1"):
    return (Decimal(price) * (1 + Decimal(rate))).quantize(Decimal("1"), rounding=ROUND_HALF_UP)
