"""Run ADC and serial tests on the computer. | Teste o ADC e a serial sem placa.

python tests/ES_Analog/run.py
Use CXX para selecionar g++, clang++ ou zig.
"""
import os
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
LIB = HERE.parents[1]
SRC = LIB / "src" / "ES_Analog"
SKETCH = LIB / "examples" / "Analog" / "Analog-CalibrationAssistant"


def main():
    compiler = os.environ.get("CXX", "g++")
    zig = Path(compiler).stem.lower() == "zig"
    cpp = [compiler, "c++"] if zig else [compiler]
    link = [compiler, "cc"] if zig else cpp
    flags = ["-std=gnu++11", "-Wall", "-Wextra", "-Werror", "-O1",
             "-fno-exceptions", "-fno-rtti", "-I" + str(HERE / "mock"),
             "-I" + str(SRC), "-I" + str(SKETCH)]
    with TemporaryDirectory() as temp:
        build = Path(temp)
        env = os.environ.copy()
        if zig:
            env.update(ZIG_GLOBAL_CACHE_DIR=str(build / "global"), ZIG_LOCAL_CACHE_DIR=str(build / "local"))
        # Core 2 supports two acquisition paths. | O núcleo 2 tem dois caminhos de leitura.
        for core, fallback in ((2, 0), (2, 1), (3, 0)):
            defines = [f"-DESP_ARDUINO_VERSION_MAJOR={core}", f"-DES_ANALOG_USE_ARDUINO_READ={fallback}"]
            for source in (SRC / "ES_Analog.cpp", HERE / "test.cpp", HERE / "assistant.cpp"):
                run([*cpp, *flags, *defines, "-c", source, "-o", build / (source.stem + ".o")],
                    check=True, env=env)
            for case in ("test", "assistant"):
                exe = build / (case + (".exe" if os.name == "nt" else ""))
                run([*link, build / "ES_Analog.o", build / (case + ".o"), "-o", exe], check=True, env=env)
                # With and without chip calibration data. | Com e sem dados de fábrica.
                run([exe], check=True, env=env)
                run([exe, "nominal"], check=True, env=env)


if __name__ == "__main__":
    main()
