import argparse
from itertools import zip_longest
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory


def compare(program, commands, expected, directory):
    result = subprocess.run(
        [program], cwd=directory, input=commands, capture_output=True,
        text=True, check=True,
    )
    if result.stdout != expected:
        for line, (actual, wanted) in enumerate(
            zip_longest(result.stdout.splitlines(), expected.splitlines()), 1
        ):
            if actual != wanted:
                raise AssertionError(f"{program}, line {line}: {actual!r}, expected {wanted!r}")
        raise AssertionError(f"{program}: incorrect line endings")


def record(key, value):
    return struct.pack("=H", len(key)) + key + struct.pack("=Q", value)


def check_files(programs, directory):
    end = b"\0\0"
    valid = record(b"other", 3)
    bad_files = {
        "header.bin": b"R",
        "signature.bin": b"XX" + end,
        "unfinished.bin": b"RB" + valid,
        "value.bin": b"RB" + valid[:-1],
        "length.bin": b"RB" + struct.pack("=H", 257),
        "key.bin": b"RB" + record(b"a\0b", 4) + end,
        "duplicate.bin": b"RB" + valid + valid + end,
        "trailing.bin": b"RB" + end + b"X",
    }
    for name, content in bad_files.items():
        (directory / name).write_bytes(content)
    (directory / "empty.bin").touch()
    (directory / "folder").mkdir()

    word = "Z" * 256
    maximum = 2**64 - 1
    name = "dictionary with spaces.bin"
    cases = [
        ("+ m 7", "OK"),
        ("+ a 0", "OK"),
        (f"+ {word} {maximum}", "OK"),
        ("+ A 1", "Exist"),
        ("A", "OK: 0"),
        (word.lower(), f"OK: {maximum}"),
        ("- M", "OK"),
        ("- m", "NoSuchWord"),
        ("m", "NoSuchWord"),
        (word, f"OK: {maximum}"),
        (f"! Save {name}", "OK"),
        ("- A", "OK"),
        ("a", "NoSuchWord"),
        (f"! Load {name}", "OK"),
        ("A", "OK: 0"),
        (word, f"OK: {maximum}"),
        ("! Save missing/out.bin", "ERROR: Cannot open file"),
    ]
    for bad in (*bad_files, "folder"):
        cases.extend([
            (f"! Load {bad}", "ERROR: Invalid file or memory error"),
            ("A", "OK: 0"),
            (word, f"OK: {maximum}"),
            ("other", "NoSuchWord"),
        ])
    cases.extend([
        ("! Load empty.bin", "OK"),
        ("a", "NoSuchWord"),
        ("+ temporary 0", "OK"),
        ("! Load absent.bin", "OK"),
        ("temporary", "NoSuchWord"),
        ("! Save saved-empty.bin", "OK"),
        ("+ temporary 0", "OK"),
        ("! Load saved-empty.bin", "OK"),
        ("temporary", "NoSuchWord"),
    ])

    commands = "".join(command + "\n" for command, _ in cases)
    expected = "".join(answer + "\n" for _, answer in cases)
    saved = None
    for program in programs:
        compare(program, commands, expected, directory)
        content = (directory / name).read_bytes()
        assert len(content) == 4 + 2 * 10 + 257
        assert (directory / "saved-empty.bin").read_bytes() == b"RB" + end
        if saved is None:
            saved = content
        assert content == saved, program
        print(f"{program}: {len(cases)} boundary and file operations OK")


def python_answers(data):
    words = {}
    answers = []
    for line in data.splitlines():
        parts = line.lower().split()
        if parts[0] == "+":
            if parts[1] in words:
                answers.append("Exist")
            else:
                words[parts[1]] = int(parts[2])
                answers.append("OK")
        elif parts[0] == "-":
            if parts[1] in words:
                del words[parts[1]]
                answers.append("OK")
            else:
                answers.append("NoSuchWord")
        elif parts[0] in words:
            answers.append(f"OK: {words[parts[0]]}")
        else:
            answers.append("NoSuchWord")
    return "\n".join(answers) + "\n"


def main():
    parser = argparse.ArgumentParser(description="Check dictionary answers against Python")
    parser.add_argument("data", type=Path)
    parser.add_argument("programs", nargs="+", type=Path)
    args = parser.parse_args()
    programs = [program.resolve() for program in args.programs]

    with TemporaryDirectory() as temporary:
        directory = Path(temporary)
        check_files(programs, directory)
        for size in (1_000, 10_000, 100_000, 1_000_000):
            data = (args.data / f"{size}.in").read_text(encoding="ascii")
            assert data.count("\n") == size
            expected = python_answers(data)
            for program in programs:
                compare(program, data, expected, directory)
                print(f"{program}: {size} Python reference answers match")


if __name__ == "__main__":
    main()
