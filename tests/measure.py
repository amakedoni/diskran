import argparse
import os
from pathlib import Path
from statistics import median
import subprocess


def measure(program, data, environment):
    with data.open("rb") as input_file:
        result = subprocess.run(
            ["/usr/bin/time", "-v", program], stdin=input_file,
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
            env=environment, text=True, check=True,
        )
    print(result.stderr, end="")

    fields = dict(line.strip().split(": ", 1) for line in result.stderr.splitlines())
    elapsed = fields["Elapsed (wall clock) time (h:mm:ss or m:ss)"]
    seconds = 0.0
    for part in elapsed.split(":"):
        seconds = seconds * 60 + float(part)
    rss = int(fields["Maximum resident set size (kbytes)"])
    return seconds, rss


def main():
    parser = argparse.ArgumentParser(description="Measure both builds, five runs per workload")
    parser.add_argument("data", type=Path)
    parser.add_argument("build", type=Path)
    args = parser.parse_args()
    programs = [args.build.resolve() / name for name in ("original", "dictionary")]
    environment = dict(os.environ, LC_ALL="C")
    summaries = []

    for size in (1_000, 10_000, 100_000, 1_000_000):
        data = args.data / f"{size}.in"
        measurements = {program: [] for program in programs}
        for program in programs:
            with data.open("rb") as input_file:
                subprocess.run([program], stdin=input_file, stdout=subprocess.DEVNULL, check=True)

        for run in range(5):
            order = programs
            if run % 2 == 1:
                order = reversed(programs)
            for program in order:
                print(f"\n{size} operations, {program.name}, run {run + 1}")
                measurements[program].append(measure(program, data, environment))

        for program in programs:
            times, memory = zip(*measurements[program])
            summaries.append((size, program.name, median(times), median(memory), min(times), max(times)))

    print("\noperations\tbuild\tmedian_sec\tmedian_KiB\tmin_sec\tmax_sec")
    for size, name, seconds, rss, fastest, slowest in summaries:
        print(f"{size}\t{name}\t{seconds:.2f}\t{rss}\t{fastest:.2f}\t{slowest:.2f}")


if __name__ == "__main__":
    main()
