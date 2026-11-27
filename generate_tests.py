import argparse
from pathlib import Path
import random
from string import ascii_lowercase


SEED = 2026
SIZES = (1_000, 10_000, 100_000, 1_000_000)


def commands(size, rng):
    keys = []
    for _ in range(size // 2):
        key = "".join(rng.choices(ascii_lowercase, k=12))
        keys.append(key)
        yield f"+ {key} {rng.getrandbits(64)}\n"

    for _ in range(size - len(keys)):
        key = rng.choice(keys)
        operation = rng.randrange(4)
        if operation == 0:
            yield f"- {key}\n"
        elif operation == 1:
            yield f"+ {key.upper()} {rng.getrandbits(64)}\n"
        else:
            yield f"{key.upper()}\n"


def main():
    parser = argparse.ArgumentParser(description="Generate dictionary workloads")
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    args.directory.mkdir(parents=True, exist_ok=True)

    for size in SIZES:
        path = args.directory / f"{size}.in"
        with path.open("w", encoding="ascii") as output:
            output.writelines(commands(size, random.Random(SEED)))
        print(f"{path}: {size} operations, seed {SEED}")


if __name__ == "__main__":
    main()
