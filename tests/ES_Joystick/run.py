"""Host regressions. Use g++ by default, or pass Zig 0.15.2 and optionally --wasi."""
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

TESTS = Path(__file__).resolve().parent
SRC = TESTS.parents[1] / "src" / "ES_Joystick"
COMPILER = sys.argv[1] if len(sys.argv) > 1 else "g++"
WASI = "--wasi" in sys.argv[1:]
if WASI and Path(COMPILER).stem.lower() != "zig":
    raise SystemExit("Usage: python tests/ES_Joystick/run.py path/to/zig --wasi (requires Node.js)")
TARGET = ["-target", "wasm32-wasi"] if WASI else []
# Keep the simulated Arduino and ESP32 headers local to this test runner.
# Os substitutos de Arduino e ESP32 ficam restritos a estes testes.
FLAGS = ["-std=c++11", "-fno-exceptions", "-I", str(TESTS / "stub"), "-I", str(SRC)]


def run_cases(folder, source, cases, *flags):
    """Compile once per configuration, with fresh simulated state for each case."""
    exe = folder / ("suite.wasm" if WASI else "suite.exe" if os.name == "nt" else "suite")
    cpp = str(TESTS / source)
    if Path(COMPILER).stem.lower() == "zig":
        obj = folder / "suite.o"
        # Only C++ headers and the C runtime are needed in this host harness.
        subprocess.check_call([COMPILER, "c++", *TARGET, *FLAGS, *flags, "-fno-threadsafe-statics",
                               "-c", cpp, "-o", str(obj)])
        subprocess.check_call([COMPILER, "cc", *TARGET, str(obj), "-o", str(exe)])
    else:
        subprocess.check_call([COMPILER, *FLAGS, *flags, cpp, "-o", str(exe)])

    runner = ["node", "--no-warnings", str(TESTS / "wasi.cjs")] if WASI else []
    total = 0
    for args, expected in cases:
        result = subprocess.run([*runner, str(exe), *args], stdout=subprocess.PIPE, text=True)
        print(result.stdout, end="", flush=True)
        result.check_returncode()
        values = re.findall(r"\btotal=(\d+)\b", result.stdout)
        if len(values) != 1 or int(values[0]) != expected:
            raise SystemExit(f"{source} {flags} {args} expected {expected} checks, got {values}")
        total += int(values[0])
    return total


def run_idf5(folder):
    # Check the earliest supported 5.x branch without BLE, then exercise the
    # default dual-mode configuration and existing multi-player scenarios.
    early = ("-DESP_IDF_VERSION_MAJOR=5", "-DESP_IDF_VERSION_MINOR=1", "-DES_JOY_TCQI=0")
    current = ("-DESP_IDF_VERSION_MAJOR=5", "-DESP_IDF_VERSION_MINOR=5")
    cases = [(["missing"], 6), (["full"], 6), (["retry"], 24), ([], 35)]
    total = run_cases(folder, "bluetooth_task.cpp", cases, *early)
    total += run_cases(folder, "bluetooth_task.cpp",
                       cases + [(["events"], 4), (["reports"], 4)], *current)
    total += run_cases(folder, "sessions.cpp", [(["0"], 675), (["4"], 674)],
                       *current, "-DES_JOY_PLAYERS=4")
    total += run_cases(folder, "discovery.cpp", [([], 33)], *current)
    total += run_cases(folder, "tone.cpp", [([], 79)], *current, "-DES_JOY_PLAYERS=2")
    total += run_cases(folder, "sensors.cpp", [([], 1)], *current)
    return total


def run_pairing(folder):
    # Use identical Classic/BLE scenarios on the legacy and current BTU queues.
    cases = [(["block"], 22), (["forget"], 14), (["ble"], 24), (["fail"], 12),
             (["reuse"], 14), (["restore"], 7), (["unbonded"], 11),
             (["inconsistent"], 3), (["boot-error"], 4), (["boot-empty"], 4),
             (["retry-close"], 9)]
    current = ("-DESP_IDF_VERSION_MAJOR=5", "-DESP_IDF_VERSION_MINOR=5")
    total = run_cases(folder, "pairing.cpp", cases, "-DES_JOY_PLAYERS=2")
    total += run_cases(folder, "pairing.cpp", cases, "-DES_JOY_PLAYERS=2", *current)
    return total


def main():
    if not (SRC / "ES_Joystick.cpp").is_file():
        raise SystemExit(f"Missing source file: {SRC / 'ES_Joystick.cpp'}")

    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        profiles = 0
        for flags, expected in [((), 7245), (("-DES_JOY_PS4=0",), 3806),
                                (("-DES_JOY_MINI=0",), 4363)]:
            profiles += run_cases(folder, "profiles.cpp", [([], expected)], *flags)

        sessions = 0
        for players, expected in enumerate([165, 329, 499, 675], 1):
            # Put the Mini in each possible slot, then run an all-PS4 session.
            cases = [([str(i)], expected) for i in range(players)]
            cases.append(([str(players)], expected - 1))
            sessions += run_cases(folder, "sessions.cpp", cases, f"-DES_JOY_PLAYERS={players}")

        for players, flag, cases in [
            (1, "-DES_JOY_PS4=0", [(["0"], 165)]),
            (4, "-DES_JOY_MINI=0", [(["4"], 674)]),
            (4, "-DES_JOY_RGB=0", [(["3"], 675)]),
            (4, "-DES_JOY_TCQI=0", [(["0"], 675), (["4"], 674)]),
        ]:
            sessions += run_cases(folder, "sessions.cpp", cases, f"-DES_JOY_PLAYERS={players}", flag)

        universal = run_cases(folder, "universal.cpp", [([], 1421)], "-DES_JOY_PLAYERS=1")
        total = profiles + sessions + universal
        if (profiles, sessions, universal, total) != (15414, 9547, 1421, 26382):
            raise SystemExit("Check counts differ from the CP15 baseline.")
        print(f"Profiles and colors = {profiles}, sessions = {sessions}, "
              f"controller switching = {universal}, total = {total}")
        # Check the previous build flag and synthetic NVS records separately.
        registry = run_cases(folder, "registry.cpp", [([], 16)], "-DES_JOY_CONTROLES=2")

        batch = 0
        for players, ble, expected in [(1, 0, 49), (1, 1, 78), (4, 0, 88), (4, 1, 117)]:
            batch += run_cases(folder, "batch.cpp", [([], expected)],
                               f"-DES_JOY_PLAYERS={players}", f"-DES_JOY_TCQI={ble}")
        print(f"Batch and queue checks = {batch}")

        outputs = 0
        for flags, expected in [
            ((), 47),
            (("-DES_JOY_PLAYERS=2",), 54),
            (("-DES_JOY_PLAYERS=2", "-DES_JOY_TCQI=0"), 50),
            (("-DES_JOY_RGB=0",), 42),
            (("-DES_JOY_VIBRATION=0",), 14),
            (("-DES_JOY_RGB=0", "-DES_JOY_VIBRATION=0"), 13),
            (("-DES_JOY_PS4=0",), 11),
        ]:
            outputs += run_cases(folder, "outputs.cpp", [([], expected)], *flags)
        print(f"PS4 output checks = {outputs}")
        pulse = run_cases(folder, "pulse.cpp", [([], 29)])
        samples = run_cases(folder, "tone_samples.cpp", [([], 42)])
        speaker = 0
        for flags, expected in [
            ((), 73),
            (("-DES_JOY_PLAYERS=2",), 79),
            (("-DES_JOY_RGB=0", "-DES_JOY_VIBRATION=0"), 65),
            (("-DES_JOY_TONE=0",), 5),
            (("-DES_JOY_PS4=0",), 5),
        ]:
            speaker += run_cases(folder, "tone.cpp", [([], expected)], *flags)
        discovery = 0
        for flags, expected in [
            ((), 33),
            (("-DES_JOY_TCQI=0",), 18),
            (("-DES_JOY_PS4=0", "-DES_JOY_MINI=0"), 22),
        ]:
            discovery += run_cases(folder, "discovery.cpp", [([], expected)], *flags)
        calibration = run_cases(folder, "calibration.cpp", [([], 1386)])
        calibration += run_cases(folder, "calibration.cpp", [([], 1392)], "-DES_JOY_PLAYERS=2")
        calibration += run_cases(folder, "calibration_store.cpp", [([], 47)])
        calibration += run_cases(folder, "calibration_store.cpp", [([], 41)], "-DES_JOY_TCQI=0")
        calibration += run_cases(folder, "batch.cpp", [([], 78)], "-DES_JOY_CALIBRATION=0")
        print(f"Calibration, storage and opt-out checks = {calibration}")
        subtotal = total + registry + batch + outputs + pulse + samples + speaker + discovery
        touch = run_cases(folder, "touch.cpp", [([], 51)])
        touch += run_cases(folder, "touch.cpp", [([], 58)], "-DES_JOY_PLAYERS=2")
        touch += run_cases(folder, "touch.cpp", [([], 10)], "-DES_JOY_TOUCH=0")
        print(f"Touch checks = {touch}")
        sensors = run_cases(folder, "motion.cpp", [([], 65536)])
        sensors += run_cases(folder, "microphone.cpp", [([], 596)])
        sensors += run_cases(folder, "sensors.cpp", [([], 1)])
        sensors += run_cases(folder, "batch.cpp", [([], 78)], "-DES_JOY_MOTION=0",
                             "-DES_JOY_MICROPHONE=0")
        baseline = subtotal + calibration + touch + sensors
        print(f"IDF 4.4 checks = {baseline}")
        idf5 = run_idf5(folder)
        print(f"IDF 5.x checks = {idf5}")
        pairing = run_pairing(folder)
        print(f"Pairing checks for IDF 4.4 and 5.5 = {pairing}")
        battery = run_cases(folder, "battery.cpp", [([], 789)], "-DES_JOY_PLAYERS=2")
        battery += run_cases(folder, "battery.cpp", [([], 789)], "-DES_JOY_PLAYERS=2",
                             "-DESP_IDF_VERSION_MAJOR=5", "-DESP_IDF_VERSION_MINOR=5")
        battery += run_cases(folder, "batch.cpp", [([], 78)], "-DES_JOY_BATTERY=0")
        print(f"Battery and opt-out checks = {battery}")
        print(f"All checks passed = {baseline + idf5 + pairing + battery}")


if __name__ == "__main__":
    main()
